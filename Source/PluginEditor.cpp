// GBS Mark III v1.1.0 - Copyright (C) 2026 - Licence GNU GPLv3
#include "PluginEditor.h"
#include <cmath>

void VintageKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                              float pos, float startAngle, float endAngle, juce::Slider&) {
    auto bounds = juce::Rectangle<float>(x, y, w, h); float kScale = w / 120.0f; bounds = bounds.reduced(14.0f * kScale);
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = startAngle + pos * (endAngle - startAngle);

    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.fillEllipse(centre.x - radius + 3.5f, centre.y - radius + 5.5f, radius * 2.0f, radius * 2.0f);

    const int numFlutes = 24;
    const float step = juce::MathConstants<float>::twoPi / numFlutes;
    juce::Path flutedBody;
    for (int k = 0; k < numFlutes; ++k) {
        float a0 = angle + k * step, aMid = a0 + step * 0.5f;
        float x0 = centre.x + std::cos(a0) * radius, y0 = centre.y + std::sin(a0) * radius;
        float x1 = centre.x + std::cos(aMid) * (radius * 0.89f), y1 = centre.y + std::sin(aMid) * (radius * 0.89f);
        if (k == 0) flutedBody.startNewSubPath(x0, y0); else flutedBody.lineTo(x0, y0);
        flutedBody.lineTo(x1, y1);
    }
    flutedBody.closeSubPath();

    juce::ColourGradient skirtGrad(juce::Colour(0xff383c47), centre.x - radius, centre.y - radius,
                                   juce::Colour(0xff090a0c), centre.x + radius, centre.y + radius, false);
    g.setGradientFill(skirtGrad);
    g.fillPath(flutedBody);

    for (int k = 0; k < numFlutes; ++k) {
        float a0 = angle + k * step;
        float light = std::cos(a0 + juce::MathConstants<float>::pi * 0.75f);
        g.setColour(light > 0.0f ? juce::Colours::white.withAlpha(0.12f + 0.32f * light)
                                 : juce::Colours::black.withAlpha(0.35f + 0.45f * (-light)));
        g.drawLine(centre.x + std::cos(a0) * (radius * 0.66f), centre.y + std::sin(a0) * (radius * 0.66f),
                   centre.x + std::cos(a0) * (radius * 0.99f), centre.y + std::sin(a0) * (radius * 0.99f), 1.6f);
    }

    float capR = radius * 0.65f;
    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillEllipse(centre.x - capR + 1.0f, centre.y - capR + 1.5f, capR * 2.0f, capR * 2.0f);
    juce::ColourGradient capGrad(juce::Colour(0xff525866), centre.x - capR * 0.8f, centre.y - capR * 0.8f,
                                 juce::Colour(0xff14161b), centre.x + capR * 0.9f, centre.y + capR * 0.9f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour(juce::Colour(0xffb8c0cc).withAlpha(0.75f));
    g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.2f);

    juce::Path pointer;
    pointer.addRoundedRectangle(-1.6f, -radius + 2.0f, 3.2f, radius * 0.86f, 1.0f);
    g.setColour(juce::Colours::whitesmoke);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

GBSMarkIIIEditor::GBSMarkIIIEditor(GBSMarkIIIProcessor& p) : AudioProcessorEditor(&p), processor(p) {
    setLookAndFeel(&vintageLnf);
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(880.0 / 310.0);
    setResizeLimits(660, 232, 1760, 620);
    setSize(880, 310);

    auto setupKnob = [this](juce::Slider& s) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 17);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe2e8f0));
        s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff0d0e11));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff383d47));
        addAndMakeVisible(s);
    };
    setupKnob(driveSlider); setupKnob(decaySlider); setupKnob(dampingSlider); setupKnob(mixSlider); setupKnob(noiseSlider);
    stereoButton.setColour(juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    addAndMakeVisible(stereoButton);

    crashButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff7f1d1d));
    crashButton.setColour(juce::TextButton::textColourOffId, juce::Colours::whitesmoke);
    crashButton.onStateChange = [this] {
        if (auto* param = processor.apvts.getParameter("CRASH")) {
            param->beginChangeGesture();
            param->setValueNotifyingHost(crashButton.isDown() ? 1.0f : 0.0f);
            param->endChangeGesture();
        }
    };
    addAndMakeVisible(crashButton);

    driveAtt   = std::make_unique<Attachment>(processor.apvts, "DRIVE", driveSlider);
    decayAtt   = std::make_unique<Attachment>(processor.apvts, "DECAY", decaySlider);
    dampingAtt = std::make_unique<Attachment>(processor.apvts, "DAMPING", dampingSlider);
    mixAtt     = std::make_unique<Attachment>(processor.apvts, "MIX", mixSlider);
    noiseAtt   = std::make_unique<Attachment>(processor.apvts, "NOISE", noiseSlider);
    stereoAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.apvts, "STEREO", stereoButton);

    driveSlider.textFromValueFunction = [](double v) { float db = 20.0f * std::log10(std::max(0.001, v)); return (db >= 0.0f ? "+" : "") + juce::String(db, 1) + " dB"; };
    decaySlider.textFromValueFunction = [](double v) { return juce::String(0.6 + ((v - 0.30) / 0.62) * 3.4, 1) + " s"; };
    dampingSlider.textFromValueFunction = [](double v) { return juce::String(static_cast<int>(std::round(((v - 0.15) / 0.70) * 100.0))) + " %"; };
    mixSlider.textFromValueFunction = [](double v) { return juce::String(static_cast<int>(std::round(v * 100.0))) + " %"; };
    noiseSlider.textFromValueFunction = [](double v) { return (v < 0.01) ? juce::String("OFF") : juce::String(-85.0 + v * 25.0, 0) + " dB"; };
    driveSlider.updateText(); decaySlider.updateText(); dampingSlider.updateText(); mixSlider.updateText(); noiseSlider.updateText();
    startTimerHz(30);
}

void GBSMarkIIIEditor::timerCallback() {
    currentLedLevel = currentLedLevel * 0.75f + processor.inputLevelPeak.load() * 0.25f;
    if (processor.crashFlashActive.exchange(false)) flashFrames = 6;
    crashButton.setColour(juce::TextButton::buttonColourId, (flashFrames-- > 0) ? juce::Colour(0xffef4444) : juce::Colour(0xff7f1d1d));
    repaint();
}

void GBSMarkIIIEditor::drawSineWaveGrid(juce::Graphics& g, juce::Rectangle<float> area) {
    g.saveState(); g.reduceClipRegion(area.toNearestInt());
    for (int w = 0; w < 7; ++w) {
        float yCenter = area.getY() + 14.0f + w * 13.0f;
        juce::Path wave;
        for (float x = area.getX(); x <= area.getRight(); x += 2.0f) {
            float y = yCenter + std::sin((x - area.getX()) * 0.042f + (w * 0.35f)) * 11.0f;
            if (x == area.getX()) wave.startNewSubPath(x, y); else wave.lineTo(x, y);
        }
        g.setColour(juce::Colours::whitesmoke.withAlpha(0.20f)); g.strokePath(wave, juce::PathStrokeType(1.3f));
    }
    g.restoreState();
}

void GBSMarkIIIEditor::drawXLRConnector(juce::Graphics& g, float cx, float cy, float r, const juce::String& label, bool isMale) {
    g.setColour(juce::Colour(0xffadb3bd)); g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour(juce::Colour(0xff23262b)); g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.5f);
    float innerR = r * 0.62f; g.setColour(juce::Colour(0xff0d0e10)); g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
    if (!isMale) { g.setColour(juce::Colour(0xffcfd4dc)); g.fillRect(cx - 5.0f, cy - r - 2.5f, 10.0f, 4.5f); }
    juce::Point<float> pins[3] = { { cx - innerR * 0.42f, cy - innerR * 0.15f }, { cx + innerR * 0.42f, cy - innerR * 0.15f }, { cx, cy + innerR * 0.45f } };
    for (auto& pt : pins) { g.setColour(isMale ? juce::Colour(0xffe2c068) : juce::Colour(0xff4c515a)); g.fillEllipse(pt.x - 2.3f, pt.y - 2.3f, 4.6f, 4.6f); }
    g.setColour(juce::Colours::whitesmoke); g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(label, static_cast<int>(cx - 32), static_cast<int>(cy + r + 3), 64, 14, juce::Justification::centred);
}

void GBSMarkIIIEditor::paint(juce::Graphics& g) {
    const float s = getWidth() / 880.0f;
    g.saveState();
    g.addTransform(juce::AffineTransform::scale(s));
    const float baseW = 880.0f;
    const float baseH = 310.0f;
    juce::ColourGradient bgGrad(juce::Colour(0xff1b1d22), 0.0f, 0.0f, juce::Colour(0xff101114), 0.0f, baseH, false);
    g.setGradientFill(bgGrad); g.fillAll();
    g.setColour(juce::Colour(0xffe6e9ef)); g.drawRoundedRectangle(juce::Rectangle<float>(0.0f, 0.0f, baseW, baseH).reduced(8.0f), 8.0f, 1.8f);

    float screws[4][2] = { { 18.0f, 18.0f }, { baseW - 18.0f, 18.0f }, { 18.0f, baseH - 18.0f }, { baseW - 18.0f, baseH - 18.0f } };
    for (auto& sc : screws) {
        g.setColour(juce::Colour(0xff646a75)); g.fillEllipse(sc[0] - 4.5f, sc[1] - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colour(0xff1c1e24)); g.drawLine(sc[0] - 3.0f, sc[1] - 2.0f, sc[0] + 3.0f, sc[1] + 2.0f, 1.3f);
    }

    drawSineWaveGrid(g, juce::Rectangle<float>(28.0f, 48.0f, baseW - 56.0f, 92.0f));
    g.setColour(juce::Colour(0xff131418).withAlpha(0.88f)); g.fillRect(32, 14, static_cast<int>(baseW - 64), 26);
    g.setColour(juce::Colours::whitesmoke); g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    g.drawText("BANDIVE", 36, 15, 110, 24, juce::Justification::left);
    g.setFont(juce::FontOptions(13.5f, juce::Font::plain));
    g.drawText("GREAT BRITISH SPRING   MARK III   -   V1.1.0", 132, 16, 420, 22, juce::Justification::left);

    drawXLRConnector(g, 62.0f, 96.0f, 21.0f, "IN A (L)", false); drawXLRConnector(g, 62.0f, 184.0f, 21.0f, "IN B (R)", false);
    drawXLRConnector(g, baseW - 62.0f, 96.0f, 21.0f, "OUT A (L)", true); drawXLRConnector(g, baseW - 62.0f, 184.0f, 21.0f, "OUT B (R)", true);

    juce::Slider* knobs[5] = { &driveSlider, &decaySlider, &dampingSlider, &mixSlider, &noiseSlider };
    const char* knobTitles[5] = { "INPUT LEVEL", "SPRING DECAY", "DAMPING", "DRY / WET", "ANALOG NOISE" };
    const float startA = juce::MathConstants<float>::pi * 1.25f;
    const float endA   = juce::MathConstants<float>::pi * 2.75f;

    for (int i = 0; i < 5; ++i) {
        // Coordonnées du Slider ramenées dans le repère de base 880x310
        auto sb = knobs[i]->getBounds().toFloat();
        float sx = sb.getX() / s;
        float sy = sb.getY() / s;
        float sw = sb.getWidth() / s;
        float sh = sb.getHeight() / s;
        float tbH = knobs[i]->getTextBoxHeight() / s;

        // Même calcul exact que JUCE pour la zone rotative : (sh - tbH) réduite de 14.0f
        float rotH = sh - tbH;
        float cx = sx + sw * 0.5f;
        float cy = sy + rotH * 0.5f;
        float kRad = (juce::jmin(sw, rotH) - 28.0f) * 0.5f;

        g.setColour(juce::Colour(0xff121317).withAlpha(0.94f));
        g.fillEllipse(cx - 58.0f, cy - 58.0f, 116.0f, 116.0f);

        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        for (int t = 0; t <= 20; ++t) {
            float tickA = startA + (t / 20.0f) * (endA - startA);
            bool isMajor = (t % 2 == 0);
            float rIn = kRad + (isMajor ? 3.5f : 4.5f);
            float rOut = kRad + (isMajor ? 9.5f : 7.0f);
            g.setColour(juce::Colours::whitesmoke.withAlpha(isMajor ? 0.92f : 0.45f));
            g.drawLine(cx + std::sin(tickA) * rIn, cy - std::cos(tickA) * rIn,
                       cx + std::sin(tickA) * rOut, cy - std::cos(tickA) * rOut, isMajor ? 1.4f : 0.9f);
            if (isMajor) {
                float rTxt = kRad + 16.0f;
                g.drawText(juce::String(t / 2), static_cast<int>(cx + std::sin(tickA) * rTxt - 8),
                           static_cast<int>(cy - std::cos(tickA) * rTxt - 6), 16, 12, juce::Justification::centred);
            }
        }

        g.setColour(juce::Colours::whitesmoke);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(knobTitles[i], static_cast<int>(cx - 55), 86, 110, 16, juce::Justification::centred);
    }

    juce::Colour ledCol = (currentLedLevel > 0.85f) ? juce::Colours::orangered : juce::Colour(0xff2ecc71);
    g.setColour(ledCol.withAlpha(juce::jlimit(0.25f, 1.0f, currentLedLevel * 1.4f)));
    g.fillEllipse(baseW - 54.0f, 20.0f, 12.0f, 12.0f);
    g.setColour(juce::Colours::whitesmoke); g.drawEllipse(baseW - 54.0f, 20.0f, 12.0f, 12.0f, 1.0f);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold)); g.drawText("PEAK", static_cast<int>(baseW - 96), 19, 36, 14, juce::Justification::right);
    g.restoreState();
}

void GBSMarkIIIEditor::resized() {
    const float s = getWidth() / 880.0f;
    auto sc = [s](int x, int y, int w, int h) {
        return juce::Rectangle<int>(juce::roundToInt(x * s), juce::roundToInt(y * s),
                                    juce::roundToInt(w * s), juce::roundToInt(h * s));
    };
    driveSlider.setBounds(sc(115, 108, 120, 134));
    decaySlider.setBounds(sc(247, 108, 120, 134));
    dampingSlider.setBounds(sc(380, 108, 120, 134));
    mixSlider.setBounds(sc(512, 108, 120, 134));
    noiseSlider.setBounds(sc(645, 108, 120, 134));
    for (auto* sl : { &driveSlider, &decaySlider, &dampingSlider, &mixSlider, &noiseSlider })
        sl->setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::roundToInt(62 * s), juce::roundToInt(17 * s));
    stereoButton.setBounds(sc(280, 260, 155, 24));
    crashButton.setBounds(sc(475, 258, 170, 26));
}
