// GBS Mark III v1.5.0 (True Dense Spring FDN & Authentic Crash) - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>

inline float fastTanh(float x) noexcept {
    if (x < -4.5f) return -1.0f;
    if (x >  4.5f) return  1.0f;
    float x2 = x * x;
    return (x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))))
         / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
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
    void prepare(double oversampledFs, float tolerance = 1.0f) {
        fs = static_cast<float>(oversampledFs);
        cap.prepare(oversampledFs, 10.0e-6f * tolerance);
        ind.prepare(oversampledFs, 22.0e-3f / tolerance);
        float R_driver = 120.0f * tolerance;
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

    static inline float fastLangevin(float x) noexcept {
        float ax = std::abs(x);
        if (ax < 1.0e-3f) return x * 0.3333333f;
        if (ax > 10.0f)   return (x > 0.0f ? 1.0f : -1.0f) - (1.0f / x);
        float x2 = x * x;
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

class AllPassDiffuser {
public:
    void prepare(double fs, float delayMs, float feedback) {
        int len = std::max(8, static_cast<int>((delayMs / 1000.0) * fs));
        buffer.assign(static_cast<size_t>(len), 0.0f);
        idx = 0; g = feedback;
    }
    void reset() { std::fill(buffer.begin(), buffer.end(), 0.0f); idx = 0; }
    inline float process(float x) noexcept {
        float bufOut = buffer[idx];
        float v = x - g * bufOut;
        buffer[idx] = v;
        if (++idx >= static_cast<int>(buffer.size())) idx = 0;
        return bufOut + g * v;
    }
private:
    std::vector<float> buffer;
    int idx = 0; float g = 0.65f;
};
class GBSSpringChannel {
public:
    void prepare(double fs, float offset) {
        currentFs = static_cast<float>(fs);
        channelOffset = offset;

        const float diffMs[6] = { 4.3f, 7.1f, 11.3f, 16.7f, 23.1f, 29.7f };
        const float diffG[6]  = { 0.68f, 0.66f, 0.64f, 0.62f, 0.60f, 0.58f };
        for (int i = 0; i < 6; ++i)
            inputDiffusers[i].prepare(fs, diffMs[i] * offset, diffG[i]);

        const float tankMs[4] = { 37.3f, 44.9f, 53.7f, 61.9f };
        for (int i = 0; i < 4; ++i) {
            lineMs[i] = tankMs[i] * offset;
            int minSize = static_cast<int>((lineMs[i] / 1000.0f) * currentFs) + 128;
            int pow2Size = 128;
            while (pow2Size < minSize) pow2Size <<= 1;
            sizeMask[i] = pow2Size - 1;
            delayLines[i].assign(static_cast<size_t>(pow2Size), 0.0f);
            writeIdx[i] = 0; lpState[i] = 0.0f; apState[i] = 0.0f;
        }

        lfoSin = 0.0f; lfoCos = 1.0f;
        lfoInc = (6.2831853f * 0.42f * offset) / currentFs;

        juce::dsp::ProcessSpec spec{ fs, 512, 1 };
        hpFilter.prepare(spec); lpFilter.prepare(spec); pvcTubeResonator.prepare(spec); pickupCoilRLC.prepare(spec);
        hpFilter.coefficients         = juce::dsp::IIR::Coefficients<float>::makeHighPass(fs, 95.0f * offset);
        lpFilter.coefficients         = juce::dsp::IIR::Coefficients<float>::makeLowPass(fs, 4800.0f / offset);
        pvcTubeResonator.coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(fs, 138.0f * offset, 3.5f, 1.35f);
        pickupCoilRLC.coefficients    = juce::dsp::IIR::Coefficients<float>::makePeakFilter(fs, 3200.0f / offset, 2.2f, 1.35f);
    }

    void reset() {
        for (auto& d : inputDiffusers) d.reset();
        for (int i = 0; i < 4; ++i) {
            std::fill(delayLines[i].begin(), delayLines[i].end(), 0.0f);
            writeIdx[i] = 0; lpState[i] = 0.0f; apState[i] = 0.0f;
        }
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

    inline float processTank(float drivenInput, float decayParam, float dampingParam, float directCrash = 0.0f) noexcept {

        float diffused = drivenInput;
        for (int i = 0; i < 6; ++i) diffused = inputDiffusers[i].process(diffused);

        float normDecay = std::clamp((decayParam - 0.30f) / 0.62f, 0.0f, 1.0f);
        float rt60Seconds = 0.5f + normDecay * normDecay * 4.3f;
        // Courbe acoustique calibrée : 0% = brillant (alpha ~0.78), 100% = sombre/feutré (alpha ~0.035)
        float normDamp = std::clamp((dampingParam - 0.15f) / 0.70f, 0.0f, 1.0f);
        float dampCoeff = 0.78f * std::pow(0.045f, normDamp);

        lfoSin += lfoInc * lfoCos;
        lfoCos -= lfoInc * lfoSin;

        float out[4];
        for (int i = 0; i < 4; ++i) {
            float modMs = lineMs[i] + lfoSin * (0.28f * (i % 2 == 0 ? 1.0f : -1.0f));
            float readSamples = (modMs / 1000.0f) * currentFs;
            float readPos = static_cast<float>(writeIdx[i]) - readSamples;
            int iPos = static_cast<int>(readPos);
            if (readPos < 0.0f) --iPos;
            float frac = readPos - static_cast<float>(iPos);

            int idx0 = iPos & sizeMask[i];
            int idx1 = (idx0 + 1) & sizeMask[i];
            float raw = delayLines[i][idx0] + frac * (delayLines[i][idx1] - delayLines[i][idx0]);

            float apCoeff = 0.68f;
            float disp = -apCoeff * raw + apState[i];
            apState[i] = raw + apCoeff * disp;
            lpState[i] += dampCoeff * (disp - lpState[i]);

            float loopGain = std::pow(10.0f, (-3.0f * (lineMs[i] / 1000.0f)) / rt60Seconds);
            out[i] = lpState[i] * std::min(0.985f, loopGain);
        }

        float sumHalf = 0.5f * (out[0] + out[1] + out[2] + out[3]);
        for (int i = 0; i < 4; ++i) {
            float fbSignal = (sumHalf - out[i]) + diffused * 0.42f + directCrash * (i % 2 == 0 ? 0.65f : -0.55f);
            delayLines[i][writeIdx[i]] = fastTanh(fbSignal * 0.95f) * 1.0526f;
            writeIdx[i] = (writeIdx[i] + 1) & sizeMask[i];
        }

        float tankSum = (out[0] - out[1] + out[2] - out[3]) * 0.85f + directCrash * 0.85f;
        float colored = pickupCoilRLC.processSample(pvcTubeResonator.processSample(tankSum));
        return lpFilter.processSample(hpFilter.processSample(colored)) * 1.65f;
    }

private:
    float currentFs = 44100.0f, channelOffset = 1.0f, lastLowCut = 95.0f, lastHighCut = 4800.0f;
    std::array<AllPassDiffuser, 6> inputDiffusers;
    std::array<std::vector<float>, 4> delayLines;
    float lineMs[4] = { 37.3f, 44.9f, 53.7f, 61.9f };
    int sizeMask[4] = { 2047, 2047, 4095, 4095 };
    int writeIdx[4] = { 0, 0, 0, 0 };
    float lpState[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float apState[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float lfoSin = 0.0f, lfoCos = 1.0f, lfoInc = 0.0001f;
    juce::dsp::IIR::Filter<float> hpFilter, lpFilter, pvcTubeResonator, pickupCoilRLC;
};
