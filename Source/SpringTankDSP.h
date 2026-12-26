// GBS Mark III v1.0.0 - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>

class WDFCapacitor {
public:
    void prepare(double fs, float capacitance) {
        R = 1.0f / (2.0f * static_cast<float>(fs) * capacitance);
        z = 0.0f;
    }
    void reset() { z = 0.0f; }
    float R = 1000.0f, z = 0.0f;
};

// Étage d'entrée complet : Transformateur XLR (hystérésis) + WDF + NE5532 (dérive thermique)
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

        // 1. Hystérésis magnétique du transformateur XLR (saturation dépendante de la fréquence)
        magFlux = 0.996f * magFlux + (1.0f - 0.996f) * vs;
        float coreSat = vs - 0.28f * std::tanh(magFlux * 2.5f);

        // 2. Onde incidente / réfléchie WDF (condensateur de couplage 10 uF)
        float aCap = cap.z;
        float bSrc = coreSat - gamma * (coreSat - aCap);
        float vOut = coreSat - bSrc;
        cap.z = aCap + 2.0f * (1.0f - gamma) * (coreSat - aCap);

        // 3. Dérive thermique lente des étages NE5532 (asymétrie dynamique selon l'enveloppe)
        thermalBias = 0.99992f * thermalBias + 0.00008f * (vOut * vOut);
        float biased = vOut + std::min(0.06f, thermalBias * 0.15f);

        if (biased >= 0.0f)
            return std::tanh(biased * 1.15f) / 1.15f;
        else
            return std::tanh(biased * 0.95f) / 0.95f;
    }
private:
    WDFCapacitor cap;
    float R1 = 600.0f, R2 = 1000.0f, gamma = 0.375f, magFlux = 0.0f, thermalBias = 0.0f;
};

class DispersiveAllPass {
public:
    void setCoefficient(float a) { coeff = a; }
    void reset() { z1 = 0.0f; }
    inline float process(float input) noexcept {
        float output = -coeff * input + z1;
        z1 = input + coeff * output;
        return output;
    }
private:
    float coeff = 0.5f, z1 = 0.0f;
};

// Ressort hélicoïdal complet : Ondes transversales (60 AP) + Ondes de torsion (16 AP) + Micro-modulation thermique
class SingleSpring {
public:
    static constexpr int numTransverseAP = 60;
    static constexpr int numTorsionAP = 16;

    void prepare(double sampleRate, float baseDelayMs, float dispersionCoeff, float lfoRateHz) {
        fs = sampleRate;
        baseDelaySamples = (baseDelayMs / 1000.0f) * static_cast<float>(fs);
        int maxSamples = static_cast<int>(baseDelaySamples) + 64;
        delayLine.assign(std::max(64, maxSamples), 0.0f);
        writeIndex = 0;

        for (auto& ap : transverseChain) { ap.setCoefficient(dispersionCoeff); ap.reset(); }
        for (auto& ap : torsionChain) { ap.setCoefficient(0.84f); ap.reset(); }

        lpState = 0.0f;
        torsionLpState = 0.0f;
        lfoPhase = dispersionCoeff * 6.28f;
        lfoInc = (6.2831853f * lfoRateHz) / static_cast<float>(fs);
    }

    void reset() {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        for (auto& ap : transverseChain) ap.reset();
        for (auto& ap : torsionChain) ap.reset();
        lpState = 0.0f;
        torsionLpState = 0.0f;
    }

    inline float process(float input, float feedbackGain, float dampingCoeff) noexcept {
        // 1. Lecture fractionnaire modulée par les micro-vibrations thermo-mécaniques des spires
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

        // 2. Mode transversal (dispersion haute fréquence / "chirp")
        float transverse = delayed;
        for (int i = 0; i < numTransverseAP; ++i)
            transverse = transverseChain[i].process(transverse);

        // 3. Mode de torsion couplé (dispersion basse fréquence / corps métallique grave)
        torsionLpState += 0.08f * (delayed - torsionLpState);
        float torsion = torsionLpState;
        for (int i = 0; i < numTorsionAP; ++i)
            torsion = torsionChain[i].process(torsion);

        float combined = transverse * 0.82f + torsion * 0.24f;

        // 4. Amortissement mécanique et réinjection non-linéaire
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
    std::array<DispersiveAllPass, numTransverseAP> transverseChain;
    std::array<DispersiveAllPass, numTorsionAP> torsionChain;
    float lpState = 0.0f, torsionLpState = 0.0f;
    float lfoPhase = 0.0f, lfoInc = 0.0001f;
};

// Réservoir complet : 3 ressorts couplés + résonance acoustique tube PVC (140 Hz) + préampli NE5532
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
    std::array<SingleSpring, 3> springs;
    juce::dsp::IIR::Filter<float> hpFilter, lpFilter, pvcTubeResonator;
};
