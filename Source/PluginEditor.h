#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>

class DesktopLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DesktopLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
};

class VuMeter : public juce::Component
{
public:
    VuMeter() { setOpaque (true); }
    void setValue (float vu) { value = vu; repaint(); }
    void paint (juce::Graphics&) override;
private:
    float value = -21.0f;
};

class ChopPadButton : public juce::ToggleButton
{
public:
    explicit ChopPadButton (int stepIndex);
    void setMappedSlice (int slice1to16) { mappedSlice = slice1to16; repaint(); }
    void setPlaying (bool isNowPlaying)  { playing = isNowPlaying; repaint(); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    int stepIdx = 0;
    int mappedSlice = 1;
    bool playing = false;
};

class LoopBarButton : public juce::TextButton
{
public:
    explicit LoopBarButton (const juce::String& label) : juce::TextButton (label) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

class FrontPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1080, H = 540;
    explicit FrontPanel (DillaChopperProcessor&);
    ~FrontPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::String title, sub;
        juce::StringArray scale;
        float tickIn, tickOut, textR, fontSize;
        int minor;
        double defaultValue;
    };

    void timerCallback() override;
    void addKnob (const juce::String& id, const juce::String& title, const juce::String& sub,
                  juce::StringArray scale, double defaultValue, int size, int cx, int cy);
    void drawKnobScale (juce::Graphics&, const Knob&);
    void updateLoopButtons();
    void updatePadDisplay();

    DillaChopperProcessor& proc;
    DesktopLookAndFeel lnf;
    juce::OwnedArray<Knob> knobs;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> padAtts;

    juce::Slider randomFader;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> randomAtt;

    VuMeter meterOut;
    std::array<std::unique_ptr<ChopPadButton>, 16> pads;
    std::array<std::unique_ptr<LoopBarButton>, 3> loopBtns;
    LoopBarButton allOnBtn { "ALL ON" }, clearBtn { "CLEAR" };

    float needleOut = -21.0f;
    juce::uint32 clipInUntil = 0, clipOutUntil = 0, chopLedUntil = 0;
    bool clipInLit = false, clipOutLit = false, chopLedLit = false;
    int lastPlayStep = -1;
    std::array<int, 16> lastSliceMap {};
    float shownBpm = 87.0f;

    juce::Rectangle<int> clipInArea()  const { return { 126, 98, 56, 18 }; }
    juce::Rectangle<int> clipOutArea() const { return { 938, 98, 56, 18 }; }
    juce::Rectangle<int> chopLedArea() const { return { 104, 28, 72, 20 }; }
    juce::Rectangle<int> bpmArea()     const { return { 184, 24, 94, 28 }; }
};

class DillaChopperEditor : public juce::AudioProcessorEditor
{
public:
    explicit DillaChopperEditor (DillaChopperProcessor&);
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override;
private:
    FrontPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DillaChopperEditor)
};
