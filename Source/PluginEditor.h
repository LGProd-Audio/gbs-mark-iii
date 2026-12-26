// GBS Mark III v1.0.0 - Copyright (C) 2026 - Licence GNU GPLv3
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class VintageKnobLookAndFeel : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
};

class GBSMarkIIIEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit GBSMarkIIIEditor(GBSMarkIIIProcessor&);
    ~GBSMarkIIIEditor() override { setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void drawXLRConnector(juce::Graphics& g, float cx, float cy, float radius, const juce::String& label, bool isMale);
    void drawSineWaveGrid(juce::Graphics& g, juce::Rectangle<float> area);

    GBSMarkIIIProcessor& processor;
    VintageKnobLookAndFeel vintageLnf;
    juce::Slider driveSlider, decaySlider, dampingSlider, mixSlider, noiseSlider;
    juce::ToggleButton stereoButton { "STEREO / MONO" };
    juce::TextButton crashButton { "SPRING CRASH [C1]" };
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> driveAtt, decayAtt, dampingAtt, mixAtt, noiseAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> stereoAtt;
    float currentLedLevel = 0.0f;
    int flashFrames = 0;
};
