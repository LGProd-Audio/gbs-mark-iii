// GBS Mark III v1.5.0 - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SpringTankDSP.h"

class GBSMarkIIIProcessor : public juce::AudioProcessor {
public:
    GBSMarkIIIProcessor();
    void prepareToPlay(double sr, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& dest) override;
    void setStateInformation(const void* data, int size) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inputLevelPeak { 0.0f };
    std::atomic<bool> crashFlashActive { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::dsp::Oversampling<float> oversampler { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    WDFDriverStage wdfLeft, wdfRight;
    GBSSpringChannel leftTank, rightTank;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDrive;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedNoise;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDamping;

    float lastL = 0.0f, lastR = 0.0f;
    int crashSamplesRemaining = 0;
    int crashTotalSamples = 1;
    float crashVelocity = 1.0f;
    std::vector<float> springModalBuf[3];
    int springModalIdx[3] = { 0, 0, 0 };
    float springModalLp[3] = { 0.0f, 0.0f, 0.0f };
    float springModalAp[3] = { 0.0f, 0.0f, 0.0f };
    bool prevCrashParamState = false;
    double humPhase = 0.0;
    juce::Random rng;
};
