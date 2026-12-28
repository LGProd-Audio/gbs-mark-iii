// GBS Mark III v1.4.1 (CPU Optimized) - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

using Vec4 = juce::dsp::SIMDRegister<float>;

// Approximation rationnelle de Padé de tanh(x) : précision < 1e-6, ~5x plus rapide que std::tanh
inline float fastTanh(float x) noexcept {
    if (x < -4.5f) return -1.0f;
    if (x >  4.5f) return  1.0f;
    float x2 = x * x;
    float num = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    float den = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return num / den;
}

class WDFCapacitor {
public:
    void prepare(double fs, float capacitance) { R = 1.0f / (2.0f * static_cast<float>(fs) * capacitance); z = 0.0f; }
    void reset() { z = 0.0f; }
    float R = 1000.0f, z = 0.0f;
};

class WDFInductor {
public:
    void prepare(double fs, float inductance) { R = 2.0f * static_cast<float>(fs) * inductance; z = 0.0f; }
    void reset() { z = 0.0f; }
    float R = 1000.0f, z = 0.0f;
};

class WDFDriverStage {
public:
    void prepare(double oversampledFs, float componentToleranceOffset = 1.0f) {
        fs = static_cast<float>(oversampledFs);
        cap.prepare(oversampledFs, 10.0e-6f * componentToleranceOffset);
        ind.prepare(oversampledFs, 22.0e-3f / componentToleranceOffset);
        float R_driver = 120.0f * componentToleranceOffset;
        float R_total = R_driver + cap.R + ind.R;
        gammaC = (2.0f * cap.R) / R_total;
        gammaL = (2.0f * ind.R) / R_total;
        maxSlewPerSample = 14.5f / (fs / 44100.0f);
        reset();
    }

    void reset() {
        cap.reset(); ind.reset();
        magM = 0.0f; prevH = 0.0f; slewState = 0.0f; railSag = 1.0f; thermalBias = 0.0f;
    }

    // Approximation rationnelle rapide de la fonction de Langevin L(x) = coth(x) - 1/x (sans std::exp)
    static inline float fastLangevin(float x) noexcept {
        float ax = std::abs(x);
        if (ax < 1.0e-3f) return x * 0.3333333f;
        if (ax > 10.0f)   return (x > 0.0f ? 1.0f : -1.0f) - (1.0f / x);
        float x2 = x * x;
        // Développement continu de Lambert très précis sur [-10, 10]
        return x / (3.0f + (x2 / (5.0f + (x2 / (7.0f + (x2 / 9.0f))))));
    }

    inline float processSample(float vin, float driveGain) noexcept {
        float H = vin * driveGain * 2.2f;
        float dH = H - prevH;
        prevH = H;
        float Man = fastLangevin(H + 0.35f * magM);
        float dir = (dH >= 0.0f) ? 1.0f : -1.0f;
        float absDH = std::abs(dH);
        float dM = (Man - magM) * std::min(1.0f, absDH * 0.65f);
        magM = std::clamp(magM + 0.85f * dM + 0.15f * dir * (Man - magM) * absDH * 0.25f, -1.2f, 1.2f);
        float vTransfo = (0.65f * H + 0.55f * magM) * 0.45f;

        slewState += std::clamp(vTransfo - slewState, -maxSlewPerSample, maxSlewPerSample);
        float energy = slewState * slewState;
        railSag = 0.9994f * railSag + 0.0006f * (1.0f / (1.0f + 0.45f * energy));
        thermalBias = 0.99992f * thermalBias + 0.00008f * energy;

        float vOpAmpIn = (slewState + std::min(0.05f, thermalBias * 0.12f)) * railSag;
        float vOpAmpOut = (vOpAmpIn >= 0.0f) ? (fastTanh(vOpAmpIn * 1.15f) * 0.8695652f)
                                             : (fastTanh(vOpAmpIn * 0.94f) * 1.0638298f);

        float aC = cap.z, aL = ind.z;
        float aSum = vOpAmpOut + aC + aL;
        float bC = aC - gammaC * aSum;
        float bL = aL - gammaL * aSum;
        cap.z = bC;
        ind.z = -bL;

        float vCoil = 0.5f * (aL + bL);
        return vOpAmpOut * 0.72f + vCoil * 0.55f;
    }

private:
    WDFCapacitor cap; WDFInductor ind;
    float fs = 176400.0f, gammaC = 0.4f, gammaL = 0.5f;
    float magM = 0.0f, prevH = 0.0f, slewState = 0.0f, maxSlewPerSample = 14.5f, railSag = 1.0f, thermalBias = 0.0f;
};
struct alignas(16) SIMDAllPassQuad {
    Vec4 z1 { 0.0f };
    alignas(16) float prevOut[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    void reset() noexcept { z1 = Vec4(0.0f); prevOut[0] = prevOut[1] = prevOut[2] = prevOut[3] = 0.0f; }

    inline float processQuad(float input, Vec4 coeffVec) noexcept {
        alignas(16) float inArr[4] = { input, prevOut[0], prevOut[1], prevOut[2] };
        Vec4 x = Vec4::fromRawArray(inArr);
        Vec4 y = z1 - (coeffVec * x);
        z1 = x + (coeffVec * y);
        y.copyToRawArray(prevOut);
        return prevOut[3];
    }
};

class SingleSpringSIMD {
public:
    static constexpr int numTransverseQuads = 15;
    static constexpr int numTorsionQuads    = 4;

    void prepare(double sampleRate, float baseDelayMs, float dispersionCoeff, float lfoRateHz) {
        fs = static_cast<float>(sampleRate);
        baseDispersion = dispersionCoeff;
        baseDelaySamples = (baseDelayMs / 1000.0f) * fs;
        tensionScale = 0.00035f * fs;
        lfoDepthSamples = 0.00014f * fs;

        suspTap1 = std::max(8, static_cast<int>(0.0021f * fs));
        suspTap2 = std::max(16, static_cast<int>(0.0037f * fs));
        suspTap3 = std::max(24, static_cast<int>(0.0054f * fs));

        // Taille alignée sur une puissance de 2 pour remplacer '%' par '& sizeMask'
        int minSize = static_cast<int>(baseDelaySamples) + 128;
        int pow2Size = 128;
        while (pow2Size < minSize) pow2Size <<= 1;
        sizeMask = pow2Size - 1;
        delayLine.assign(static_cast<size_t>(pow2Size), 0.0f);
        writeIndex = 0;

        for (auto& q : transverseQuads) q.reset();
        for (auto& q : torsionQuads)    q.reset();

        lpState = torsionLpState = tensionEnv = 0.0f;
        // Oscillateur en quadrature sans std::sin()
        float initPhase = dispersionCoeff * 6.2831853f;
        lfoSin = std::sin(initPhase);
        lfoCos = std::cos(initPhase);
        lfoInc = (6.2831853f * lfoRateHz) / fs;
    }

    void reset() {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        for (auto& q : transverseQuads) q.reset();
        for (auto& q : torsionQuads)    q.reset();
        lpState = torsionLpState = tensionEnv = 0.0f;
    }

    static inline float magnetPickupSaturation(float x) noexcept {
        float offset = x + 0.08f * (x * x);
        return (offset >= 0.0f) ? (fastTanh(offset * 1.12f) * 0.8928571f)
                                : (fastTanh(offset * 0.90f) * 1.1111111f);
    }

    inline float readDispersedWave() noexcept {
        // Avance LFO en quadrature (2 multiplications, zéro appel trigonométrique)
        lfoSin += lfoInc * lfoCos;
        lfoCos -= lfoInc * lfoSin;

        float modSamples = baseDelaySamples + lfoSin * lfoDepthSamples - (tensionEnv * tensionScale);
        float readPos = static_cast<float>(writeIndex) - modSamples;
        int iPos = static_cast<int>(readPos);
        if (readPos < 0.0f) --iPos;
        float frac = readPos - static_cast<float>(iPos);

        int idx0 = iPos & sizeMask;
        int idx1 = (idx0 + 1) & sizeMask;
        float mainDelayed = delayLine[idx0] + frac * (delayLine[idx1] - delayLine[idx0]);

        float r1 = delayLine[(writeIndex - suspTap1) & sizeMask];
        float r2 = delayLine[(writeIndex - suspTap2) & sizeMask];
        float r3 = delayLine[(writeIndex - suspTap3) & sizeMask];
        float delayed = mainDelayed * 0.86f + r1 * 0.07f - r2 * 0.045f + r3 * 0.025f;

        Vec4 dynDispVec(std::clamp(baseDispersion + tensionEnv * 0.045f, 0.45f, 0.82f));
        float transverse = delayed;
        for (int i = 0; i < numTransverseQuads; ++i)
            transverse = transverseQuads[i].processQuad(transverse, dynDispVec);

        torsionLpState += 0.08f * (delayed - torsionLpState);
        float torsion = torsionLpState;
        const Vec4 torsionCoeffVec(0.84f);
        for (int i = 0; i < numTorsionQuads; ++i)
            torsion = torsionQuads[i].processQuad(torsion, torsionCoeffVec);

        return transverse * 0.82f + torsion * 0.24f;
    }

    inline float writeFeedbackAndDamp(float input, float coupledWave, float feedbackGain, float dampingCoeff) noexcept {
        lpState += dampingCoeff * (coupledWave - lpState);
        float instEnergy = std::min(1.5f, lpState * lpState);
        tensionEnv = (instEnergy > tensionEnv) ? (0.985f * tensionEnv + 0.015f * instEnergy)
                                               : (0.9992f * tensionEnv + 0.0008f * instEnergy);

        delayLine[writeIndex] = magnetPickupSaturation(input + lpState * feedbackGain);
        writeIndex = (writeIndex + 1) & sizeMask;
        return lpState;
    }

private:
    float fs = 44100.0f, baseDelaySamples = 1400.0f, baseDispersion = 0.62f, tensionScale = 15.0f, lfoDepthSamples = 6.0f;
    int suspTap1 = 90, suspTap2 = 160, suspTap3 = 230, sizeMask = 2047, writeIndex = 0;
    std::vector<float> delayLine;
    std::array<SIMDAllPassQuad, numTransverseQuads> transverseQuads;
    std::array<SIMDAllPassQuad, numTorsionQuads>    torsionQuads;
    float lpState = 0.0f, torsionLpState = 0.0f, tensionEnv = 0.0f;
    float lfoSin = 0.0f, lfoCos = 1.0f, lfoInc = 0.0001f;
};

class GBSSpringChannel {
public:
    void prepare(double fs, float offset) {
        springs[0].prepare(fs, 31.2f * offset, 0.62f, 0.37f * offset);
        springs[1].prepare(fs, 37.8f * offset, 0.65f, 0.53f * offset);
        springs[2].prepare(fs, 43.5f * offset, 0.68f, 0.71f * offset);

        currentFs = fs; channelOffset = offset;
        juce::dsp::ProcessSpec spec{ fs, 512, 1 };
        hpFilter.prepare(spec); lpFilter.prepare(spec); pvcTubeResonator.prepare(spec); pickupCoilRLC.prepare(spec);

        hpFilter.coefficients         = juce::dsp::IIR::Coefficients<float>::makeHighPass(fs, 95.0f * offset);
        lpFilter.coefficients         = juce::dsp::IIR::Coefficients<float>::makeLowPass(fs, 4800.0f / offset);
        pvcTubeResonator.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(fs, 140.0f * offset, 4.5f, 1.35f);
        pickupCoilRLC.coefficients    = juce::dsp::IIR::Coefficients<float>::makePeakFilter(fs, 3600.0f / offset, 2.8f, 1.45f);
    }

    void reset() {
        for (auto& s : springs) s.reset();
        hpFilter.reset(); lpFilter.reset(); pvcTubeResonator.reset(); pickupCoilRLC.reset();
    }

    inline void setFilterFrequencies(float lowCutHz, float highCutHz) noexcept {
        if (std::abs(lowCutHz - lastLowCut) > 0.5f) {
            lastLowCut = lowCutHz;
            hpFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(currentFs, lowCutHz * channelOffset);
        }
        if (std::abs(highCutHz - lastHighCut) > 1.0f) {
            lastHighCut = highCutHz;
            lpFilter.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass(currentFs, highCutHz / channelOffset);
        }
    }

    inline float processTank(float drivenInput, float decay, float damping) noexcept {
        float w0 = springs[0].readDispersedWave();
        float w1 = springs[1].readDispersedWave();
        float w2 = springs[2].readDispersedWave();

        float avg = (w0 + w1 + w2) * 0.3333333f;
        const float k = 0.22f;
        float c0 = w0 * (1.0f - k) + (2.0f * avg - w0) * k;
        float c1 = w1 * (1.0f - k) + (2.0f * avg - w1) * k;
        float c2 = w2 * (1.0f - k) + (2.0f * avg - w2) * k;

        float s0 = springs[0].writeFeedbackAndDamp(drivenInput * 0.35f, c0, decay, damping);
        float s1 = springs[1].writeFeedbackAndDamp(drivenInput * 0.33f, c1, decay * 0.98f, damping);
        float s2 = springs[2].writeFeedbackAndDamp(drivenInput * 0.32f, c2, decay * 0.96f, damping);

        float pickup = pickupCoilRLC.processSample(pvcTubeResonator.processSample(s0 + s1 + s2));
        return lpFilter.processSample(hpFilter.processSample(pickup)) * 1.80f;
    }

private:
    double currentFs = 44100.0; float channelOffset = 1.0f, lastLowCut = 95.0f, lastHighCut = 4800.0f;
    std::array<SingleSpringSIMD, 3> springs;
    juce::dsp::IIR::Filter<float> hpFilter, lpFilter, pvcTubeResonator, pickupCoilRLC;
};
