// GBS Mark III v1.5.0 - Copyright (C) 2026 - Licence GNU GPLv3
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

GBSMarkIIIProcessor::GBSMarkIIIProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout GBSMarkIIIProcessor::createLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"DRIVE", 1}, "Input Level",
        juce::NormalisableRange<float>(0.5f, 5.0f, 0.01f), 1.3f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            float db = 20.0f * std::log10(std::max(0.001f, v));
            return (db >= 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
        })));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"DECAY", 1}, "Spring Decay",
        juce::NormalisableRange<float>(0.30f, 0.92f, 0.01f), 0.78f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(0.6f + ((v - 0.30f) / 0.62f) * 3.4f, 1) + " s";
        })));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"DAMPING", 1}, "Damping",
        juce::NormalisableRange<float>(0.15f, 0.85f, 0.01f), 0.45f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(static_cast<int>(std::round(((v - 0.15f) / 0.70f) * 100.0f))) + " %";
        })));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"LOWCUT", 1}, "Low Cut",
        juce::NormalisableRange<float>(40.0f, 500.0f, 1.0f, 0.5f), 95.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(static_cast<int>(std::round(v))) + " Hz";
        })));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"HIGHCUT", 1}, "High Cut",
        juce::NormalisableRange<float>(1500.0f, 12000.0f, 10.0f, 0.5f), 4800.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return (v >= 1000.0f) ? (juce::String(v / 1000.0f, 1) + " kHz") : (juce::String(static_cast<int>(v)) + " Hz");
        })));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"NOISE", 1}, "Analog Noise",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.35f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            if (v < 0.01f) return juce::String("OFF");
            return juce::String(-85.0f + v * 25.0f, 0) + " dB";
        })));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"MIX", 1}, "Dry / Wet",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.35f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(static_cast<int>(std::round(v * 100.0f))) + " %";
        })));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"STEREO", 1}, "Stereo Mode", true));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"CRASH", 1}, "Spring Crash (MIDI C1)", false));
    return { p.begin(), p.end() };
}

void GBSMarkIIIProcessor::prepareToPlay(double sr, int samplesPerBlock) {
    oversampler.initProcessing(static_cast<size_t>(samplesPerBlock));
    oversampler.reset();
    wdfLeft.prepare(sr * 4.0, 1.000f); wdfRight.prepare(sr * 4.0, 1.045f);
    leftTank.prepare(sr, 1.0f); rightTank.prepare(sr, 1.035f);

    smoothedDrive.reset(sr * 4.0, 0.020);
    smoothedMix.reset(sr, 0.020);
    smoothedNoise.reset(sr, 0.020);
    smoothedDecay.reset(sr, 0.020);
    smoothedDamping.reset(sr, 0.020);

    smoothedDrive.setCurrentAndTargetValue(apvts.getRawParameterValue("DRIVE")->load());
    smoothedMix.setCurrentAndTargetValue(apvts.getRawParameterValue("MIX")->load());
    smoothedNoise.setCurrentAndTargetValue(apvts.getRawParameterValue("NOISE")->load());
    smoothedDecay.setCurrentAndTargetValue(apvts.getRawParameterValue("DECAY")->load());
    smoothedDamping.setCurrentAndTargetValue(apvts.getRawParameterValue("DAMPING")->load());

    lastL = lastR = 0.0f; crashSamplesRemaining = 0; prevCrashParamState = false; humPhase = 0.0;
    const float modalFreqs[3] = { 74.0f, 91.5f, 113.0f };
    for (int m = 0; m < 3; ++m) {
        int len = std::max(32, static_cast<int>(sr / modalFreqs[m]));
        springModalBuf[m].assign(static_cast<size_t>(len), 0.0f);
        springModalIdx[m] = 0; springModalLp[m] = 0.0f; springModalAp[m] = 0.0f;
    }
}

void GBSMarkIIIProcessor::releaseResources() {
    oversampler.reset(); wdfLeft.reset(); wdfRight.reset(); leftTank.reset(); rightTank.reset();
}
void GBSMarkIIIProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    smoothedDrive.setTargetValue(apvts.getRawParameterValue("DRIVE")->load());
    smoothedDecay.setTargetValue(apvts.getRawParameterValue("DECAY")->load());
    smoothedDamping.setTargetValue(apvts.getRawParameterValue("DAMPING")->load());
    smoothedNoise.setTargetValue(apvts.getRawParameterValue("NOISE")->load());
    smoothedMix.setTargetValue(apvts.getRawParameterValue("MIX")->load());

    float lowCut  = apvts.getRawParameterValue("LOWCUT")->load();
    float highCut = apvts.getRawParameterValue("HIGHCUT")->load();
    bool stereo   = apvts.getRawParameterValue("STEREO")->load() > 0.5f;
    bool crashParam = apvts.getRawParameterValue("CRASH")->load() > 0.5f;

    leftTank.setFilterFrequencies(lowCut, highCut);
    rightTank.setFilterFrequencies(lowCut, highCut);

    if (crashParam && !prevCrashParamState) {
        crashTotalSamples = std::max(1, static_cast<int>(getSampleRate() * 0.480)); crashSamplesRemaining = crashTotalSamples; 
        crashVelocity = 1.0f; crashFlashActive.store(true);
    }
    prevCrashParamState = crashParam;

    for (const auto metadata : midiMessages) {
        auto msg = metadata.getMessage();
        if (msg.isNoteOn() && msg.getNoteNumber() == 36) {
            crashTotalSamples = std::max(1, static_cast<int>(getSampleRate() * 0.480)); crashSamplesRemaining = crashTotalSamples; 
            crashVelocity = 0.4f + 0.8f * msg.getFloatVelocity(); crashFlashActive.store(true);
        }
    }

    juce::AudioBuffer<float> dryBuffer; dryBuffer.makeCopyOf(buffer);
    juce::dsp::AudioBlock<float> block(buffer);
    auto osBlock = oversampler.processSamplesUp(block);
    auto* osL = osBlock.getChannelPointer(0);
    auto* osR = osBlock.getNumChannels() > 1 ? osBlock.getChannelPointer(1) : nullptr;

    float maxPeak = 0.0f;
    for (size_t i = 0; i < osBlock.getNumSamples(); ++i) {
        float currentDrive = smoothedDrive.getNextValue();
        osL[i] = wdfLeft.processSample(osL[i], currentDrive);
        maxPeak = std::max(maxPeak, std::abs(osL[i]));
        if (osR != nullptr) { osR[i] = wdfRight.processSample(osR[i], currentDrive); maxPeak = std::max(maxPeak, std::abs(osR[i])); }
    }
    inputLevelPeak.store(maxPeak);
    oversampler.processSamplesDown(block);

    auto* L = buffer.getWritePointer(0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    const auto* dryL = dryBuffer.getReadPointer(0);
    const auto* dryR = buffer.getNumChannels() > 1 ? dryBuffer.getReadPointer(1) : nullptr;
    double phaseInc = (juce::MathConstants<double>::twoPi * 50.0) / getSampleRate();

    for (int n = 0; n < numSamples; ++n) {
        float decay = smoothedDecay.getNextValue();
        float damp  = smoothedDamping.getNextValue();
        float noise = smoothedNoise.getNextValue();
        float mix   = smoothedMix.getNextValue();

        float crashL = 0.0f, crashR = 0.0f;
        if (crashSamplesRemaining > 0) {
            int elapsed = crashTotalSamples - crashSamplesRemaining;
            float fs = static_cast<float>(getSampleRate());
            float t = static_cast<float>(elapsed) / fs;
            float progress = static_cast<float>(elapsed) / static_cast<float>(crashTotalSamples);
            float env = (1.0f - progress) * (1.0f - progress);

            // 1. Double oscillation chaotique (19.3 Hz + 31.7 Hz) -> rebonds irréguliers naturels
            float w1 = std::sin(juce::MathConstants<float>::twoPi * (19.3f - 5.0f * progress) * t);
            float w2 = std::sin(juce::MathConstants<float>::twoPi * (31.7f - 8.0f * progress) * t + 0.9f);
            float chaos = std::abs(w1 * 0.65f + w2 * 0.35f);

            // Seuil progressif + courbe quadratique : rebonds élastiques souples (moins secs)
            float threshold = 0.26f + 0.52f * progress;
            float rawContact = std::max(0.0f, (chaos - threshold) * 2.4f);
            float contact = rawContact * rawContact;

            // 2. Excitation métallique souple des spires en acier
            float rawL = (rng.nextFloat() * 2.0f - 1.0f) * contact * env * 4.5f;
            float rawR = (rng.nextFloat() * 2.0f - 1.0f) * contact * env * 4.5f;

            // Filtre passe-bande adouci (corps médium chaud et éclat arrondi)
            springModalLp[0] += 0.22f * (rawL - springModalLp[0]);
            springModalAp[0] += 0.055f * (springModalLp[0] - springModalAp[0]);
            float bandL = (springModalLp[0] - springModalAp[0]) + rawL * 0.02f;

            springModalLp[1] += 0.20f * (rawR - springModalLp[1]);
            springModalAp[1] += 0.052f * (springModalLp[1] - springModalAp[1]);
            float bandR = (springModalLp[1] - springModalAp[1]) + rawR * 0.02f;

            crashL = bandL * 2.8f * crashVelocity;
            crashR = bandR * 2.8f * crashVelocity;
            --crashSamplesRemaining;
        }

        float noiseAmp = (noise > 0.005f) ? (0.0000562f + (noise * noise * noise) * 0.0009438f) : 0.0f;
        float mainsHum = static_cast<float>(std::sin(humPhase) * 0.65 + std::sin(humPhase * 2.0) * 0.35) * (noiseAmp * 0.45f);
        humPhase += phaseInc;
        if (humPhase > juce::MathConstants<double>::twoPi) humPhase -= juce::MathConstants<double>::twoPi;

        float analogFloorL = (rng.nextFloat() * 2.0f - 1.0f) * noiseAmp + mainsHum;
        float analogFloorR = (rng.nextFloat() * 2.0f - 1.0f) * noiseAmp + mainsHum * 0.92f;

        float dL = L[n], dR = R ? R[n] : dL;
        float tL = (stereo ? dL : (dL + dR) * 0.5f);
        float tR = (stereo ? dR : (dL + dR) * 0.5f);

        float wetL = leftTank.processTank(tL + lastR * 0.02f, decay, damp, crashL) + analogFloorL;
        float wetR = rightTank.processTank(tR + lastL * 0.02f, decay, damp, crashR) + analogFloorR;
        lastL = wetL; lastR = wetR;

        float effectiveMix = (crashSamplesRemaining > 0 || std::abs(wetL) > 0.02f) ? std::max(mix, 0.55f) : mix;
        L[n] = dryL[n] * (1.0f - mix) + wetL * effectiveMix;
        if (R && dryR) R[n] = dryR[n] * (1.0f - mix) + wetR * effectiveMix;
    }
}

juce::AudioProcessorEditor* GBSMarkIIIProcessor::createEditor() { return new GBSMarkIIIEditor(*this); }
void GBSMarkIIIProcessor::getStateInformation(juce::MemoryBlock& dest) { if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest); }
void GBSMarkIIIProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GBSMarkIIIProcessor(); }
