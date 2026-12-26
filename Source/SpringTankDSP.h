// GBS Mark III v1.1.0 - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>

using Vec4 = juce::dsp::SIMDRegister<float>;

class WDFCapacitor {
public:
    void prepare(double fs, float capacitance) {
        R = 1.0f / (2.0f * static_cast<float>(fs) * capacitance);
        z = 0.0f;
    }
    void reset() { z = 0.0f; }
    float R = 1000.0f, z = 0.0f;
};

class WDFDriverStage {
public:
    void prepare(double oversampledFs) {
        cap.prepare(oversampledFs, 10.0e-6f);
        R1 = 600.0f;
        R2 = cap.R;
        gamma = R1 / (R1 + R2);
        cap.reset();
        magFlux = 0.0f;
        thermalBias = 0.0f;
    }
    void reset() { cap.reset(); magFlux = 0.0f; thermalBias = 0.0f; }

    inline float processSample(float vin, float driveGain) noexcept {
        float vs = vin * driveGain;
        magFlux = 0.996f * magFlux + (1.0f - 0.996f) * vs;
        float coreSat = vs - 0.28f * std::tanh(magFlux * 2.5f);

        float aCap = cap.z;
        float bSrc = coreSat - gamma * (coreSat - aCap);
        float vOut = coreSat - bSrc;
        cap.z = aCap + 2.0f * (1.0f - gamma) * (coreSat - aCap);

        thermalBias = 0.99992f * thermalBias + 0.00008f * (vOut * vOut);
        float biased = vOut + std::min(0.06f, thermalBias * 0.15f);

        return (biased >= 0.0f) ? (std::tanh(biased * 1.15f) / 1.15f)
                                : (std::tanh(biased * 0.95f) / 0.95f);
    }
private:
    WDFCapacitor cap;
    float R1 = 600.0f, R2 = 1000.0f, gamma = 0.375f, magFlux = 0.0f, thermalBias = 0.0f;
};

// Bloc SIMD traitant 4 filtres All-Pass simultanément (NEON sur Apple Silicon / SSE sur Intel)
struct alignas(16) SIMDAllPassQuad {
    Vec4 coeff { 0.5f };
    Vec4 z1    { 0.0f };

    void setCoefficient(float a) noexcept { coeff = Vec4(a); }
    void reset() noexcept { z1 = Vec4(0.0f); }

    inline float processQuad(float input) noexcept {
        // Entrée du bloc = [input, sortie_étage_0, sortie_étage_1, sortie_étage_2]
        alignas(16) float inArr[4] = { input, prevOut[0], prevOut[1], prevOut[2] };
        Vec4 x = Vec4::fromRawArray(inArr);

        // Équation All-Pass vectorisée sur 4 étages d'un seul coup : y = -a*x + z1 ; z1 = x + a*y
        Vec4 y = (z1 - (coeff * x));
        z1 = x + (coeff * y);

        y.copyToRawArray(prevOut);
        return prevOut[3];
    }

    alignas(16) float prevOut[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
};

// Ressort hélicoïdal vectorisé SIMD : 15 blocs x 4 (60 AP transversaux) + 4 blocs x 4 (16 AP torsion)
class SingleSpringSIMD {
public:
    static constexpr int numTransverseQuads = 15; // 15 * 4 = 60 filtres All-Pass
    static constexpr int numTorsionQuads    = 4;  // 4 * 4 = 16 filtres All-Pass

    void prepare(double sampleRate, float baseDelayMs, float dispersionCoeff, float lfoRateHz) {
        fs = sampleRate;
        baseDelaySamples = (baseDelayMs / 1000.0f) * static_cast<float>(fs);
        int maxSamples = static_cast<int>(baseDelaySamples) + 64;
        delayLine.assign(std::max(64, maxSamples), 0.0f);
        writeIndex = 0;

        for (auto& q : transverseQuads) { q.setCoefficient(dispersionCoeff); q.reset(); }
        for (auto& q : torsionQuads)    { q.setCoefficient(0.84f); q.reset(); }

        lpState = 0.0f;
        torsionLpState = 0.0f;
        lfoPhase = dispersionCoeff * 6.28f;
        lfoInc = (6.2831853f * lfoRateHz) / static_cast<float>(fs);
    }

    void reset() {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        for (auto& q : transverseQuads) q.reset();
        for (auto& q : torsionQuads)    q.reset();
        lpState = 0.0f;
        torsionLpState = 0.0f;
    }

    inline float process(float input, float feedbackGain, float dampingCoeff) noexcept {
        lfoPhase += lfoInc;
        if (lfoPhase > 6.2831853f) lfoPhase -= 6.2831853f;
        float modSamples = baseDelaySamples + std::sin(lfoPhase) * (0.00014f * static_cast<float>(fs));

        int size = static_cast<int>(delayLine.size());
        float readPos = static_cast<float>(writeIndex) - modSamples;
        while (readPos < 0.0f) readPos += static_cast<float>(size);
        int idx0 = static_cast<int>(readPos) % size;
        int idx1 = (idx0 + 1) % size;
        float frac = readPos - std::floor(readPos);
        float delayed = delayLine[idx0] * (1.0f - frac) + delayLine[idx1] * frac;

        // 15 opérations SIMD au lieu de 60 opérations scalaires
        float transverse = delayed;
        for (int i = 0; i < numTransverseQuads; ++i)
            transverse = transverseQuads[i].processQuad(transverse);

        // 4 opérations SIMD au lieu de 16 opérations scalaires
        torsionLpState += 0.08f * (delayed - torsionLpState);
        float torsion = torsionLpState;
        for (int i = 0; i < numTorsionQuads; ++i)
            torsion = torsionQuads[i].processQuad(torsion);

        float combined = transverse * 0.82f + torsion * 0.24f;
        lpState += dampingCoeff * (combined - lpState);
        delayLine[writeIndex] = std::tanh((input + lpState * feedbackGain) * 1.05f);

        if (++writeIndex >= size) writeIndex = 0;
        return lpState;
    }

private:
    double fs = 44100.0;
    float baseDelaySamples = 1400.0f;
    std::vector<float> delayLine;
    int writeIndex = 0;
    std::array<SIMDAllPassQuad, numTransverseQuads> transverseQuads;
    std::array<SIMDAllPassQuad, numTorsionQuads>    torsionQuads;
    float lpState = 0.0f, torsionLpState = 0.0f;
    float lfoPhase = 0.0f, lfoInc = 0.0001f;
};

class GBSSpringChannel {
public:
    void prepare(double fs, float offset) {
        springs[0].prepare(fs, 31.2f * offset, 0.62f, 0.37f * offset);
        springs[1].prepare(fs, 37.8f * offset, 0.65f, 0.53f * offset);
        springs[2].prepare(fs, 43.5f * offset, 0.68f, 0.71f * offset);

        juce::dsp::ProcessSpec spec{ fs, 512, 1 };
        hpFilter.prepare(spec); lpFilter.prepare(spec); pvcTubeResonator.prepare(spec);

        hpFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(fs, 95.0f);
        lpFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass(fs, 4800.0f);
        pvcTubeResonator.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(fs, 140.0f * offset, 4.5f, 1.35f);
    }
    void reset() {
        for (auto& s : springs) s.reset();
        hpFilter.reset(); lpFilter.reset(); pvcTubeResonator.reset();
    }
    inline float processTank(float drivenInput, float decay, float damping) noexcept {
        float sum = springs[0].process(drivenInput * 0.35f, decay, damping)
                  + springs[1].process(drivenInput * 0.33f, decay * 0.98f, damping)
                  + springs[2].process(drivenInput * 0.32f, decay * 0.96f, damping);
        float body = pvcTubeResonator.processSample(sum);
        return lpFilter.processSample(hpFilter.processSample(body)) * 1.85f;
    }
private:
    std::array<SingleSpringSIMD, 3> springs;
    juce::dsp::IIR::Filter<float> hpFilter, lpFilter, pvcTubeResonator;
};
