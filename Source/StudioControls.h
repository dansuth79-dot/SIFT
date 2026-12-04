#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

/** The "Studio" finish: warm powder-coat hardware, dark inset screens,
    black satin knobs and signal-orange accents. */
namespace Studio
{
    const juce::Colour chassisTop  { 0xffebe8e1 }, chassisMid { 0xffddd9d1 }, chassisBot { 0xffd2cec5 };
    const juce::Colour plateTop    { 0xfff0ede7 }, plateBot   { 0xffe2ded6 };
    const juce::Colour screen      { 0xff16181b };
    const juce::Colour ink         { 0xff1c1d1f }, inkDim     { 0xff5a5650 };
    const juce::Colour scr         { 0xffece9e2 }, scrDim     { 0xff9a968f };
    const juce::Colour accent      { 0xffff5f1f }, accentScr  { 0xffff7a3d }, accentInk { 0xffb93c0a };
    const juce::Colour keyTop      { 0xfffbf9f5 }, keyBot     { 0xffe5e1d9 }, keyLip { 0xffb6afa3 }, keyInk { 0xff2a2826 };
    const juce::Colour accTop      { 0xffff7f45 }, accBot     { 0xfff0560f }, accLip { 0xffa33a0b }, accInk { 0xff1f0a02 };
    const juce::Colour ledOff      { 0xffc7c0b4 }, ok         { 0xff7fd18b };
    const juce::Colour tray        { 0x1f3c2d1e };
    const juce::Colour shadow      { 0xff3c2d1e };

    juce::Font ui (float size, bool bold = false);
    juce::Font mono (float size, bool bold = false);
    juce::Font wordmark (float size);
    juce::Font italic (float size);
    float textWidth (const juce::Font&, const juce::String&);

    void drawChassis (juce::Graphics&, juce::Rectangle<int>);
    void drawScrew (juce::Graphics&, juce::Point<float> centre, float angleDeg);
    void drawPlate (juce::Graphics&, juce::Rectangle<float>, float radius = 12.0f);
    void drawScreen (juce::Graphics&, juce::Rectangle<float>, float radius = 12.0f);
    void drawLed (juce::Graphics&, juce::Rectangle<float>, bool on, bool round = true);
    void drawSectionLabel (juce::Graphics&, const juce::String&, juce::Rectangle<int>, juce::Justification = juce::Justification::centredLeft);
    void drawSpaced (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Justification, float spacing);
}

//==============================================================================
/** Photoreal knob: the knurled grip and pointer rotate, the lighting stays put. */
class StudioKnob : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    enum class Mode { db, percent, bpmMin, bpmMax, steps };

    StudioKnob (const juce::String& label, Mode mode, int diameter);

    void setSteps (const juce::StringArray& s)   { steps = s; repaint(); }
    void setValue (double v, bool notify = true);
    double getValue() const                      { return value; }
    void setDefault (double v)                   { defaultValue = v; }
    juce::String getReadout() const;
    int getStepIndex() const;

    /** Lets the knob drive a plugin parameter. */
    void attach (juce::RangedAudioParameter& p);

    std::function<void (double)> onChange;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

    static juce::Point<int> preferredSize (int diameter) { return { diameter + 36, diameter + 36 + 26 }; }

private:
    double snapped (double v) const;
    juce::String label;
    Mode mode;
    int diameter;
    double value = 0.5, defaultValue = 0.5, dragStart = 0;
    float dragY = 0;
    bool active = false;
    juce::StringArray steps;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::RangedAudioParameter* param = nullptr;
};

//==============================================================================
/** A physical key with a lip, drop shadow and optional LED. */
class StudioKey : public juce::Button
{
public:
    enum class Style { normal, accent, small };

    StudioKey (const juce::String& text, Style s = Style::normal, bool hasLed = false);

    void setLatched (bool shouldBeLatched)   { latched = shouldBeLatched; repaint(); }
    bool isLatched() const                   { return latched; }
    void setIcon (juce::Path p)              { icon = std::move (p); repaint(); }

    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    Style style;
    bool hasLed, latched = false;
    juce::Path icon;
};

//==============================================================================
/** Slide switch with an LED and label. */
class StudioToggle : public juce::Button
{
public:
    explicit StudioToggle (const juce::String& text);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

//==============================================================================
/** Small screen readout with previous / next arrows. */
class StudioSelector : public juce::Component
{
public:
    StudioSelector (const juce::String& label, juce::StringArray options);

    int getIndex() const        { return index; }
    void setIndex (int i, bool notify = true);
    juce::String getText() const { return options[index]; }

    std::function<void()> onChange;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String label;
    juce::StringArray options;
    int index = 0;
    juce::ArrowButton prev { "prev", 0.5f, Studio::scrDim }, next { "next", 0.0f, Studio::scrDim };
};
