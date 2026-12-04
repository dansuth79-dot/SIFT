#include "StudioControls.h"

using namespace juce;

//==============================================================================
namespace Studio
{
    Font ui (float size, bool bold)
    {
       #if JUCE_WINDOWS
        return Font (FontOptions ("Segoe UI", size, bold ? Font::bold : Font::plain));
       #elif JUCE_MAC
        return Font (FontOptions ("Helvetica Neue", size, bold ? Font::bold : Font::plain));
       #else
        return Font (FontOptions (size, bold ? Font::bold : Font::plain));
       #endif
    }

    Font mono (float size, bool bold)
    {
       #if JUCE_WINDOWS
        return Font (FontOptions ("Consolas", size, bold ? Font::bold : Font::plain));
       #elif JUCE_MAC
        return Font (FontOptions ("Menlo", size, bold ? Font::bold : Font::plain));
       #else
        return Font (FontOptions (Font::getDefaultMonospacedFontName(), size, bold ? Font::bold : Font::plain));
       #endif
    }

    Font wordmark (float size)
    {
       #if JUCE_WINDOWS || JUCE_MAC
        return Font (FontOptions ("Arial Black", size, Font::plain)).withExtraKerningFactor (0.2f);
       #else
        return Font (FontOptions (size, Font::bold)).withExtraKerningFactor (0.2f);
       #endif
    }

    float textWidth (const Font& f, const String& s)
    {
        return GlyphArrangement::getStringWidth (f, s);
    }

    Font italic (float size)
    {
        return ui (size).italicised();
    }

    void drawChassis (Graphics& g, Rectangle<int> r)
    {
        ColourGradient grad (chassisTop, 0.0f, (float) r.getY(), chassisBot, 0.0f, (float) r.getBottom(), false);
        grad.addColour (0.55, chassisMid);
        g.setGradientFill (grad);
        g.fillRect (r);

        // fine powder-coat grain
        g.setColour (Colours::black.withAlpha (0.018f));
        for (int y = r.getY(); y < r.getBottom(); y += 3)
            g.drawHorizontalLine (y, (float) r.getX(), (float) r.getRight());

        g.setColour (Colours::white.withAlpha (0.95f));
        g.drawHorizontalLine (r.getY(), (float) r.getX(), (float) r.getRight());
        g.setColour (Colours::black.withAlpha (0.12f));
        g.drawHorizontalLine (r.getBottom() - 2, (float) r.getX(), (float) r.getRight());
        g.drawHorizontalLine (r.getBottom() - 1, (float) r.getX(), (float) r.getRight());
    }

    void drawScrew (Graphics& g, Point<float> c, float angleDeg)
    {
        auto r = Rectangle<float> (9.0f, 9.0f).withCentre (c);
        DropShadow (Colours::black.withAlpha (0.45f), 3, { 0, 1 }).drawForRectangle (g, r.toNearestInt());
        ColourGradient grad (Colour (0xffd4d7db), r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.3f,
                             Colour (0xff3c3e41), r.getRight(), r.getBottom(), true);
        grad.addColour (0.55, Colour (0xff7b7f84));
        g.setGradientFill (grad);
        g.fillEllipse (r);
        Path slot;
        slot.addRectangle (-3.5f, -0.75f, 7.0f, 1.5f);
        g.setColour (Colour (0xd91e1f21));
        g.fillPath (slot, AffineTransform::rotation (degreesToRadians (angleDeg)).translated (c));
    }

    void drawPlate (Graphics& g, Rectangle<float> r, float radius)
    {
        Path p;
        p.addRoundedRectangle (r, radius);
        DropShadow (shadow.withAlpha (0.30f), 22, { 0, 10 }).drawForPath (g, p);
        DropShadow (shadow.withAlpha (0.14f), 4, { 0, 2 }).drawForPath (g, p);

        g.setGradientFill (ColourGradient (plateTop, 0.0f, r.getY(), plateBot, 0.0f, r.getBottom(), false));
        g.fillPath (p);

        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);
        g.setColour (Colours::white.withAlpha (0.95f));
        g.drawRoundedRectangle (r.translated (0.0f, 1.0f).reduced (0.5f), radius, 1.0f);
        g.setColour (Colours::black.withAlpha (0.07f));
        g.drawRoundedRectangle (r.translated (0.0f, -1.0f).reduced (0.5f), radius, 1.0f);
    }

    void drawScreen (Graphics& g, Rectangle<float> r, float radius)
    {
        // light catching the bottom lip of the cut-out
        g.setColour (Colours::white.withAlpha (0.85f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), radius);

        Path p;
        p.addRoundedRectangle (r, radius);
        g.setColour (screen);
        g.fillPath (p);

        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);

        // inner shadow from the top edge
        Path inverse;
        inverse.addRectangle (r.expanded (30.0f));
        inverse.addRoundedRectangle (r, radius);
        inverse.setUsingNonZeroWinding (false);
        DropShadow (Colours::black.withAlpha (0.95f), 10, { 0, 3 }).drawForPath (g, inverse);

        // glass reflection
        ColourGradient gloss (Colours::white.withAlpha (0.06f), r.getX(), r.getY(),
                              Colours::white.withAlpha (0.0f), r.getX() + r.getWidth() * 0.25f, r.getY() + r.getHeight() * 0.45f, false);
        g.setGradientFill (gloss);
        g.fillPath (p);

        g.setColour (Colours::black.withAlpha (0.85f));
        g.strokePath (p, PathStrokeType (1.0f));
    }

    void drawLed (Graphics& g, Rectangle<float> r, bool on, bool round)
    {
        Path p;
        if (round) p.addEllipse (r);
        else       p.addRoundedRectangle (r, r.getHeight() * 0.5f);

        if (on)
        {
            DropShadow (accent.withAlpha (0.75f), 9, {}).drawForPath (g, p);
            g.setColour (accent);
            g.fillPath (p);
            g.setColour (Colours::white.withAlpha (0.45f));
            g.fillEllipse (r.reduced (r.getWidth() * 0.3f, r.getHeight() * 0.3f).translated (0.0f, -r.getHeight() * 0.1f));
        }
        else
        {
            g.setColour (ledOff);
            g.fillPath (p);
            g.setColour (Colours::black.withAlpha (0.15f));
            g.strokePath (p, PathStrokeType (0.6f));
        }
    }

    void drawSectionLabel (Graphics& g, const String& text, Rectangle<int> r, Justification j)
    {
        g.setFont (ui (10.0f, true).withExtraKerningFactor (0.18f));
        g.setColour (Colours::white.withAlpha (0.8f));
        g.drawText (text, r.translated (0, 1), j, false);
        g.setColour (inkDim);
        g.drawText (text, r, j, false);
    }

    void drawSpaced (Graphics& g, const String& text, Rectangle<float> r, Justification j, float spacing)
    {
        g.setFont (g.getCurrentFont().withExtraKerningFactor (spacing));
        g.drawText (text, r, j, false);
    }
}

//==============================================================================
StudioKnob::StudioKnob (const String& l, Mode m, int d) : label (l), mode (m), diameter (d)
{
    setWantsKeyboardFocus (true);
    setMouseCursor (MouseCursor::UpDownResizeCursor);
    setTitle (l);
}

double StudioKnob::snapped (double v) const
{
    v = jlimit (0.0, 1.0, v);
    if (steps.size() > 1)
        v = std::round (v * (steps.size() - 1)) / (double) (steps.size() - 1);
    return v;
}

int StudioKnob::getStepIndex() const
{
    return steps.size() > 1 ? (int) std::round (value * (steps.size() - 1)) : 0;
}

void StudioKnob::setValue (double v, bool notify)
{
    v = snapped (v);
    if (std::abs (v - value) < 1.0e-6)
        return;

    value = v;
    repaint();

    if (notify)
    {
        if (attachment != nullptr && param != nullptr)
            attachment->setValueAsCompleteGesture (param->convertFrom0to1 ((float) value));
        if (onChange)
            onChange (value);
    }
}

void StudioKnob::attach (RangedAudioParameter& p)
{
    param = &p;
    attachment = std::make_unique<ParameterAttachment> (p, [this] (float x)
    {
        value = param->convertTo0to1 (x);
        repaint();
    });
    attachment->sendInitialUpdate();
}

String StudioKnob::getReadout() const
{
    if (steps.size() > 0)
        return steps[getStepIndex()];

    switch (mode)
    {
        case Mode::db:
        {
            const double db = -36.0 + value * 42.0;
            return (db > 0.05 ? "+" : "") + String (db, 1) + " dB";
        }
        case Mode::bpmMin: return value <= 0.001 ? "ANY" : String ((int) std::round (40 + value * 160));
        case Mode::bpmMax: return value >= 0.999 ? "ANY" : String ((int) std::round (40 + value * 160));
        case Mode::percent:
        case Mode::steps:
        default:           return String ((int) std::round (value * 100)) + "%";
    }
}

void StudioKnob::paint (Graphics& g)
{
    const float d = (float) diameter;
    const float S = d + 36.0f;
    const float cx = getWidth() * 0.5f, cy = S * 0.5f;
    const float startA = -MathConstants<float>::pi * 0.75f;
    const float angle = startA + (float) value * MathConstants<float>::pi * 1.5f;

    // ticks
    const int n = steps.size() > 1 ? steps.size() : 11;
    for (int i = 0; i < n; ++i)
    {
        const float a = startA + (float) i / (float) (n - 1) * MathConstants<float>::pi * 1.5f;
        const bool major = steps.size() > 1 || i % 5 == 0;
        const float r1 = d * 0.5f + 12.0f, r2 = d * 0.5f + (major ? 17.0f : 15.0f);
        g.setColour (Colour (0xff6e6a63));
        g.drawLine (cx + r1 * std::sin (a), cy - r1 * std::cos (a), cx + r2 * std::sin (a), cy - r2 * std::cos (a), major ? 1.6f : 1.0f);
    }

    // value ring
    const float R = d * 0.5f + 7.0f;
    Path track;
    track.addCentredArc (cx, cy, R, R, 0.0f, startA, -startA, true);
    g.setColour (Colour (0x24281e14));
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    if (value > 0.001)
    {
        Path arc;
        arc.addCentredArc (cx, cy, R, R, 0.0f, startA, angle, true);
        if (active)
            DropShadow (Studio::accent.withAlpha (0.6f), 6, {}).drawForPath (g, arc);
        g.setColour (Studio::accent);
        g.strokePath (arc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const auto k = Rectangle<float> (d, d).withCentre ({ cx, cy });
    Path body;
    body.addEllipse (k);

    // cast shadow onto the panel
    DropShadow (Studio::shadow.withAlpha (0.50f), (int) (d * 0.28f), { 0, (int) (d * 0.11f) }).drawForPath (g, body);
    DropShadow (Studio::shadow.withAlpha (0.35f), 5, { 0, 3 }).drawForPath (g, body);

    g.setColour (Colour (0xff151618));
    g.fillPath (body);

    // knurled grip (rotates with the knob)
    const int teeth = 120;
    const float tooth = MathConstants<float>::twoPi / teeth;
    for (int i = 0; i < teeth; ++i)
    {
        Path seg;
        seg.addPieSegment (k, angle + i * tooth, angle + (i + 1) * tooth, 0.0f);
        g.setColour (i % 2 ? Colour (0xff18191b) : Colour (0xff2e3033));
        g.fillPath (seg);
    }

    // fixed lighting on the skirt
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.22f), k.getX() + k.getWidth() * 0.30f, k.getY() + k.getHeight() * 0.20f,
                                       Colours::white.withAlpha (0.0f), k.getX() + k.getWidth() * 0.85f, k.getY() + k.getHeight() * 0.20f, true));
    g.fillEllipse (k);
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.35f), k.getX() + k.getWidth() * 0.70f, k.getY() + k.getHeight() * 0.90f,
                                       Colours::black.withAlpha (0.0f), k.getX() + k.getWidth() * 0.70f, k.getY() + k.getHeight() * 0.35f, true));
    g.fillEllipse (k);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawEllipse (k.reduced (0.5f), 1.0f);

    // satin cap: a brushed "conic" sheen that does NOT rotate
    const auto cap = k.reduced (std::round (d * 0.17f));
    Path capPath;
    capPath.addEllipse (cap);
    DropShadow (Colours::black.withAlpha (0.55f), 4, { 0, 2 }).drawForPath (g, capPath);

    struct Stop { float pos; uint32 col; };
    static const Stop stops[] = { { 0.00f, 0xff26272a }, { 0.09f, 0xff5b5d61 }, { 0.22f, 0xff2a2b2e }, { 0.36f, 0xff4a4c50 },
                                  { 0.50f, 0xff1f2023 }, { 0.62f, 0xff56585c }, { 0.76f, 0xff28292c }, { 0.88f, 0xff4b4d51 },
                                  { 1.00f, 0xff26272a } };
    auto conicAt = [] (float t)
    {
        for (int i = 0; i < 8; ++i)
            if (t <= stops[i + 1].pos)
            {
                const float f = (t - stops[i].pos) / (stops[i + 1].pos - stops[i].pos);
                return Colour (stops[i].col).interpolatedWith (Colour (stops[i + 1].col), f);
            }
        return Colour (stops[8].col);
    };
    const int wedges = 120;
    const float from = degreesToRadians (200.0f);
    for (int i = 0; i < wedges; ++i)
    {
        Path seg;
        const float a0 = from + i * MathConstants<float>::twoPi / wedges;
        seg.addPieSegment (cap, a0, a0 + MathConstants<float>::twoPi / wedges + 0.01f, 0.0f);
        g.setColour (conicAt ((i + 0.5f) / wedges));
        g.fillPath (seg);
    }
    ColourGradient rim (Colours::white.withAlpha (0.28f), 0.0f, cap.getY(), Colours::black.withAlpha (0.5f), 0.0f, cap.getBottom(), false);
    rim.addColour (0.5, Colours::transparentBlack);
    g.setGradientFill (rim);
    g.drawEllipse (cap.reduced (0.6f), 1.2f);

    // pointer (rotates)
    const float needleH = std::round (d * 0.2f);
    Path needle;
    needle.addRoundedRectangle (-1.5f, cap.getY() - cy + 4.0f, 3.0f, needleH, 1.5f);
    needle.applyTransform (AffineTransform::rotation (angle).translated (cx, cy));
    DropShadow (Colours::white.withAlpha (0.25f), 3, {}).drawForPath (g, needle);
    g.setColour (Colour (0xfff4f1ea));
    g.fillPath (needle);

    // gloss on the cap (fixed)
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.18f), cap.getX() + cap.getWidth() * 0.35f, cap.getY() + cap.getHeight() * 0.22f,
                                       Colours::white.withAlpha (0.0f), cap.getX() + cap.getWidth() * 0.83f, cap.getY() + cap.getHeight() * 0.22f, true));
    g.fillEllipse (cap);

    // label + readout
    g.setFont (Studio::ui (10.0f, true).withExtraKerningFactor (0.16f));
    g.setColour (Studio::inkDim);
    g.drawText (label, Rectangle<float> (0.0f, S - 12.0f, (float) getWidth(), 14.0f), Justification::centred, false);

    const auto txt = getReadout();
    const float w = jmax (46.0f, Studio::textWidth (Studio::mono (11.0f, true), txt) + 14.0f);
    auto ro = Rectangle<float> (w, 18.0f).withCentre ({ cx, S + 13.0f });
    g.setColour (Colours::white.withAlpha (0.7f));
    g.fillRoundedRectangle (ro.translated (0.0f, 1.0f), 4.0f);
    g.setColour (Studio::screen);
    g.fillRoundedRectangle (ro, 4.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (ro.reduced (0.5f), 4.0f, 1.0f);
    g.setFont (Studio::mono (11.0f, true));
    g.setColour (Studio::accentScr);
    g.drawText (txt, ro, Justification::centred, false);

    if (hasKeyboardFocus (false))
    {
        g.setColour (Colour (0xff3b82f6).withAlpha (0.7f));
        g.drawEllipse (k.expanded (4.0f), 1.5f);
    }
}

void StudioKnob::mouseDown (const MouseEvent& e)
{
    dragY = e.position.y;
    dragStart = value;
    active = true;
    if (attachment != nullptr) attachment->beginGesture();
    repaint();
}

void StudioKnob::mouseDrag (const MouseEvent& e)
{
    const double k = e.mods.isShiftDown() ? 900.0 : 200.0;
    setValue (dragStart + (dragY - e.position.y) / k);
}

void StudioKnob::mouseUp (const MouseEvent&)
{
    active = false;
    if (attachment != nullptr) attachment->endGesture();
    repaint();
}

void StudioKnob::mouseDoubleClick (const MouseEvent&)
{
    setValue (defaultValue);
}

void StudioKnob::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    const double step = steps.size() > 1 ? 1.0 / (steps.size() - 1) : 0.02;
    if (std::abs (w.deltaY) > 0.0001f)
        setValue (value + (w.deltaY > 0 ? step : -step));
}

bool StudioKnob::keyPressed (const KeyPress& key)
{
    const double step = steps.size() > 1 ? 1.0 / (steps.size() - 1) : (key.getModifiers().isShiftDown() ? 0.005 : 0.02);
    if (key == KeyPress::upKey || key == KeyPress::rightKey)  { setValue (value + step); return true; }
    if (key == KeyPress::downKey || key == KeyPress::leftKey) { setValue (value - step); return true; }
    return false;
}

//==============================================================================
StudioKey::StudioKey (const String& text, Style s, bool led) : Button (text), style (s), hasLed (led)
{
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void StudioKey::paintButton (Graphics& g, bool highlighted, bool down)
{
    const bool accentKey = style == Style::accent;
    const float lip = style == Style::small ? 2.0f : 4.0f;
    const float radius = style == Style::small ? 5.0f : 9.0f;
    const bool pressed = down || latched;

    auto r = getLocalBounds().toFloat().reduced (1.0f, 0.0f).withTrimmedBottom (lip + 1.0f);
    auto face = pressed ? r.translated (0.0f, lip - 1.0f) : r;

    if (! isEnabled())
        g.setOpacity (0.55f);

    Path facePath;
    facePath.addRoundedRectangle (face, radius);

    // shadow + lip (the side of the key)
    Path lipPath;
    lipPath.addRoundedRectangle (face.translated (0.0f, pressed ? 1.0f : lip), radius);
    DropShadow (Studio::shadow.withAlpha (pressed ? 0.18f : 0.28f), pressed ? 3 : 10, { 0, pressed ? 1 : 4 }).drawForPath (g, lipPath);
    g.setColour (accentKey ? Studio::accLip : Studio::keyLip);
    g.fillPath (lipPath);

    // face
    auto top = accentKey ? Studio::accTop : Studio::keyTop;
    auto bot = accentKey ? Studio::accBot : Studio::keyBot;
    if (highlighted && ! pressed) { top = top.brighter (0.04f); bot = bot.brighter (0.04f); }
    g.setGradientFill (ColourGradient (top, 0.0f, face.getY(), bot, 0.0f, face.getBottom(), false));
    g.fillPath (facePath);

    {
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (facePath);
        if (pressed && ! accentKey)
        {
            g.setGradientFill (ColourGradient (Studio::shadow.withAlpha (0.20f), 0.0f, face.getY(),
                                               Studio::shadow.withAlpha (0.0f), 0.0f, face.getY() + face.getHeight() * 0.45f, false));
            g.fillPath (facePath);
        }
        else
        {
            g.setColour (Colours::white.withAlpha (accentKey ? 0.45f : 0.95f));
            g.drawRoundedRectangle (face.translated (0.0f, 1.0f).reduced (0.5f), radius, 1.0f);
        }
    }

    auto content = face.reduced (3.0f, 4.0f);
    const auto inkCol = accentKey ? Studio::accInk : Studio::keyInk;

    if (hasLed)
    {
        auto ledArea = content.removeFromTop (content.getHeight() * 0.42f);
        Studio::drawLed (g, Rectangle<float> (16.0f, 3.0f).withCentre ({ ledArea.getCentreX(), ledArea.getBottom() - 2.0f }), latched, false);
    }

    if (! icon.isEmpty())
    {
        auto ib = content.withSizeKeepingCentre (16.0f, 16.0f);
        g.setColour (inkCol);
        g.strokePath (icon, PathStrokeType (1.7f, PathStrokeType::curved, PathStrokeType::rounded),
                      icon.getTransformToScaleToFit (ib, true));
        return;
    }

    float fs = style == Style::small ? 9.5f : (accentKey ? 12.0f : 10.0f);
    auto font = Studio::ui (fs, true).withExtraKerningFactor (0.16f);
    float kern = 0.16f;
    while (Studio::textWidth (font, getButtonText()) > content.getWidth() && fs > 8.0f)
    {
        kern = jmax (0.0f, kern - 0.04f);
        fs -= kern > 0.0f ? 0.0f : 0.5f;
        font = Studio::ui (fs, true).withExtraKerningFactor (kern);
    }
    g.setFont (font);
    g.setColour (inkCol);
    g.drawFittedText (getButtonText(), content.toNearestInt(), Justification::centred, 1, 0.7f);
}

//==============================================================================
StudioToggle::StudioToggle (const String& text) : Button (text)
{
    setClickingTogglesState (true);
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void StudioToggle::paintButton (Graphics& g, bool, bool)
{
    const bool on = getToggleState();
    auto r = getLocalBounds().toFloat();
    auto trayR = Rectangle<float> (34.0f, 18.0f).withCentre ({ 17.0f, r.getCentreY() });

    g.setColour (Studio::tray);
    g.fillRoundedRectangle (trayR, 9.0f);
    {
        Path p;
        p.addRoundedRectangle (trayR, 9.0f);
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);
        Path inv;
        inv.addRectangle (trayR.expanded (10.0f));
        inv.addRoundedRectangle (trayR, 9.0f);
        inv.setUsingNonZeroWinding (false);
        DropShadow (Studio::shadow.withAlpha (0.45f), 4, { 0, 1 }).drawForPath (g, inv);
    }

    auto knob = Rectangle<float> (14.0f, 14.0f).withCentre ({ trayR.getX() + (on ? 25.0f : 9.0f), trayR.getCentreY() });
    Path kp;
    kp.addEllipse (knob);
    DropShadow (Studio::shadow.withAlpha (0.45f), 3, { 0, 2 }).drawForPath (g, kp);
    g.setGradientFill (ColourGradient (Studio::keyTop, 0.0f, knob.getY(), Studio::keyBot, 0.0f, knob.getBottom(), false));
    g.fillPath (kp);

    Studio::drawLed (g, Rectangle<float> (6.0f, 6.0f).withCentre ({ 46.0f, r.getCentreY() }), on);

    g.setFont (Studio::ui (10.0f, true).withExtraKerningFactor (0.14f));
    g.setColour (Studio::ink);
    g.drawText (getButtonText(), r.withTrimmedLeft (56.0f), Justification::centredLeft, false);
}

//==============================================================================
StudioSelector::StudioSelector (const String& l, StringArray opts) : label (l), options (std::move (opts))
{
    prev.onClick = [this] { setIndex ((index + options.size() - 1) % options.size()); };
    next.onClick = [this] { setIndex ((index + 1) % options.size()); };
    prev.setTitle ("Previous " + l);
    next.setTitle ("Next " + l);
    addAndMakeVisible (prev);
    addAndMakeVisible (next);
}

void StudioSelector::setIndex (int i, bool notify)
{
    i = jlimit (0, options.size() - 1, i);
    if (i == index)
        return;
    index = i;
    repaint();
    if (notify && onChange)
        onChange();
}

void StudioSelector::paint (Graphics& g)
{
    Studio::drawSectionLabel (g, label, getLocalBounds().removeFromTop (14));
    auto box = getLocalBounds().withTrimmedTop (19).toFloat();
    Studio::drawScreen (g, box, 6.0f);

    g.setFont (Studio::mono (12.0f, true));
    g.setColour (Studio::accentScr);
    g.drawText (options[index], box, Justification::centred, false);
}

void StudioSelector::resized()
{
    auto box = getLocalBounds().withTrimmedTop (19).reduced (5, 9);
    prev.setBounds (box.removeFromLeft (10));
    next.setBounds (box.removeFromRight (10));
}
