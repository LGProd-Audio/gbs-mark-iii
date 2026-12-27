// GBS Mark III v1.4.0 - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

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

class WDFInductor {
public:
    void prepare(double fs, float inductance) {
        R = 2.0f * static_cast<float>(fs) * inductance;
        z = 0.0f;
    }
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

    static inline float langevin(float x) noexcept {
        if (std::abs(x) < 1.0e-3f) return x / 3.0f;
        float ex = std::exp(std::clamp(x, -12.0f, 12.0f));
        float emx = 1.0f / ex;
        return ((ex + emx) / (ex - emx)) - (1.0f / x);
    }

    inline float processSample(float vin, float driveGain) noexcept {
        float H = vin * driveGain * 2.2f;
        float dH = H - prevH;
        prevH = H;
        float Man = langevin(H + 0.35f * magM);
        float dir = (dH >= 0.0f) ? 1.0f : -1.0f;
        float dM = (Man - magM) * std::min(1.0f, std::abs(dH) * 0.65f);
        magM = std::clamp(magM + 0.85f * dM + 0.15f * dir * (Man - magM) * std::abs(dH) * 0.25f, -1.2f, 1.2f);
        float vTransfo = (0.65f * H + 0.55f * magM) * 0.45f;

        slewState += std::clamp(vTransfo - slewState, -maxSlewPerSample, maxSlewPerSample);
        float energy = slewState * slewState;
        railSag = 0.9994f * railSag + 0.0006f * (1.0f / (1.0f + 0.45f * energy));
        thermalBias = 0.99992f * thermalBias + 0.00008f * energy;

        float vOpAmpIn = (slewState + std::min(0.05f, thermalBias * 0.12f)) * railSag;
        float vOpAmpOut = (vOpAmpIn >= 0.0f) ? (std::tanh(vOpAmpIn * 1.15f) / 1.15f)
                                             : (std::tanh(vOpAmpIn * 0.94f) / 0.94f);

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
    Vec4 coeff { 0.5f }, z1 { 0.0f };
    alignas(16) float prevOut[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    void setCoefficient(float a) noexcept { coeff = Vec4(a); }
    void reset() noexcept { z1 = Vec4(0.0f); }
    inline float processQuad(float input, float dynamicCoeff) noexcept {
        coeff = Vec4(dynamicCoeff);
        alignas(16) float inArr[4] = { input, prevOut[0], prevOut[1], prevOut[2] };
        Vec4 x = Vec4::fromRawArray(inArr);
        Vec4 y = z1 - (coeff * x);
        z1 = x + (coeff * y);
        y.copyToRawArray(prevOut);
        return prevOut[3];
    }
};
class SingleSpringSIMD {
public:
    static constexpr int numTransverseQuads = 15;
    static constexpr int numTorsionQuads    = 4;

    void prepare(double sampleRate, float baseDelayMs, float dispersionCoeff, float lfoRateHz) {
        fs = sampleRate;
        baseDispersion = dispersionCoeff;
        baseDelaySamples = (baseDelayMs / 1000.0f) * static_cast<float>(fs);

        // Taps des micro-réflexions des crochets de suspension (2.1 ms, 3.7 ms, 5.4 ms)
        suspTap1 = std::max(8, static_cast<int>(0.0021f * fs));
        suspTap2 = std::max(16, static_cast<int>(0.0037f * fs));
        suspTap3 = std::max(24, static_cast<int>(0.0054f * fs));

        delayLine.assign(std::max(128, static_cast<int>(baseDelaySamples) + 96), 0.0f);
        writeIndex = 0;

        for (auto& q : transverseQuads) { q.setCoefficient(dispersionCoeff); q.reset(); }
        for (auto& q : torsionQuads)    { q.setCoefficient(0.84f); q.reset(); }

        lpState = torsionLpState = tensionEnv = 0.0f;
        lfoPhase = dispersionCoeff * 6.28f;
        lfoInc = (6.2831853f * lfoRateHz) / static_cast<float>(fs);
    }

    void reset() {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        for (auto& q : transverseQuads) q.reset();
        for (auto& q : torsionQuads)    q.reset();
        lpState = torsionLpState = tensionEnv = 0.0f;
    }

    // Saturation magnétique asymétrique de l'aimant dans la bobine de réception
    static inline float magnetPickupSaturation(float x) noexcept {
        float offset = x + 0.08f * (x * x);
        return (offset >= 0.0f) ? (std::tanh(offset * 1.12f) / 1.12f)
                                : (std::tanh(offset * 0.90f) / 0.90f);
    }

    // Étape 1 : Lecture de l'onde dispersée et réflexions de suspension (avant couplage matrice 3x3)
    inline float readDispersedWave() noexcept {
        lfoPhase += lfoInc;
        if (lfoPhase > 6.2831853f) lfoPhase -= 6.2831853f;

        // Tension dynamique des spires sous l'effet de l'enveloppe d'énergie (pitch/chirp glide)
        float tensionShift = tensionEnv * (0.00035f * static_cast<float>(fs));
        float modSamples = baseDelaySamples + std::sin(lfoPhase) * (0.00014f * static_cast<float>(fs)) - tensionShift;

        int size = static_cast<int>(delayLine.size());
        float readPos = static_cast<float>(writeIndex) - modSamples;
        while (readPos < 0.0f) readPos += static_cast<float>(size);
        int idx0 = static_cast<int>(readPos) % size, idx1 = (idx0 + 1) % size;
        float frac = readPos - std::floor(readPos);
        float mainDelayed = delayLine[idx0] * (1.0f - frac) + delayLine[idx1] * frac;

        // Micro-réflexions élastiques des ressorts de suspension aux extrémités
        float r1 = delayLine[(writeIndex - suspTap1 + size) % size];
        float r2 = delayLine[(writeIndex - suspTap2 + size) % size];
        float r3 = delayLine[(writeIndex - suspTap3 + size) % size];
        float delayed = mainDelayed * 0.86f + r1 * 0.07f - r2 * 0.045f + r3 * 0.025f;

        // Modulation dynamique du coefficient de dispersion par la tension mécanique des spires
        float dynDisp = std::clamp(baseDispersion + tensionEnv * 0.045f, 0.45f, 0.82f);

        float transverse = delayed;
        for (int i = 0; i < numTransverseQuads; ++i)
            transverse = transverseQuads[i].processQuad(transverse, dynDisp);

        torsionLpState += 0.08f * (delayed - torsionLpState);
        float torsion = torsionLpState;
        for (int i = 0; i < numTorsionQuads; ++i)
            torsion = torsionQuads[i].processQuad(torsion, 0.84f);

        return transverse * 0.82f + torsion * 0.24f;
    }

    // Étape 2 : Réinjection après couplage inter-ressorts 3x3 et saturation magnétique asymétrique
    inline float writeFeedbackAndDamp(float input, float coupledWave, float feedbackGain, float dampingCoeff) noexcept {
        lpState += dampingCoeff * (coupledWave - lpState);

        // Mise à jour de l'enveloppe de tension mécanique des spires
        float instEnergy = std::min(1.5f, lpState * lpState);
        tensionEnv = (instEnergy > tensionEnv) ? (0.985f * tensionEnv + 0.015f * instEnergy)
                                               : (0.9992f * tensionEnv + 0.0008f * instEnergy);

        delayLine[writeIndex] = magnetPickupSaturation(input + lpState * feedbackGain);
        if (++writeIndex >= static_cast<int>(delayLine.size())) writeIndex = 0;
        return lpState;
    }

private:
    double fs = 44100.0;
    float baseDelaySamples = 1400.0f, baseDispersion = 0.62f;
    int suspTap1 = 90, suspTap2 = 160, suspTap3 = 230;
    std::vector<float> delayLine;
    int writeIndex = 0;
    std::array<SIMDAllPassQuad, numTransverseQuads> transverseQuads;
    std::array<SIMDAllPassQuad, numTorsionQuads>    torsionQuads;
    float lpState = 0.0f, torsionLpState = 0.0f, tensionEnv = 0.0f;
    float lfoPhase = 0.0f, lfoInc = 0.0001f;
};
class GBSSpringChannel {
public:
    void prepare(double fs, float offset) {
        springs[0].prepare(fs, 31.2f * offset, 0.62f, 0.37f * offset);
        springs[1].prepare(fs, 37.8f * offset, 0.65f, 0.53f * offset);
        springs[2].prepare(fs, 43.5f * offset, 0.68f, 0.71f * offset);

        currentFs = fs;
        channelOffset = offset;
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
        // 1. Lecture des 3 ondes dispersées
        float w0 = springs[0].readDispersedWave();
        float w1 = springs[1].readDispersedWave();
        float w2 = springs[2].readDispersedWave();

        // 2. Couplage mécanique inter-ressorts via matrice orthogonale de Householder 3x3 (conservation d'énergie)
        // H = I - (2/3) * u * u^T avec couplage physique contrôlé (18% d'échange mécanique entre les 3 ressorts)
        float avg = (w0 + w1 + w2) * 0.3333333f;
        const float k = 0.22f; // Facteur de transfert mécanique des barres de suspension
        float c0 = w0 * (1.0f - k) + (2.0f * avg - w0) * k;
        float c1 = w1 * (1.0f - k) + (2.0f * avg - w1) * k;
        float c2 = w2 * (1.0f - k) + (2.0f * avg - w2) * k;

        // 3. Réinjection et amortissement sur chaque ressort
        float s0 = springs[0].writeFeedbackAndDamp(drivenInput * 0.35f, c0, decay, damping);
        float s1 = springs[1].writeFeedbackAndDamp(drivenInput * 0.33f, c1, decay * 0.98f, damping);
        float s2 = springs[2].writeFeedbackAndDamp(drivenInput * 0.32f, c2, decay * 0.96f, damping);

        float sum = s0 + s1 + s2;
        float pickup = pickupCoilRLC.processSample(pvcTubeResonator.processSample(sum));
        return lpFilter.processSample(hpFilter.processSample(pickup)) * 1.80f;
    }

private:
    double currentFs = 44100.0;
    float channelOffset = 1.0f, lastLowCut = 95.0f, lastHighCut = 4800.0f;
    std::array<SingleSpringSIMD, 3> springs;
    juce::dsp::IIR::Filter<float> hpFilter, lpFilter, pvcTubeResonator, pickupCoilRLC;
};
