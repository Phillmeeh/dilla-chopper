#include "PluginEditor.h"

namespace pal
{
    const juce::Colour silver     { 0xffd6d7d8 };
    const juce::Colour silverDark { 0xffb9bbbd };
    const juce::Colour ink        { 0xff1e1e1e };
    const juce::Colour knob       { 0xff161616 };
    const juce::Colour amber      { 0xfff0be6a };
    const juce::Colour amberDeep  { 0xffd98a2b };
    const juce::Colour padWell    { 0xff161618 };
    const juce::Colour padOff     { 0xff27272b };
    const juce::Colour woodLight  { 0xff6e4326 };
    const juce::Colour woodDark   { 0xff3d2211 };
}

static juce::Font font (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

static constexpr float kStart = juce::MathConstants<float>::pi * (7.0f / 6.0f);
static constexpr float kEnd   = juce::MathConstants<float>::pi * (17.0f / 6.0f);

//==============================================================================
DesktopLookAndFeel::DesktopLookAndFeel()
{
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xee1a1a1a));
    setColour (juce::BubbleComponent::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::textColourId, pal::amber);
}

juce::Font DesktopLookAndFeel::getSliderPopupFont (juce::Slider&) { return font (13.0f, true); }

void DesktopLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                           float startAngle, float endAngle, juce::Slider&)
{
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = juce::jmin (w, h) * 0.5f - 1.0f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    g.setColour (juce::Colours::black.withAlpha (0.20f));
    g.fillEllipse (c.x - r - 1.5f, c.y - r - 0.5f, (r + 1.5f) * 2, (r + 1.5f) * 2);

    const int teeth = r > 30 ? 48 : 32;
    juce::Path skirt;
    for (int i = 0; i < teeth * 2; ++i)
    {
        const float a = angle + (float) i * juce::MathConstants<float>::pi / (float) teeth;
        const auto p = c.getPointOnCircumference (i % 2 == 0 ? r : r * 0.93f, a);
        if (i == 0) skirt.startNewSubPath (p); else skirt.lineTo (p);
    }
    skirt.closeSubPath();
    g.setColour (pal::knob);
    g.fillPath (skirt);
    g.setColour (juce::Colour (0xff2e2e2e));
    g.strokePath (skirt, juce::PathStrokeType (0.8f));

    const float cr = r * 0.78f;
    g.setColour (juce::Colour (0xff1d1d1d));
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
    g.setColour (juce::Colour (0xff353535));
    g.drawEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2, 1.2f);
    const float ir = cr * 0.62f;
    g.setColour (juce::Colour (0xff252525));
    g.drawEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2, 0.8f);

    g.setColour (juce::Colour (0xfff2f2f2));
    g.drawLine ({ c.getPointOnCircumference (r * 0.30f, angle), c.getPointOnCircumference (r * 0.96f, angle) },
                juce::jmax (2.0f, r * 0.07f));
}

void DesktopLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float, float,
                                           const juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) width * 0.5f;
    const float top = (float) y + 14.0f;
    const float bot = (float) (y + height) - 14.0f;

    // DJ Mixer calibration ticks along both sides of fader slot
    g.setColour (pal::ink.withAlpha (0.85f));
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = juce::jmap ((float) i, 0.0f, 10.0f, bot, top);
        const bool major = (i % 2 == 0);
        const float len = major ? 12.0f : 6.0f;
        g.drawHorizontalLine ((int) ty, cx - 10.0f - len, cx - 10.0f);
        g.drawHorizontalLine ((int) ty, cx + 10.0f, cx + 10.0f + len);
    }

    // Recessed dark fader track slot
    auto slot = juce::Rectangle<float> (cx - 4.0f, top - 4.0f, 8.0f, (bot - top) + 8.0f);
    g.setColour (juce::Colour (0xff0e0e10));
    g.fillRoundedRectangle (slot, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawRoundedRectangle (slot.expanded (0.5f), 3.0f, 1.0f);

    // Subtle glowing amber fill below fader thumb
    if (sliderPos < bot)
    {
        auto glow = juce::Rectangle<float> (cx - 2.0f, sliderPos, 4.0f, bot - sliderPos);
        g.setColour (pal::amberDeep.withAlpha (0.85f));
        g.fillRect (glow);
    }

    // Vintage DJ Mixer T-bar fader cap
    auto cap = juce::Rectangle<float> (44.0f, 24.0f).withCentre ({ cx, juce::jlimit (top, bot, sliderPos) });
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (cap.translated (0.0f, 2.5f), 3.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff363638), cap.getX(), cap.getY(),
                                             juce::Colour (0xff151517), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (juce::Colour (0xff555558));
    g.drawRoundedRectangle (cap, 3.0f, 1.0f);

    // Brushed top ridge & bright center pointer line
    g.setColour (juce::Colour (0xff242426));
    g.fillRect (cap.reduced (3.0f, 7.0f));
    g.setColour (juce::Colour (0xfff4f4f4));
    g.fillRect (cap.getX() + 3.0f, cap.getCentreY() - 1.2f, cap.getWidth() - 6.0f, 2.4f);
}

//==============================================================================
void VuMeter::paint (juce::Graphics& g)
{
    auto face = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff5c977), face.getCentreX(), face.getY() + face.getHeight() * 0.35f,
                                             juce::Colour (0xffd89a45), face.getX(), face.getBottom(), true));
    g.fillRect (face);

    const juce::Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.30f);
    const float radius = face.getHeight() * 1.08f;
    auto toAngle = [] (float db)
    {
        const float hi = std::pow (10.0f, 3.0f / 20.0f);
        const float v = std::pow (10.0f, juce::jlimit (-24.0f, 4.0f, db) / 20.0f);
        return juce::jmap (v / hi, -0.62f, 0.62f);
    };

    const juce::Colour ink (0xff1b1611), red (0xffc0281d);
    juce::Path arc, redArc;
    arc.addCentredArc (pivot.x, pivot.y, radius * 0.82f, radius * 0.82f, 0.0f, toAngle (-20), toAngle (0), true);
    redArc.addCentredArc (pivot.x, pivot.y, radius * 0.82f, radius * 0.82f, 0.0f, toAngle (0), toAngle (3), true);
    g.setColour (ink); g.strokePath (arc, juce::PathStrokeType (1.4f));
    g.setColour (red); g.strokePath (redArc, juce::PathStrokeType (4.0f));

    const float marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
    g.setFont (font (11.5f, true));
    for (float m : marks)
    {
        const float a = toAngle (m);
        g.setColour (m > 0 ? red : ink);
        g.drawLine ({ pivot.getPointOnCircumference (radius * 0.82f, a), pivot.getPointOnCircumference (radius * 0.90f, a) }, 1.5f);
        g.drawText (juce::String ((int) std::abs (m)),
                    juce::Rectangle<float> (24, 14).withCentre (pivot.getPointOnCircumference (radius * 0.97f, a)),
                    juce::Justification::centred);
    }

    g.setFont (font (19.0f, true));
    g.setColour (ink);
    g.drawText ("VU", face.withTrimmedTop (face.getHeight() * 0.50f).withHeight (22), juce::Justification::centred);

    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (face.toNearestInt());
        g.setColour (juce::Colour (0xff111111));
        g.drawLine ({ pivot, pivot.getPointOnCircumference (radius * 0.95f, toAngle (juce::jlimit (-21.0f, 3.5f, value))) }, 1.6f);
    }

    auto base = face.removeFromBottom (face.getHeight() * 0.17f);
    g.setColour (juce::Colour (0xff121212));
    g.fillRect (base);
    g.setColour (juce::Colour (0xff3a3a3a));
    g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre ({ base.getCentreX(), base.getCentreY() }));
}

//==============================================================================
ChopPadButton::ChopPadButton (int stepIndex) : stepIdx (stepIndex)
{
    setClickingTogglesState (true);
}

void ChopPadButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    const bool on = getToggleState();

    // Pad shadow
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 5.0f);

    if (on)
    {
        // Warm glowing backlit MPC rubber pad
        const juce::Colour topCol = playing ? juce::Colour (0xffffdf96) : juce::Colour (0xfff4c268);
        const juce::Colour botCol = playing ? juce::Colour (0xffe89f38) : juce::Colour (0xffc97e24);
        g.setGradientFill (juce::ColourGradient (topCol, r.getCentreX(), r.getY(),
                                                 botCol, r.getCentreX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (playing ? juce::Colours::white.withAlpha (0.9f) : juce::Colour (0xffffdfa0).withAlpha (0.65f));
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, playing ? 2.0f : 1.1f);
    }
    else
    {
        // Dark matte disengaged rubber pad (choked/muted)
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2e32), r.getCentreX(), r.getY(),
                                                 juce::Colour (0xff1e1e21), r.getCentreX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (playing ? pal::amber.withAlpha (0.65f) : juce::Colour (0xff3e3e44));
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, playing ? 1.6f : 1.0f);
    }

    if (highlighted || down)
    {
        g.setColour (juce::Colours::white.withAlpha (down ? 0.16f : 0.08f));
        g.fillRoundedRectangle (r, 5.0f);
    }

    // Top playhead LED bar
    auto led = juce::Rectangle<float> (r.getX() + 9.0f, r.getY() + 7.0f, r.getWidth() - 18.0f, 4.5f);
    g.setColour (playing ? juce::Colour (0xfffff5d6) : (on ? juce::Colour (0xff784510) : juce::Colour (0xff141416)));
    g.fillRoundedRectangle (led, 2.0f);

    // Small step label (01..16)
    g.setFont (font (9.0f, true));
    g.setColour (on ? juce::Colour (0xff3a2208).withAlpha (0.75f) : juce::Colour (0xff707078));
    g.drawText (juce::String (stepIdx + 1).paddedLeft ('0', 2),
                r.withTrimmedTop (15.0f).withHeight (12.0f), juce::Justification::centred);

    // Center bold mapped slice number (e.g. 3, 15, 4, 8) when engaged!
    g.setFont (font (22.0f, true));
    if (on)
    {
        g.setColour (juce::Colour (0xff1a1106));
        g.drawText (juce::String (mappedSlice),
                    r.withTrimmedTop (28.0f).withTrimmedBottom (10.0f), juce::Justification::centred);
    }
    else
    {
        g.setColour (juce::Colour (0xff484850));
        g.drawText ("--", r.withTrimmedTop (28.0f).withTrimmedBottom (10.0f), juce::Justification::centred);
    }
}

//==============================================================================
void LoopBarButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = getToggleState();

    g.setColour (on ? juce::Colour (0xff1b1b1d) : juce::Colour (0xff2b2b2e));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? pal::amber : juce::Colour (0xff4a4a50));
    g.drawRoundedRectangle (r, 4.0f, on ? 1.4f : 1.0f);

    if (highlighted || down)
    {
        g.setColour (juce::Colours::white.withAlpha (down ? 0.14f : 0.06f));
        g.fillRoundedRectangle (r, 4.0f);
    }

    // Small LED dot on left for toggleable loop buttons
    const bool showDot = getClickingTogglesState();
    if (showDot)
    {
        const juce::Point<float> lc (r.getX() + 11.0f, r.getCentreY());
        g.setColour (on ? pal::amber : juce::Colour (0xff45341b));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (lc));
    }

    g.setFont (font (10.5f, true));
    g.setColour (on ? pal::amber : juce::Colour (0xffd8d8dc));
    g.drawText (getButtonText(), showDot ? r.withTrimmedLeft (14.0f) : r, juce::Justification::centred);
}

//==============================================================================
FrontPanel::FrontPanel (DillaChopperProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);

    const juce::StringArray gainScale { "-12", "-6", "0", "+6", "+12" };
    const juce::StringArray tenScale  { "0", "5", "10" };

    // Left DJ Mixer Input
    addKnob ("input",    "INPUT",    "",       gainScale, 0.0,   74, 152, 184);

    // Right MPC3000 Groove/Tone/Delay (3 on top, 2 centered below) + Output
    addKnob ("swing",    "SWING",    "DILLA",  tenScale,  6.0,   54, 622, 140);
    addKnob ("choke",    "CHOKE",    "GATE",   tenScale,  3.0,   54, 728, 140);
    addKnob ("feedback", "FEEDBACK", "DELAY",  tenScale,  0.0,   54, 834, 140);
    addKnob ("warmth",   "MPC",      "WARMTH", tenScale,  4.0,   54, 675, 278);
    addKnob ("mix",      "DRY/WET",  "",       { "DRY", "", "", "", "WET" }, 100.0, 54, 781, 278);
    addKnob ("output",   "OUTPUT",   "",       gainScale, 0.0,   74, 962, 184);

    // Tall DJ Mixer RANDOMNESS Vertical Fader
    randomFader.setSliderStyle (juce::Slider::LinearVertical);
    randomFader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    randomFader.setPopupDisplayEnabled (true, true, this, 900);
    addAndMakeVisible (randomFader);
    randomAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "randomness", randomFader);
    randomFader.setDoubleClickReturnValue (true, 45.0);

    // Warm Amber VU Meter
    addAndMakeVisible (meterOut);

    // 1 BAR / 2 BAR / 4 BAR hardware loop selector buttons
    const char* loopLabels[3] = { "1 BAR", "2 BAR", "4 BAR" };
    for (int i = 0; i < 3; ++i)
    {
        loopBtns[(size_t) i] = std::make_unique<LoopBarButton> (loopLabels[i]);
        auto* b = loopBtns[(size_t) i].get();
        b->setClickingTogglesState (true);
        b->onClick = [this, i]()
        {
            if (auto* param = proc.apvts.getParameter ("looplen"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost ((float) i / 2.0f);
                param->endChangeGesture();
            }
            updateLoopButtons();
        };
        addAndMakeVisible (b);
    }

    // ALL ON / CLEAR quick pad buttons
    allOnBtn.onClick = [this]()
    {
        for (int i = 0; i < 16; ++i)
            if (auto* param = proc.apvts.getParameter ("pad" + juce::String (i + 1)))
                param->setValueNotifyingHost (1.0f);
    };
    clearBtn.onClick = [this]()
    {
        for (int i = 0; i < 16; ++i)
            if (auto* param = proc.apvts.getParameter ("pad" + juce::String (i + 1)))
                param->setValueNotifyingHost (i == 0 ? 1.0f : 0.0f);
    };
    addAndMakeVisible (allOnBtn);
    addAndMakeVisible (clearBtn);

    // 16 Backlit Drum Machine Pads along the bottom!
    for (int i = 0; i < 16; ++i)
    {
        pads[(size_t) i] = std::make_unique<ChopPadButton> (i);
        addAndMakeVisible (pads[(size_t) i].get());
        padAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            proc.apvts, "pad" + juce::String (i + 1), *pads[(size_t) i]));
    }

    lastSliceMap.fill (-99);
    updateLoopButtons();
    updatePadDisplay();

    setSize (W, H);
    startTimerHz (30);
}

FrontPanel::~FrontPanel() { setLookAndFeel (nullptr); }

void FrontPanel::addKnob (const juce::String& id, const juce::String& title, const juce::String& sub,
                          juce::StringArray scale, double defaultValue, int size, int cx, int cy)
{
    auto* k = knobs.add (new Knob());
    k->title = title; k->sub = sub; k->scale = scale; k->defaultValue = defaultValue;
    const float rad = (float) size * 0.5f;
    k->tickIn = rad + 4.5f; k->tickOut = rad + 10.0f; k->textR = rad + 18.0f;
    k->fontSize = size >= 70 ? 10.5f : 9.0f;
    k->minor = scale.size() == 3 ? 5 : 2;

    auto& s = k->slider;
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (kStart, kEnd, true);
    s.setPopupDisplayEnabled (true, true, this, 900);
    s.setMouseDragSensitivity (220);
    s.setBounds (cx - size / 2, cy - size / 2, size, size);
    addAndMakeVisible (s);
    sliderAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, s));
    s.setDoubleClickReturnValue (true, defaultValue);
}

void FrontPanel::updateLoopButtons()
{
    const int cur = juce::jlimit (0, 2, (int) std::round (proc.apvts.getRawParameterValue ("looplen")->load()));
    for (int i = 0; i < 3; ++i)
        loopBtns[(size_t) i]->setToggleState (i == cur, juce::dontSendNotification);
}

void FrontPanel::updatePadDisplay()
{
    const auto smap = proc.getCurrentSliceMap();
    const int playStep = proc.currentStep.load();
    if (smap != lastSliceMap || playStep != lastPlayStep)
    {
        lastSliceMap = smap;
        lastPlayStep = playStep;
        for (int i = 0; i < 16; ++i)
        {
            pads[(size_t) i]->setMappedSlice (smap[(size_t) i] >= 0 ? (smap[(size_t) i] + 1) : 0);
            pads[(size_t) i]->setPlaying (i == playStep);
        }
    }
}

void FrontPanel::timerCallback()
{
    const float target = juce::jmax (-21.0f, proc.meterOutDb.load() + 18.0f);
    needleOut += (target - needleOut) * 0.18f;
    meterOut.setValue (needleOut);

    updateLoopButtons();
    updatePadDisplay();

    const float bpm = proc.currentBpm.load();
    if (std::fabs (bpm - shownBpm) > 0.2f)
    {
        shownBpm = bpm;
        repaint (bpmArea());
    }

    const auto now = juce::Time::getMillisecondCounter();
    if (proc.clipIn.exchange (false))   clipInUntil  = now + 500;
    if (proc.clipOut.exchange (false))  clipOutUntil = now + 500;
    if (proc.chopTrig.exchange (false)) chopLedUntil = now + 130;

    const bool inOn = now < clipInUntil, outOn = now < clipOutUntil, chOn = now < chopLedUntil;
    if (inOn != clipInLit)  { clipInLit  = inOn;  repaint (clipInArea()); }
    if (outOn != clipOutLit){ clipOutLit = outOn; repaint (clipOutArea()); }
    if (chOn != chopLedLit) { chopLedLit = chOn;  repaint (chopLedArea()); }
}

void FrontPanel::drawKnobScale (juce::Graphics& g, const Knob& k)
{
    const auto c = k.slider.getBounds().toFloat().getCentre();
    const int n = k.scale.size();
    const int steps = (n - 1) * k.minor;
    g.setColour (pal::ink);
    for (int i = 0; i <= steps; ++i)
    {
        const float a = kStart + (float) i / (float) steps * (kEnd - kStart);
        const bool major = i % k.minor == 0;
        g.drawLine ({ c.getPointOnCircumference (k.tickIn, a),
                      c.getPointOnCircumference (major ? k.tickOut : (k.tickIn + k.tickOut) * 0.5f, a) }, major ? 1.3f : 0.85f);
    }
    g.setFont (font (k.fontSize));
    for (int i = 0; i < n; ++i)
    {
        const float a = kStart + (float) i / (float) (n - 1) * (kEnd - kStart);
        g.drawText (k.scale[i], juce::Rectangle<float> (34, 13).withCentre (c.getPointOnCircumference (k.textR, a)),
                    juce::Justification::centred);
    }
}

void FrontPanel::paint (juce::Graphics& g)
{
    const float w = (float) W, h = (float) H;
    constexpr float woodW = 36.0f;

    // 1. Brushed Silver Vibe Audio Desktop Metal Faceplate
    g.fillAll (pal::silver);
    juce::Random rng (76);
    for (int y = 0; y < H; ++y)
    {
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (rng.nextFloat() * 0.05f));
        g.drawHorizontalLine (y, woodW, w - woodW);
    }

    // 2. Warm Walnut Wood Side Cheeks (classic analog desktop drum machine / DJ mixer!)
    auto drawWoodCheek = [&] (float x0)
    {
        auto wr = juce::Rectangle<float> (x0, 0.0f, woodW, h);
        g.setGradientFill (juce::ColourGradient (pal::woodLight, x0, 0.0f,
                                                 pal::woodDark, x0 + woodW, 0.0f, false));
        g.fillRect (wr);
        juce::Random wrng (x0 < 10.0f ? 101 : 202);
        for (int ix = 0; ix < (int) woodW; ix += 2)
        {
            g.setColour ((wrng.nextBool() ? juce::Colour (0xff2b160a) : juce::Colour (0xff8a5734)).withAlpha (0.22f));
            g.drawVerticalLine ((int) x0 + ix, 0.0f, h);
        }
        // Dark seam shadow against metal faceplate
        const float seamX = (x0 < 10.0f) ? (x0 + woodW) : x0;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawVerticalLine ((int) seamX, 0.0f, h);
    };
    drawWoodCheek (0.0f);
    drawWoodCheek (w - woodW);

    // Chassis screws in metal corners
    auto screw = [&] (float x, float y)
    {
        g.setColour (juce::Colour (0xff1c1c1c));
        g.fillEllipse (x - 5.5f, y - 5.5f, 11, 11);
        g.setColour (juce::Colour (0xff5a5a5a));
        g.drawLine (x - 3.2f, y, x + 3.2f, y, 1.2f);
        g.drawLine (x, y - 3.2f, x, y + 3.2f, 1.2f);
    };
    screw (54, 20); screw (w - 54, 20); screw (54, h - 18); screw (w - 54, h - 18);

    // Top Header Bar divider
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.drawHorizontalLine (70, woodW + 14.0f, w - woodW - 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.68f));
    g.drawHorizontalLine (71, woodW + 14.0f, w - woodW - 14.0f);

    // Vertical section grooves in middle deck
    for (int gx : { 268, 566, 890 })
    {
        g.setColour (juce::Colours::black.withAlpha (0.26f));
        g.drawVerticalLine (gx, 84.0f, 354.0f);
        g.setColour (juce::Colours::white.withAlpha (0.68f));
        g.drawVerticalLine (gx + 1, 84.0f, 354.0f);
    }

    // Header Title
    g.setColour (pal::ink);
    g.setFont (font (24.0f, true));
    g.drawText ("DILLA CHOPPER", 300, 12, 480, 30, juce::Justification::centred);
    g.setFont (font (10.5f, true));
    g.drawText ("16-STEP SAMPLE CHOPPER  //  VIBE AUDIO", 300, 42, 480, 15, juce::Justification::centred);

    // Power pilot lamp + CHOP LED
    const juce::Point<float> lp (82.0f, 38.0f);
    g.setColour (juce::Colour (0xff222222));
    g.fillEllipse (juce::Rectangle<float> (15, 15).withCentre (lp));
    g.setColour (juce::Colour (0xffff9a2e));
    g.fillEllipse (juce::Rectangle<float> (8.5f, 8.5f).withCentre (lp));
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.fillEllipse (juce::Rectangle<float> (2.8f, 2.8f).withCentre (lp.translated (-1.4f, -1.4f)));

    auto drawLed = [&] (juce::Rectangle<float> r, const juce::String& label, bool lit,
                        juce::Colour onCol, juce::Colour offCol, juce::Colour glowCol)
    {
        const juce::Point<float> c (r.getX() + 9.0f, r.getCentreY());
        g.setColour (juce::Colour (0xff1a1a1a));
        g.fillEllipse (juce::Rectangle<float> (13, 13).withCentre (c));
        if (lit)
        {
            g.setColour (glowCol);
            g.fillEllipse (juce::Rectangle<float> (19, 19).withCentre (c));
        }
        g.setColour (lit ? onCol : offCol);
        g.fillEllipse (juce::Rectangle<float> (7.5f, 7.5f).withCentre (c));
        g.setColour (juce::Colours::white.withAlpha (lit ? 0.75f : 0.25f));
        g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre (c.translated (-1.2f, -1.2f)));
        g.setColour (pal::ink);
        g.setFont (font (9.5f, true));
        g.drawText (label, r.withTrimmedLeft (19.0f), juce::Justification::centredLeft);
    };
    drawLed (chopLedArea().toFloat(), "CHOP", chopLedLit,
             juce::Colour (0xffffb830), juce::Colour (0xff5a3c10), juce::Colour (0x66ffa822));
    drawLed (clipInArea().toFloat(), "CLIP", clipInLit,
             juce::Colour (0xffff3322), juce::Colour (0xff5a1410), juce::Colour (0x66ff2a1a));
    drawLed (clipOutArea().toFloat(), "CLIP", clipOutLit,
             juce::Colour (0xffff3322), juce::Colour (0xff5a1410), juce::Colour (0x66ff2a1a));

    // Recessed MPC-style BPM sync readout
    {
        auto br = bpmArea().toFloat();
        g.setColour (juce::Colour (0xff151517));
        g.fillRoundedRectangle (br, 4.0f);
        g.setColour (juce::Colour (0xff3a3a40));
        g.drawRoundedRectangle (br, 4.0f, 1.0f);
        g.setColour (pal::amber);
        g.setFont (font (12.0f, true));
        g.drawText (juce::String (shownBpm, 1) + " BPM", br, juce::Justification::centred);
    }

    // Section captions in middle deck
    g.setColour (pal::ink);
    g.setFont (font (10.5f, true));
    g.drawText ("LOOP WINDOW", 52, 286, 206, 14, juce::Justification::centred);

    // VU Meter bezel + caption
    {
        auto win = meterOut.getBounds().toFloat().expanded (8.0f);
        g.setColour (juce::Colour (0xff111111));
        g.fillRect (win);
        g.setColour (juce::Colour (0xff2c2c2c));
        g.drawRect (win.reduced (3.0f), 1.0f);
        g.setColour (pal::ink);
        g.setFont (font (11.0f, true));
        g.drawText ("OUTPUT VU", win.withY (win.getBottom() + 7).withHeight (14), juce::Justification::centred);
    }

    // DJ Mixer RANDOMNESS fader labels
    {
        const auto fb = randomFader.getBounds();
        g.setColour (pal::ink);
        g.setFont (font (11.5f, true));
        g.drawText ("RANDOMNESS", fb.getX() - 26, fb.getBottom() + 6, fb.getWidth() + 52, 15, juce::Justification::centred);
        g.setFont (font (9.0f));
        g.drawText ("CHOP ORDER", fb.getX() - 26, fb.getBottom() + 20, fb.getWidth() + 52, 12, juce::Justification::centred);
        g.setFont (font (9.0f, true));
        g.drawText ("100%", fb.getX() - 10, fb.getY() - 14, fb.getWidth() + 20, 13, juce::Justification::centred);
    }

    // Knob scales & labels
    for (auto* k : knobs)
    {
        drawKnobScale (g, *k);
        const auto b = k->slider.getBounds();
        g.setColour (pal::ink);
        g.setFont (font (11.5f, true));
        g.drawText (k->title, b.getX() - 22, b.getBottom() + 24, b.getWidth() + 44, 14, juce::Justification::centred);
        if (k->sub.isNotEmpty())
        {
            g.setFont (font (9.0f));
            g.drawText (k->sub, b.getX() - 22, b.getBottom() + 38, b.getWidth() + 44, 12, juce::Justification::centred);
        }
    }

    // Bottom Recessed 16-Pad Drum Machine Tray
    auto tray = juce::Rectangle<float> (54.0f, 368.0f, w - 108.0f, 148.0f);
    g.setColour (pal::padWell);
    g.fillRoundedRectangle (tray, 8.0f);
    g.setColour (juce::Colour (0xff3c3c42));
    g.drawRoundedRectangle (tray, 8.0f, 1.5f);

    // Beat markers inside tray header (BEAT 1 | BEAT 2 | BEAT 3 | BEAT 4)
    g.setFont (font (9.5f, true));
    const float padStripX = 68.0f;
    const float padStripW = w - 136.0f;
    const float beatW = padStripW / 4.0f;
    for (int b = 0; b < 4; ++b)
    {
        const float bx = padStripX + b * beatW;
        g.setColour (pal::amber.withAlpha (0.72f));
        g.drawText ("BEAT " + juce::String (b + 1),
                    juce::Rectangle<float> (bx, 374.0f, beatW, 14.0f), juce::Justification::centred);
        if (b > 0)
        {
            g.setColour (juce::Colour (0xff34343a));
            g.drawVerticalLine ((int) bx, 376.0f, 506.0f);
        }
    }

    // Outer border
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawRect (0.0f, 0.0f, w, h, 1.0f);
}

void FrontPanel::resized()
{
    // Top-right quick pad buttons
    allOnBtn.setBounds (862, 26, 74, 24);
    clearBtn.setBounds (944, 26, 74, 24);

    // Loop window selector (1 BAR / 2 BAR / 4 BAR) below Input knob
    for (int i = 0; i < 3; ++i)
        loopBtns[(size_t) i]->setBounds (54 + i * 68, 306, 62, 28);

    // Center VU Meter + Tall DJ Mixer RANDOMNESS Vertical Fader
    meterOut.setBounds (290, 134, 166, 128);
    randomFader.setBounds (482, 108, 70, 206);

    // Bottom 16 Drum Machine Pads (grouped cleanly across 4 beats)
    const int stripX = 68;
    const int stripW = W - 136; // 944px
    const int beatGap = 10;
    const int padGap = 4;
    const int totalGaps = 3 * beatGap + 12 * padGap; // 30 + 48 = 78
    const int padW = (stripW - totalGaps) / 16;      // 54px each!
    const int padY = 394;
    const int padH = 110;

    int cx = stripX + 1;
    for (int i = 0; i < 16; ++i)
    {
        pads[(size_t) i]->setBounds (cx, padY, padW, padH);
        cx += padW + ((i % 4 == 3) ? beatGap : padGap);
    }
}

//==============================================================================
DillaChopperEditor::DillaChopperEditor (DillaChopperProcessor& p) : AudioProcessorEditor (&p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (FrontPanel::W / 2, FrontPanel::H / 2, FrontPanel::W * 2, FrontPanel::H * 2);
    getConstrainer()->setFixedAspectRatio ((double) FrontPanel::W / FrontPanel::H);
    setSize (FrontPanel::W, FrontPanel::H);
}

void DillaChopperEditor::resized()
{
    panel.setBounds (0, 0, FrontPanel::W, FrontPanel::H);
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) FrontPanel::W));
}
