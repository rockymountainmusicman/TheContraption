#include "PluginEditor.h"
#include "Fonts.h"
#include "Emblem.h"

namespace tc
{
namespace
{
    using P = juce::Point<float>; using R = juce::Rectangle<float>; using J = juce::Justification;
    const juce::Colour ink (0xff211e1a), paper (0xfff0e8d3), buff (0xffd8cba9), wine (0xff6d2b2b), wineDark (0xff4c1c1f), night (0xff24414a), nightLight (0xff315661),
                       brass (0xffd9a441), light (0xffffc65c), red (0xffb3432b), pearl (0xffe9dcc0), wood (0xff8a5a3a);
    constexpr float sweep = 2.35f;       // knobs turn about 135 degrees each way

    P turned (P c, float angle, float r) { return { c.x + std::sin (angle) * r, c.y - std::cos (angle) * r }; }

    // a hand-cut line: thick in the middle and pointed at the ends
    void cutLine (juce::Graphics& g, P a, P b, float w)
    {
        const auto d = b - a; const float len = std::max (0.01f, d.getDistanceFromOrigin());
        const P n (-d.y / len * w * 0.5f, d.x / len * w * 0.5f), mid = a + d * 0.5f;
        juce::Path p; p.startNewSubPath (a); p.quadraticTo (mid + n * 2.0f, b); p.quadraticTo (mid - n * 2.0f, a); p.closeSubPath();
        g.fillPath (p);
    }

    void words (juce::Graphics& g, const juce::String& s, R r, J where = J::centred) { g.drawText (s, r, where, true); }

    void drawKnob (juce::Graphics& g, P c, float r, float angle)
    {
        juce::Path body; const int lobes = 14;
        for (int i = 0; i <= lobes * 8; ++i)
        {
            const float t = juce::MathConstants<float>::twoPi * (float) i / (float) (lobes * 8);
            const auto pt = turned (c, t + angle, r * (0.965f + 0.035f * std::cos (t * (float) lobes)));
            if (i == 0) body.startNewSubPath (pt); else body.lineTo (pt);
        }
        body.closeSubPath();
        g.setColour (ink); g.fillPath (body, juce::AffineTransform::translation (r * 0.05f, r * 0.08f));
        g.setColour (paper); g.fillPath (body);
        {
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (body); g.setColour (ink); const float gap = std::max (1.9f, r * 0.075f);
            for (float y = -r; y < r; y += gap)      // hatching: heavier towards the lower right
            {
                const float half = std::sqrt (std::max (0.0f, r * r - y * y)), low = (y / r + 1.0f) * 0.5f;
                cutLine (g, { c.x - half * (0.15f + low * 0.85f) + (1.0f - low) * half * 0.9f, c.y + y }, { c.x + half * 1.05f, c.y + y + r * 0.05f }, gap * (0.35f + low * 0.75f));
            }
        }
        g.setColour (ink); g.strokePath (body, juce::PathStrokeType (std::max (1.3f, r * 0.055f)));
        const float cap = r * 0.62f;
        g.setColour (paper); g.fillEllipse (c.x - cap, c.y - cap, cap * 2, cap * 2);
        g.setColour (ink);   g.drawEllipse (c.x - cap, c.y - cap, cap * 2, cap * 2, 1.2f);
        juce::Path line; line.startNewSubPath (turned (c, angle, r * 0.22f)); line.lineTo (turned (c, angle, r * 0.93f));
        const float w = std::max (2.2f, r * 0.10f);
        g.setColour (ink);   g.strokePath (line, juce::PathStrokeType (w * 2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (light); g.strokePath (line, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // the shell of a drum seen from the front: hoops, lugs, and shading cut into the right side
    void drawDrum (juce::Graphics& g, R r, juce::Colour shell, float hit)
    {
        const float lip = r.getWidth() * 0.13f; r.translate (0, hit * 2.5f);
        juce::Path body; body.startNewSubPath (r.getX(), r.getY()); body.lineTo (r.getX(), r.getBottom());
        body.quadraticTo (r.getCentreX(), r.getBottom() + lip * 2, r.getRight(), r.getBottom()); body.lineTo (r.getRight(), r.getY()); body.closeSubPath();
        g.setColour (shell); g.fillPath (body);
        {
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (body); g.setColour (ink);
            for (float y = r.getY(); y < r.getBottom() + lip; y += 3.6f) cutLine (g, { r.getX() + r.getWidth() * 0.60f, y }, { r.getRight() + 6, y - 1.5f }, 2.6f);
        }
        g.setColour (ink); g.strokePath (body, juce::PathStrokeType (2.6f));
        g.setColour (brass);
        for (float f : { 0.12f, 0.5f, 0.88f }) { const R lug (r.getX() + r.getWidth() * f - 2.5f, r.getY() + 7 + lip * (f == 0.5f ? 1.0f : 0.4f), 5, r.getHeight() - 10); g.fillRect (lug); g.setColour (ink); g.drawRect (lug, 1.0f); g.setColour (brass); }
        const R head (r.getX() - 2, r.getY() - lip, r.getWidth() + 4, lip * 2);
        g.setColour (ink); g.fillEllipse (head.translated (0, 3.5f));
        g.setColour (pearl.interpolatedWith (light, hit)); g.fillEllipse (head); g.setColour (ink); g.drawEllipse (head, 2.6f); g.drawEllipse (head.reduced (4, 2), 1.0f);
    }

    void drawCymbal (juce::Graphics& g, P c, float w, float tilt, float hit)
    {
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::rotation (tilt + hit * 0.10f, c.x, c.y));
        const R r (c.x - w * 0.5f, c.y - w * 0.085f, w, w * 0.17f);
        g.setColour (ink); g.fillEllipse (r.translated (0, 2.5f));
        g.setColour (brass.interpolatedWith (paper, hit * 0.8f)); g.fillEllipse (r); g.setColour (ink); g.drawEllipse (r, 2.2f);
        g.drawEllipse (r.reduced (w * 0.13f, w * 0.022f), 0.9f); g.drawEllipse (r.reduced (w * 0.24f, w * 0.045f), 0.9f);
        g.setColour (brass.brighter (0.2f)); g.fillEllipse (c.x - w * 0.09f, c.y - w * 0.075f, w * 0.18f, w * 0.11f); g.setColour (ink); g.drawEllipse (c.x - w * 0.09f, c.y - w * 0.075f, w * 0.18f, w * 0.11f, 1.6f);
    }

    void stick (juce::Graphics& g, P a, P b, float w, juce::Colour c)
    {
        juce::Path p; p.startNewSubPath (a); p.lineTo (b); const auto cap = juce::PathStrokeType::rounded;
        g.setColour (ink); g.strokePath (p, juce::PathStrokeType (w + 3.0f, juce::PathStrokeType::curved, cap)); g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, cap));
    }

    // where the drums stand on the 380 x 236 stage
    constexpr float kickX = 193, kickY = 146, kickR = 73;
    const R snareAt (52, 128, 82, 30), highAt (214, 44, 64, 38), lowAt (276, 134, 80, 62);
    const P crashAt (112, 40), rideAt (322, 60), hatAt (38, 92), bellAt (165, 66), shakerAt (356, 214);
}

Fonts::Fonts()
{
    using namespace fontdata;
    title = juce::Typeface::createSystemTypefaceFor (abril, sizeof abril);
    caps  = juce::Typeface::createSystemTypefaceFor (spectral, sizeof spectral);
    label = juce::Typeface::createSystemTypefaceFor (barlow, sizeof barlow);
}

Look::Look (const Fonts& f) : fonts (f)
{
    setDefaultSansSerifTypeface (f.label);
    using C = juce::ComboBox; using B = juce::TextButton; using M = juce::PopupMenu; using T = juce::TooltipWindow; using A = juce::AlertWindow; using E = juce::TextEditor;
    setColour (C::backgroundColourId, paper); setColour (C::textColourId, ink); setColour (C::outlineColourId, ink); setColour (C::arrowColourId, ink);
    setColour (B::buttonColourId, paper); setColour (B::textColourOffId, ink); setColour (B::textColourOnId, ink);
    setColour (M::backgroundColourId, paper); setColour (M::textColourId, ink); setColour (M::headerTextColourId, ink.withAlpha (0.6f));
    setColour (M::highlightedBackgroundColourId, ink); setColour (M::highlightedTextColourId, paper);
    setColour (T::backgroundColourId, ink); setColour (T::textColourId, paper); setColour (T::outlineColourId, ink);
    setColour (A::backgroundColourId, paper); setColour (A::textColourId, ink); setColour (A::outlineColourId, ink);
    setColour (E::backgroundColourId, juce::Colours::white); setColour (E::textColourId, ink); setColour (E::outlineColourId, ink);
    setColour (juce::CaretComponent::caretColourId, ink);
}

// ---------------------------------------------------------------- controls
Knob::Knob (const juce::String& name, const juce::String& help, const Fonts& f) : fonts (f)
{
    setSliderStyle (RotaryHorizontalVerticalDrag); setTextBoxStyle (NoTextBox, false, 0, 0); setMouseDragSensitivity (220);
    setName (name); setTitle (name); setTooltip (help); setWantsKeyboardFocus (true);
}

void Knob::paint (juce::Graphics& g)
{
    const float r = 23.0f; const P c ((float) getWidth() * 0.5f, r + 9.0f);
    for (int i = 0; i <= 10; ++i) { const float a = ((float) i / 5.0f - 1.0f) * sweep; g.setColour (paper); g.drawLine ({ turned (c, a, r + 3.5f), turned (c, a, r + (i % 5 == 0 ? 8.0f : 6.0f)) }, i % 5 == 0 ? 1.8f : 1.0f); }
    drawKnob (g, c, r, ((float) valueToProportionOfLength (getValue()) * 2.0f - 1.0f) * sweep);
    auto w = getLocalBounds().toFloat().withTop (c.y + r + 3.0f);
    g.setColour (paper); g.setFont (Fonts::of (fonts.title, 15.0f)); words (g, getName(), w.removeFromTop (17));
    g.setColour (paper.withAlpha (over || hasKeyboardFocus (false) ? 1.0f : 0.8f)); g.setFont (Fonts::of (fonts.label, 14.0f)); words (g, getTextFromValue (getValue()), w.removeFromTop (15));
}

Push::Push (const juce::String& name, const juce::String& help, Kind k, const Fonts& f) : juce::Button (name), kind (k), fonts (f)
{
    setTooltip (help); setTitle (name); setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Push::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f); const bool lit = getToggleState();
    if (kind == lamp)
    {
        const P c (r.getX() + 9, r.getCentreY());
        g.setColour (lit ? light : ink); g.fillEllipse (c.x - 6, c.y - 6, 12, 12); g.setColour (paper); g.drawEllipse (c.x - 6, c.y - 6, 12, 12, 1.4f);
        g.setFont (Fonts::of (fonts.label, 15.0f)); words (g, getName(), r.withTrimmedLeft (21), J::centredLeft); return;
    }
    if (kind == plate)
    {
        g.setColour (ink); g.fillRoundedRectangle (r.translated (1.5f, 2), 5);
        g.setColour (over ? light : brass); g.fillRoundedRectangle (r, 5); g.setColour (ink); g.drawRoundedRectangle (r, 5, 2.4f); g.drawRoundedRectangle (r.reduced (4), 3, 0.9f);
        auto t = r.reduced (14, 5); g.setFont (Fonts::of (fonts.label, 14.5f)); words (g, getName(), t.removeFromTop (16), J::centredLeft);
        g.setFont (Fonts::of (fonts.title, 20.0f)); words (g, loaded, t.withTrimmedRight (24), J::centredLeft);
        juce::Path a; a.addTriangle (r.getRight() - 30, r.getCentreY() - 4, r.getRight() - 16, r.getCentreY() - 4, r.getRight() - 23, r.getCentreY() + 5); g.fillPath (a); return;
    }
    if (! isEnabled()) g.setOpacity (0.5f);
    g.setColour (lit ? light : over || down ? paper.brighter (0.4f) : paper); g.fillRoundedRectangle (r, 4); g.setColour (ink); g.drawRoundedRectangle (r, 4, kind == play ? 2.4f : 1.4f);
    if (kind == play)
    {
        const P c (r.getX() + 21, r.getCentreY()); juce::Path a;
        if (lit) a.addRectangle (c.x - 7, c.y - 7, 14, 14); else a.addTriangle (c.x - 7, c.y - 9, c.x - 7, c.y + 9, c.x + 9, c.y);
        g.fillPath (a); g.setFont (Fonts::of (fonts.title, 16.0f)); words (g, getName(), r.withTrimmedLeft (37), J::centredLeft); return;
    }
    g.setFont (Fonts::of (fonts.label, 15.0f)); words (g, getName(), r);
}

// ---------------------------------------------------------------- the stage
Stage::Stage (ContraptionProcessor& pr, const Fonts& f) : p (pr), fonts (f) { setTooltip (" "); }

int Stage::laneAt (P m)
{
    auto within = [m] (P c, float w, float h) { return std::pow ((m.x - c.x) / w, 2.0f) + std::pow ((m.y - c.y) / h, 2.0f) < 1.0f; };
    if (within (hatAt, 36, 14)) return closedHat;
    if (within ({ 38, 216 }, 24, 14)) return pedalHat;
    if (within (crashAt, 46, 14)) return crash;
    if (within (rideAt, 52, 14)) return ride;
    if (within (bellAt, 15, 15)) return cowbell;
    if (within (shakerAt, 20, 18)) return shaker;
    if (highAt.expanded (2, 8).contains (m)) return highTom;
    if (R (52, 108, 82, 14).contains (m)) return sideStick;
    if (snareAt.expanded (2, 8).contains (m)) return snare;
    if (lowAt.expanded (2, 9).contains (m)) return lowTom;
    if (m.getDistanceFrom ({ kickX, kickY }) < kickR) return kick;
    return -1;
}

juce::String Stage::getTooltip()
{
    const int l = laneAt (getMouseXYRelative().toFloat());
    return l < 0 ? juce::String ("Click a drum to hear it") : juce::String (lanes[l].name) + ". Drop a sound file here to use your own";
}

void Stage::mouseDown (const juce::MouseEvent& e) { if (const int l = laneAt (e.position); l >= 0) p.tap (l, 100); }

void Stage::tick()
{
    bool moved = false;
    for (int i = 0; i < numLanes; ++i)
    {
        auto& v = glow[(size_t) i]; const float before = v;
        if (const int h = p.flash[(size_t) i].exchange (0); h > 0) v = juce::jmax (0.35f, (float) h / 127.0f); else v = v < 0.02f ? 0.0f : v * 0.78f;
        moved = moved || ! juce::approximatelyEqual (v, before);
    }
    if (moved) repaint();
}

void Stage::paint (juce::Graphics& g)
{
    auto G = [this] (int l) { return glow[(size_t) l]; };
    // stands first
    for (auto& [top, foot] : { std::pair<P, P> { hatAt, { 38, 214 } }, { crashAt, { 118, 214 } }, { rideAt, { 312, 214 } } })
    {
        g.setColour (ink); g.drawLine ({ top, foot }, 5.0f); g.setColour (brass); g.drawLine ({ top, foot }, 2.0f);
        g.setColour (ink); for (float d : { -17.0f, 17.0f }) g.drawLine ({ foot.translated (0, -20), foot.translated (d, 8) }, 3.4f);
    }
    g.setColour (ink); for (float x : { 62.0f, 93.0f, 124.0f }) g.drawLine (93, 168, x, 222, 3.4f);

    // the bass drum with the band's name on it
    const float k = G (kick), kr = kickR + k * 2.0f;
    g.setColour (ink); g.fillEllipse (kickX - kr - 3, kickY - kr - 1, kr * 2 + 10, kr * 2 + 8);
    g.setColour (wood); g.fillEllipse (kickX - kr, kickY - kr, kr * 2, kr * 2); g.setColour (ink); g.drawEllipse (kickX - kr, kickY - kr, kr * 2, kr * 2, 2.6f);
    for (int i = 0; i < 8; ++i) { const auto a = turned ({ kickX, kickY }, 0.39f + 0.785f * (float) i, kr - 4.5f); g.setColour (brass); g.fillEllipse (a.x - 5, a.y - 5, 10, 10); g.setColour (ink); g.drawEllipse (a.x - 5, a.y - 5, 10, 10, 1.5f); }
    const float hr = kr - 10; const R head (kickX - hr, kickY - hr, hr * 2, hr * 2);
    g.setColour (paper.interpolatedWith (light, k * 0.7f)); g.fillEllipse (head); g.setColour (ink); g.drawEllipse (head, 2.2f);
    {
        juce::Graphics::ScopedSaveState s (g); juce::Path c; c.addEllipse (head); g.reduceClipRegion (c);
        // a painted landscape, as bandleaders had them: moon, mountains and a lake
        g.setColour (night.brighter (0.25f).interpolatedWith (light, k * 0.35f)); g.fillRect (head);
        g.setColour (light); g.fillEllipse (kickX + 17, kickY - 55, 21, 21); g.setColour (ink); g.drawEllipse (kickX + 17, kickY - 55, 21, 21, 1.2f);
        juce::Path hills; hills.startNewSubPath (kickX - 66, kickY + 30);
        for (auto q : { P (-66, -14), P (-48, -34), P (-37, -22), P (-18, -52), P (-3, -32), P (9, -40), P (32, -20), P (45, -30), P (66, -12), P (66, 30) }) hills.lineTo (kickX + q.x, kickY + q.y);
        hills.closeSubPath(); g.setColour (ink); g.fillPath (hills);
        for (auto q : { R (-48, -34, 9, 11), R (-18, -52, 17, 22), R (9, -40, 11, 13), R (45, -30, 9, 9) })      // snow on the lit side
        {
            juce::Path n; const float x = kickX + q.getX(), y = kickY + q.getY(), w = q.getWidth(), h = q.getHeight(); n.startNewSubPath (x, y + 2.5f);
            for (auto e : { P (0.30f, 0.55f), P (0.0f, 0.5f), P (-0.12f, 0.95f), P (-0.40f, 0.7f), P (-0.70f, 1.0f) }) n.lineTo (x + e.x * w, y + e.y * h);
            n.closeSubPath(); g.setColour (paper); g.fillPath (n);
        }
        g.setColour (red); g.fillRect (R (head.getX(), kickY + 22, hr * 2, hr)); g.setColour (ink); g.fillRect (R (head.getX(), kickY + 21, hr * 2, 2.4f));
        for (int i = 0; i < 9; ++i) cutLine (g, { kickX - 50 + 5.0f * (float) i, kickY + 30 + 3.4f * (float) i }, { kickX + 54 - 4.0f * (float) i, kickY + 30 + 3.4f * (float) i }, 1.6f);
    }
    g.setColour (paper.interpolatedWith (light, k * 0.7f)); g.fillRect (kickX - 58, kickY - 17, 116.0f, 34.0f); g.setColour (ink); g.drawRect (kickX - 58, kickY - 17, 116.0f, 34.0f, 1.8f);
    g.setFont (Fonts::of (fonts.label, 12.0f)); words (g, "THE", { kickX - 58, kickY - 15, 116, 11 });
    g.setFont (Fonts::of (fonts.title, 19.0f)); words (g, "Contraption", { kickX - 58, kickY - 6, 116, 22 });

    // on the rail above it
    g.setColour (ink); g.fillRect (150.0f, 78.0f, 86.0f, 4.0f);
    { const P c = bellAt.translated (0, G (cowbell) * 2); juce::Path b; b.startNewSubPath (c.x - 8, c.y - 12); b.lineTo (c.x + 8, c.y - 12); b.lineTo (c.x + 13, c.y + 12); b.lineTo (c.x - 13, c.y + 12); b.closeSubPath();
      g.setColour (brass.interpolatedWith (paper, G (cowbell))); g.fillPath (b); g.setColour (ink); g.strokePath (b, juce::PathStrokeType (2.2f)); for (int i = 0; i < 4; ++i) cutLine (g, { c.x + 2, c.y - 8 + 5.0f * (float) i }, { c.x + 11, c.y - 8 + 5.0f * (float) i }, 1.8f); }
    drawDrum (g, highAt, red, G (highTom));
    for (float x : { 288.0f, 344.0f }) { g.setColour (ink); g.fillRect (x, 190.0f, 4.0f, 32.0f); }
    drawDrum (g, lowAt, red, G (lowTom));
    drawDrum (g, snareAt, pearl, G (snare));
    { const float d = G (sideStick) * 5; stick (g, { 66, 112 - d }, { 142, 118 + d * 0.4f }, 3.6f, wood.brighter (0.5f)); }

    drawCymbal (g, crashAt, 92, -0.16f, G (crash));
    drawCymbal (g, rideAt, 104, 0.12f, G (ride));
    const float gap = 3.0f + G (openHat) * 9.0f - juce::jmin (2.0f, G (closedHat) * 3.0f);
    drawCymbal (g, hatAt.translated (0, gap), 68, 0, G (pedalHat) * 0.5f);
    drawCymbal (g, hatAt.translated (0, -gap), 68, 0, juce::jmax (G (closedHat), G (openHat)));
    { juce::Path f; const float d = G (pedalHat) * 5; f.startNewSubPath (22, 222); f.lineTo (52, 222); f.lineTo (56, 208 + d); f.lineTo (50, 206 + d); f.closeSubPath(); g.setColour (brass.interpolatedWith (paper, G (pedalHat))); g.fillPath (f); g.setColour (ink); g.strokePath (f, juce::PathStrokeType (2.0f)); }
    { const float d = G (shaker) * 4; stick (g, shakerAt.translated (-26, 10), shakerAt.translated (-4, -2 - d), 4, wood); g.setColour (red.interpolatedWith (light, G (shaker))); const R b (shakerAt.x - 9, shakerAt.y - 17 - d, 22, 24); g.fillEllipse (b); g.setColour (ink); g.drawEllipse (b, 2.2f); g.drawLine (b.getX() + 2, b.getCentreY(), b.getRight() - 2, b.getCentreY() - 3, 1.6f); }
}

// ---------------------------------------------------------------- the cards
void DragSource::send (int part)
{
    if (sent) return;
    sent = true;
    const auto f = part < 0 ? p.writeSong (outbox()) : p.writePart (part, outbox());
    if (f == juce::File()) { if (tell) tell ("That MIDI file could not be written"); return; }
    if (! juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this) && tell) tell ("Dragging didn't start. Right click a card to save its MIDI file instead");
}

R Cards::card (int i) const
{
    const int n = (int) p.getStyle().parts.size(), cols = n <= 8 ? 4 : 6; const float w = (float) (getWidth() - 4) / (float) cols, h = (float) (getHeight() - 4) / 2.0f;
    return R ((float) (i % cols) * w, (float) (i / cols) * h, w, h).reduced (4, 4);
}
int Cards::cardAt (P m) const { for (int i = 0; i < (int) p.getStyle().parts.size(); ++i) if (card (i).contains (m)) return i; return -1; }

juce::String Cards::getTooltip()
{
    const auto m = getMouseXYRelative().toFloat(); const int i = cardAt (m);
    if (i < 0) return {};
    return plus (i).expanded (3).contains (m) ? "Add this part to the end of the song" : "Click to hear it. Drag it onto a track in your DAW. Right click for more";
}

void Cards::paint (juce::Graphics& g)
{
    const auto& parts = p.getStyle().parts;
    for (int i = 0; i < (int) parts.size(); ++i)
    {
        const auto& q = parts[(size_t) i]; const bool mine = i == p.getPart(); auto r = card (i);
        g.setColour (ink); g.fillRoundedRectangle (r.translated (2, 3), 4);
        g.setColour (mine ? paper : i == over ? paper.darker (0.04f) : buff); g.fillRoundedRectangle (r, 4);
        g.setColour (mine ? red : wine.withAlpha (0.75f)); g.fillRoundedRectangle (r.withWidth (9), 3);       // the binding
        g.setColour (ink); g.drawRoundedRectangle (r, 4, mine ? 2.8f : 1.6f);
        const float x = r.getX() + 17; const bool narrow = r.getWidth() < 140;
        g.setFont (Fonts::of (fonts.title, narrow ? 15.0f : 19.0f)); words (g, q.name, { x, r.getY() + 5, r.getWidth() - 50, 24 }, J::centredLeft);
        g.setFont (Fonts::of (fonts.label, 13.5f)); words (g, juce::String (q.bars) + (q.bars == 1 ? " bar" : " bars"), { x, r.getY() + 27, 60, 15 }, J::centredLeft);
        // a glimpse of the first bar: cymbals, snare and toms, kick
        const R m (x, r.getY() + 46, r.getWidth() - 28, r.getBottom() - r.getY() - 54);
        g.setColour (ink.withAlpha (0.35f)); for (int l = 0; l < 3; ++l) g.fillRect (m.getX(), m.getY() + m.getHeight() * ((float) l + 0.5f) / 3, m.getWidth(), 0.8f);
        for (auto& h : q.hits)
        {
            if (h.step >= q.steps) continue;
            const int l = h.lane == kick ? 2 : (h.lane == snare || h.lane == sideStick || h.lane == highTom || h.lane == lowTom) ? 1 : 0; const float d = 1.4f + 1.9f * (float) h.vel / 127.0f;
            g.setColour (l == 2 ? red : ink); g.fillEllipse (m.getX() + m.getWidth() * ((float) h.step + 0.3f) / (float) q.steps - d + 2, m.getY() + m.getHeight() * ((float) l + 0.5f) / 3 - d, d * 2, d * 2);
        }
        const auto a = plus (i); g.setColour (mine || i == over ? light : paper.withAlpha (0.6f)); g.fillEllipse (a); g.setColour (ink); g.drawEllipse (a, 1.6f);
        g.fillRect (a.getCentreX() - 5, a.getCentreY() - 1, 10.0f, 2.0f); g.fillRect (a.getCentreX() - 1, a.getCentreY() - 5, 2.0f, 10.0f);
    }
}

void Cards::mouseDown (const juce::MouseEvent& e)
{
    held = cardAt (e.position); sent = false;
    if (held >= 0 && e.mods.isPopupMenu()) { const int i = held; held = -1; p.choosePart (i); menu (i); }
}
void Cards::mouseDrag (const juce::MouseEvent& e) { if (held >= 0 && e.getDistanceFromDragStart() > 6) send (held); }

void Cards::mouseUp (const juce::MouseEvent& e)
{
    const int i = held; held = -1;
    if (i < 0 || sent || cardAt (e.position) != i) return;
    if (plus (i).expanded (3).contains (e.mouseDownPosition)) { if (p.song.size() < 32) { p.song.push_back ({ i, 1 }); p.songChanged(); } return; }
    const bool stop = p.mode.load() == ContraptionProcessor::playPart && i == p.getPart();
    p.choosePart (i);
    if (stop) p.stopPlaying(); else p.startPlaying (ContraptionProcessor::playPart);
}

void Cards::menu (int i)
{
    juce::PopupMenu m; m.addSectionHeader (p.getStyle().parts[(size_t) i].name);
    m.addItem (1, "Save as a MIDI file..."); m.addItem (2, "Add to the song"); m.addItem (3, "Remove this part", p.getStyle().parts.size() > 1);
    juce::Component::SafePointer<Cards> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(), [safe, i] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& pr = safe->p;
        if (r == 2) { pr.song.push_back ({ i, 1 }); pr.songChanged(); }
        if (r == 3) pr.removePart (i);
        if (r == 1)
        {
            const auto made = pr.writePart (i, outbox());
            safe->chooser = std::make_unique<juce::FileChooser> ("Save this part as a MIDI file", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (made.getFileName()), "*.mid");
            safe->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [safe, made] (const juce::FileChooser& c)
            {
                if (safe == nullptr || c.getResult() == juce::File()) return;
                const auto to = c.getResult().withFileExtension (".mid"); const bool good = made.copyFileTo (to);
                if (safe->tell) safe->tell (good ? "Saved " + to.getFileName() : "Could not save " + to.getFileName());
            });
        }
    });
}

// ---------------------------------------------------------------- the grid
static juce::String tuneWords (float t)      // "+3", "-2.5", "0"
{
    if (std::abs (t) < 0.05f) return "0";
    const auto s = juce::String (t, 1); return (t > 0 ? "+" : "") + (s.endsWith (".0") ? s.dropLastCharacters (2) : s);
}

R Grid::cell (int step, int lane) const
{
    const auto& q = p.getStyle().parts[(size_t) p.getPart()]; const float w = ((float) getWidth() - left) / (float) q.steps;
    return { left + w * (float) step, rowH() * (float) lane, w, rowH() };
}
int Grid::stepAt (float x) const { const auto& q = p.getStyle().parts[(size_t) p.getPart()]; return x < left ? -1 : juce::jlimit (0, q.steps - 1, (int) ((x - left) / ((float) getWidth() - left) * (float) q.steps)); }

void Grid::paint (juce::Graphics& g)
{
    const auto& q = p.getStyle().parts[(size_t) p.getPart()]; bar = juce::jlimit (0, q.bars - 1, bar);
    g.setColour (paper); g.fillRect (R (left, 0, (float) getWidth() - left, (float) getHeight()));
    for (int s = 0; s < q.steps; ++s) if ((s / q.group) % 2 == 1) { g.setColour (buff); g.fillRect (cell (s, 0).withHeight ((float) getHeight())); }
    if (playStep >= 0) { g.setColour (light.withAlpha (0.65f)); g.fillRect (cell (playStep, 0).withHeight ((float) getHeight())); }
    for (int l = 0; l < numLanes; ++l)
    {
        const float y = rowH() * (float) l; const bool off = ! p.heard (l); const float gl = glow[(size_t) l];
        if (dropLane == l) { g.setColour (light.withAlpha (0.5f)); g.fillRect (0.0f, y, left - 4, rowH()); }
        const P c (11, y + rowH() * 0.5f); g.setColour (off ? ink : light.interpolatedWith (paper, gl)); g.fillEllipse (c.x - 6, c.y - 6, 12, 12); g.setColour (paper); g.drawEllipse (c.x - 6, c.y - 6, 12, 12, 1.3f);
        g.setColour (paper.withAlpha (off ? 0.5f : 1.0f)); g.setFont (Fonts::of (fonts.label, 16.0f)); words (g, lanes[l].name, { nameX, y, soloX - nameX - 2, rowH() }, J::centredLeft);
        for (const bool s : { true, false })
        {
            const R b (s ? soloX : muteX, c.y - 7.5f, 15, 15); const bool lit = p.get (id (s ? "solo" : "mute", l)) > 0.5f;
            g.setColour (lit ? (s ? light : red) : buff.darker (0.15f)); g.fillRoundedRectangle (b, 2.5f); g.setColour (ink); g.drawRoundedRectangle (b, 2.5f, 1.3f);
            g.setColour (lit && ! s ? paper : ink); g.setFont (Fonts::of (fonts.label, 13.0f)); words (g, s ? "S" : "M", b);
        }
        const float v = p.apvts.getParameter (id ("level", l))->getValue(); const R track (levelX, c.y - 2, levelW, 4);
        g.setColour (ink); g.fillRoundedRectangle (track, 2); g.setColour (off ? buff.darker (0.4f) : brass); g.fillRoundedRectangle (track.withWidth (track.getWidth() * v), 2);
        const R thumb (track.getX() + track.getWidth() * v - 4, c.y - 7, 8, 14); g.setColour (paper); g.fillRoundedRectangle (thumb, 2); g.setColour (ink); g.drawRoundedRectangle (thumb, 2, 1.3f);
        // its tuning: a small dial that points straight up when the drum is as it was recorded
        const float t = p.get (id ("tune", l)); const bool asRecorded = std::abs (t) < 0.05f; const P k (tuneX, c.y);
        g.setColour (off ? buff.darker (0.4f) : asRecorded ? paper : light); g.fillEllipse (k.x - 8, k.y - 8, 16, 16); g.setColour (ink); g.drawEllipse (k.x - 8, k.y - 8, 16, 16, 1.4f);
        g.drawLine ({ k, turned (k, t / 12.0f * sweep, 7.5f) }, 2.2f);
        g.setColour (paper.withAlpha (off ? 0.5f : asRecorded ? 0.7f : 1.0f)); g.setFont (Fonts::of (fonts.label, 14.0f)); words (g, tuneWords (t), { k.x + 11, y, left - k.x - 14, rowH() }, J::centredLeft);
        g.setColour (ink.withAlpha (0.35f)); g.fillRect (left, y, (float) getWidth() - left, 0.8f);
    }
    for (int s = 0; s <= q.steps; ++s) { g.setColour (ink.withAlpha (s % q.group == 0 ? 0.8f : 0.22f)); g.fillRect (left + ((float) getWidth() - left) * (float) s / (float) q.steps - 0.5f, 0.0f, s % q.group == 0 ? 1.4f : 0.8f, (float) getHeight()); }
    for (auto& h : q.hits)
    {
        if (h.step / q.steps != bar) continue;
        const bool off = ! p.heard (h.lane); const auto r = cell (h.step % q.steps, h.lane).reduced (3.5f, 2.5f).translated (h.late * cell (0, 0).getWidth(), 0);
        const float tall = r.getHeight() * (0.25f + 0.75f * (float) h.vel / 127.0f); const auto b = r.withTop (r.getBottom() - tall);
        g.setColour ((h.lane == kick ? red : h.lane == snare || h.lane == sideStick ? ink : h.lane <= crash ? brass.darker (0.25f) : wine).withAlpha (off ? 0.25f : 1.0f)); g.fillRoundedRectangle (b, 2);
        g.setColour (ink.withAlpha (off ? 0.4f : 1.0f)); g.drawRoundedRectangle (b, 2, 1.2f);
    }
    g.setColour (ink); g.drawRect (R (left, 0, (float) getWidth() - left, (float) getHeight()), 2.4f);
}

juce::String Grid::getTooltip()
{
    const auto m = getMouseXYRelative().toFloat(); const auto n = juce::String (lanes[laneAt (m.y)].name);
    if (buttonAt (m.x) == 1) return "Solo: hear only the " + n + ", with any others you solo. Ctrl click to solo this one alone";
    if (buttonAt (m.x) == 2) return "Mute the " + n;
    if (m.x < levelX - 4) return "Click to hear the " + n + ". Drop a sound file here to use your own";
    if (m.x < tuneFrom) return n + " level: " + p.apvts.getParameter (id ("level", laneAt (m.y)))->getCurrentValueAsText() + " dB. Double click for 0";
    if (m.x < left) return n + " tuning: " + tuneWords (p.get (id ("tune", laneAt (m.y)))) + " semitones. Drag up or down, with Shift for fine steps. Double click for 0";
    return "Click to add or remove a hit, or drag across several. Right click: louder, softer";
}

void Grid::mouseDown (const juce::MouseEvent& e)
{
    const int l = laneAt (e.position.y); const float x = e.position.x;
    if (const int b = buttonAt (x); b > 0)
    {
        const auto what = b == 1 ? "solo" : "mute";
        if (b == 1 && (e.mods.isCommandDown() || e.mods.isAltDown())) for (int i = 0; i < numLanes; ++i) if (i != l) p.set (id (what, i), 0);
        p.set (id (what, l), p.get (id (what, l)) > 0.5f ? 0.0f : 1.0f); repaint(); return;
    }
    if (x < levelX - 4) { p.tap (l, 100); return; }
    if (x < left) { sliding = l; tuning = x >= tuneFrom; heldFrom = p.get (id ("tune", l)); held()->beginChangeGesture(); if (! tuning) mouseDrag (e); return; }
    const auto& q = p.getStyle().parts[(size_t) p.getPart()]; const int s = stepAt (x) + bar * q.steps, i = q.find (s, l);
    if (e.mods.isPopupMenu()) { const int v = i < 0 ? 0 : q.hits[(size_t) i].vel, to = v == 0 ? 88 : v < 50 ? 60 : v < 75 ? 88 : v < 100 ? 112 : 34; p.cycleHit (s, l, to); p.tap (l, to); return; }
    paintVel = i >= 0 ? 0 : 100; painting = true; lastStep = s; lastLane = l; p.cycleHit (s, l, paintVel); if (paintVel > 0 && p.mode.load() == 0) p.tap (l, paintVel);
}

void Grid::mouseDrag (const juce::MouseEvent& e)
{
    if (sliding >= 0 && tuning)
    {
        const float moved = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()), grain = e.mods.isShiftDown() ? 0.1f : 0.5f;
        if (e.mouseWasDraggedSinceMouseDown()) held()->setValueNotifyingHost (held()->convertTo0to1 (juce::jlimit (-12.0f, 12.0f, std::round ((heldFrom + moved * (e.mods.isShiftDown() ? 0.02f : 0.12f)) / grain) * grain)));
        repaint(); return;
    }
    if (sliding >= 0) { held()->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - levelX) / levelW)); repaint(); return; }
    if (! painting || e.position.x < left) return;
    const auto& q = p.getStyle().parts[(size_t) p.getPart()]; const int s = stepAt (e.position.x) + bar * q.steps;
    if (s != lastStep) { lastStep = s; if ((q.find (s, lastLane) >= 0) != (paintVel > 0)) p.cycleHit (s, lastLane, paintVel); }
}

void Grid::mouseUp (const juce::MouseEvent&)
{
    if (sliding >= 0) { held()->endChangeGesture(); if (tuning && p.mode.load() == 0) p.tap (sliding, 100); }      // hear what the tuning did
    sliding = -1; painting = false;
}

void Grid::mouseDoubleClick (const juce::MouseEvent&) { if (sliding >= 0) { held()->setValueNotifyingHost (held()->convertTo0to1 (0)); repaint(); } }

void Grid::tick()
{
    int now = -1; const auto& q = p.getStyle().parts[(size_t) p.getPart()];
    if (p.mode.load() == ContraptionProcessor::playPart)
    {
        const int s = juce::jlimit (0, q.bars * q.steps - 1, (int) (juce::jmax (0.0, p.position.load()) / q.beats * q.steps));
        if (follow && ! painting && s / q.steps != bar) { bar = s / q.steps; repaint(); }
        if (s / q.steps == bar) now = s % q.steps;
    }
    float sum = 0; for (int l = 0; l < numLanes; ++l) sum += (p.get (id ("level", l)) + 53.7f * p.get (id ("tune", l))) * (1.0f + 0.013f * (float) l) + (100 * p.get (id ("mute", l)) + 37.3f * p.get (id ("solo", l))) * (float) (l + 1);
    if (now != playStep || std::abs (sum - seen) > 0.01f) { playStep = now; seen = sum; repaint(); }
}

// ---------------------------------------------------------------- the song
std::vector<R> SongStrip::tickets() const
{
    std::vector<R> out; const auto& parts = p.getStyle().parts; float total = 0; std::vector<float> w;
    for (auto& s : p.song) { const auto& q = parts[(size_t) s.part]; w.push_back (38.0f + 8.0f * (float) juce::jmin (16, q.bars * s.times)); total += w.back(); }
    const float room = handle().getX() - 14; const float k = total > room ? room / total : 1.0f; float x = 6;
    for (float v : w) { out.push_back ({ x, 7, v * k - 3, (float) getHeight() - 14 }); x += v * k; }
    return out;
}
int SongStrip::ticketAt (P m) const { const auto t = tickets(); for (int i = 0; i < (int) t.size(); ++i) if (t[(size_t) i].contains (m)) return i; return -1; }

juce::String SongStrip::getTooltip()
{
    const auto m = getMouseXYRelative().toFloat();
    if (handle().contains (m)) return "Drag this onto a track in your DAW: the whole song as one MIDI file";
    return ticketAt (m) >= 0 ? "Click for once, twice or four times. Drag to move it, right click to take it out" : "Your song, from left to right. Add parts with the + on a card";
}

void SongStrip::paint (juce::Graphics& g)
{
    auto all = getLocalBounds().toFloat(); const auto h = handle();
    g.setColour (ink); g.fillRoundedRectangle (all.withRight (h.getX() - 5), 5); g.setColour (wanted ? light : paper.withAlpha (0.6f)); g.drawRoundedRectangle (all.withRight (h.getX() - 5).reduced (2), 4, wanted ? 2.4f : 1.0f);
    const auto t = tickets(); double beatAt = p.mode.load() == ContraptionProcessor::playSong ? p.position.load() : -1;
    if (t.empty()) { g.setColour (paper.withAlpha (0.7f)); g.setFont (Fonts::of (fonts.label, 16.0f)); words (g, "Build a song: press + on the cards above", all.withRight (h.getX())); }
    double from = 0;
    for (int i = 0; i < (int) t.size(); ++i)
    {
        const auto& s = p.song[(size_t) i]; const auto& q = p.getStyle().parts[(size_t) s.part]; const auto r = t[(size_t) i];
        double len = q.length() * s.times;
        if (i + 1 < (int) t.size() && p.getStyle().parts[(size_t) p.song[(size_t) i + 1].part].isFill() && ! q.isFill() && q.bars * s.times > 1) len -= q.beats;
        const bool now = beatAt >= from && beatAt < from + len; from += len;
        g.setColour (now ? light : q.isFill() ? brass : i == held && target >= 0 ? paper.withAlpha (0.6f) : paper); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); for (float y = r.getY() + 5; y < r.getBottom() - 2; y += 6) { g.fillEllipse (r.getX() - 1.7f, y, 3.4f, 3.4f); g.fillEllipse (r.getRight() - 1.7f, y, 3.4f, 3.4f); }     // torn along the holes
        g.setFont (Fonts::of (fonts.title, r.getWidth() < 48 ? 12.0f : 14.5f));
        g.drawFittedText (q.name, r.reduced (3.5f, 2).withTrimmedBottom (s.times > 1 ? 14 : 0).toNearestInt(), J::centred, 2, 0.6f);
        if (s.times > 1) { g.setFont (Fonts::of (fonts.label, 13.0f)); words (g, juce::String::charToString (0xd7) + juce::String (s.times), r.withTop (r.getBottom() - 18)); }
    }
    if (target >= 0 && ! t.empty()) { const float x = target < (int) t.size() ? t[(size_t) target].getX() - 2 : t.back().getRight() + 1; g.setColour (light); g.fillRect (x - 1.5f, 4.0f, 3.0f, all.getHeight() - 8); }
    g.setColour (brass); g.fillRoundedRectangle (h, 5); g.setColour (ink); g.drawRoundedRectangle (h, 5, 2.4f); g.drawRoundedRectangle (h.reduced (4), 3, 0.9f);
    for (int c = 0; c < 2; ++c) for (int y = 0; y < 5; ++y) g.fillEllipse (h.getX() + 11 + 6.0f * (float) c, h.getCentreY() - 14 + 6.5f * (float) y, 3, 3);
    g.setFont (Fonts::of (fonts.title, 16.0f)); words (g, "Whole Song", h.withTrimmedLeft (24).withTrimmedBottom (18)); g.setFont (Fonts::of (fonts.label, 13.5f)); words (g, "Drag me to your DAW", h.withTrimmedLeft (24).withTrimmedTop (22));
}

void SongStrip::mouseDown (const juce::MouseEvent& e)
{
    sent = false; held = -1; target = -1;
    if (handle().contains (e.position)) { held = -2; return; }
    held = ticketAt (e.position);
    if (held >= 0 && e.mods.isPopupMenu()) { p.song.erase (p.song.begin() + held); held = -1; p.songChanged(); }
}
void SongStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 6) return;
    if (held == -2) { send (-1); return; }
    if (held < 0) return;
    const auto t = tickets(); int to = 0; while (to < (int) t.size() && e.position.x > t[(size_t) to].getCentreX()) ++to;
    if (to != target) { target = to; repaint(); }
}
void SongStrip::mouseUp (const juce::MouseEvent&)
{
    const int i = held, to = target; held = target = -1;
    if (i < 0) { repaint(); return; }
    if (to >= 0) { const auto s = p.song[(size_t) i]; p.song.erase (p.song.begin() + i); p.song.insert (p.song.begin() + (to > i ? to - 1 : to), s); }
    else { auto& s = p.song[(size_t) i]; s.times = s.times == 1 ? 2 : s.times == 2 ? 4 : 1; }
    p.songChanged();
}
void SongStrip::tick() { const float now = p.mode.load() == ContraptionProcessor::playSong ? (float) std::floor (p.position.load()) : -1.0f; if (! juce::approximatelyEqual (now, at)) { at = now; repaint(); } }
}

// ---------------------------------------------------------------- the window
using namespace tc;

ContraptionEditor::ContraptionEditor (ContraptionProcessor& p)
    : AudioProcessorEditor (&p), processor (p), stage (p, fonts), cards (p, fonts), grid (p, fonts), strip (p, fonts),
      sounds ("Load Sounds", "Choose a drum kit: one of the five built in, or a folder of your own", Push::plate, fonts),
      patterns ("Load MIDI Patterns", "Choose a style: one of the sixteen built in, or a folder of your own MIDI files", Push::plate, fonts),
      playPart ("Play Part", "Play the chosen card round and round. In a DAW it follows the DAW's play button", Push::play, fonts),
      playSong ("Play Song", "Play the song below, from the start", Push::play, fonts),
      earlier ("<", "The bar before", Push::plain, fonts), later (">", "The next bar", Push::plain, fonts),
      follow ("Follow", "Turn the page to the bar that is playing", Push::lamp, fonts), clear ("Clear", "Empty this part, to write your own", Push::plain, fonts)
{
    setLookAndFeel (&look);
    emblem = juce::Drawable::parseSVGPath (emblemPath);
    addAndMakeVisible (content);
    back.owner = this; back.setInterceptsMouseClicks (false, false); back.setBufferedToImage (true); content.addAndMakeVisible (back);
    presets = std::make_unique<ufx::PresetBar> (processor, "The Contraption"); content.addAndMakeVisible (*presets);
    for (auto* c : std::initializer_list<juce::Component*> { &stage, &cards, &grid, &strip, &sounds, &patterns, &playPart, &playSong, &earlier, &later, &follow, &clear }) content.addAndMakeVisible (c);

    struct K { const char *id, *name, *help; };
    for (auto& k : { K { "tempo", "Tempo", "Beats per minute. In a DAW, the DAW sets the tempo" },
                     K { "swing", "Swing", "Leans the notes between the beats back, up to a full shuffle. Styles written as a shuffle swing already" },
                     K { "feel", "Feel", "0 plays like a machine. Turn it up and every hit is a little early or late, louder or softer, like a person" },
                     K { "energy", "Energy", "How hard the drummer plays" },
                     K { "tune", "Tune", "Tunes the whole kit up or down, in semitones. Each drum has its own dial beside the grid" },
                     K { "damp", "Damp", "Stops the drums from ringing, like a cloth on the heads" },
                     K { "output", "Volume", "How loud The Contraption is" } })
    {
        knobs.push_back (std::make_unique<Knob> (k.name, k.help, fonts)); auto& b = *knobs.back(); const juce::String id (k.id);
        content.addAndMakeVisible (b); attachments.push_back (std::make_unique<SA> (processor.apvts, id, b));
        b.setDoubleClickReturnValue (true, processor.apvts.getParameterRange (id).convertFrom0to1 (processor.apvts.getParameter (id)->getDefaultValue()));
        b.textFromValueFunction = [this, id] (double v) -> juce::String
        {
            if (id == "tempo") return juce::String (juce::roundToInt (processor.tempo())) + (processor.hostTempo.load() > 0 ? " DAW" : " BPM");
            if (id == "tune") return (v > 0.04 ? "+" : "") + juce::String (std::abs (v) < 0.05 ? 0.0 : v, 1);
            if (id == "output") return v < -39.9 ? "Off" : (v > 0.04 ? "+" : "") + juce::String (std::abs (v) < 0.05 ? 0.0 : v, 1) + " dB";
            return juce::String (juce::roundToInt (v * 100)) + "%";
        };
        b.updateText();
    }
    sounds.onClick = [this] { soundsMenu(); }; patterns.onClick = [this] { patternsMenu(); };
    auto toggle = [this] (ContraptionProcessor::Mode m) { return [this, m] { if (processor.mode.load() == m) processor.stopPlaying(); else processor.startPlaying (m); }; };
    playPart.onClick = toggle (ContraptionProcessor::playPart); playSong.onClick = toggle (ContraptionProcessor::playSong);
    earlier.onClick = [this] { --grid.bar; grid.follow = false; refresh(); }; later.onClick = [this] { ++grid.bar; grid.follow = false; refresh(); };
    follow.onClick = [this] { grid.follow = ! grid.follow; refresh(); }; clear.onClick = [this] { processor.clearPart(); tell ("Cleared. Load the style again to get its own pattern back"); };
    cards.tell = strip.tell = [this] (juce::String s) { tell (s); };

    says.setFont (Fonts::of (fonts.title, 17.0f)); says.setJustificationType (J::centred); says.setColour (juce::Label::textColourId, paper);
    gridTitle.setFont (Fonts::of (fonts.title, 18.0f)); gridTitle.setColour (juce::Label::textColourId, paper);
    barWords.setFont (Fonts::of (fonts.label, 15.5f)); barWords.setColour (juce::Label::textColourId, paper); barWords.setJustificationType (J::centred);
    for (auto* l : { &says, &gridTitle, &barWords }) { l->setInterceptsMouseClicks (false, false); l->setMinimumHorizontalScale (0.7f); content.addAndMakeVisible (l); }

    processor.addChangeListener (this);
    processor.fillFoldersSoon();
    refresh();
    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    // a laptop with a low screen starts with a smaller window
    float s = 1.0f;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) s = juce::jlimit (0.65f, 1.0f, juce::jmin ((float) d->userArea.getHeight() * 0.88f / baseH, (float) d->userArea.getWidth() * 0.95f / baseW));
    setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s));
    startTimerHz (30);
}

ContraptionEditor::~ContraptionEditor() { stopTimer(); processor.removeChangeListener (this); setLookAndFeel (nullptr); }

void ContraptionEditor::refresh()
{
    const auto& st = processor.getStyle(); const auto& q = st.parts[(size_t) processor.getPart()];
    grid.bar = juce::jlimit (0, q.bars - 1, grid.bar);
    sounds.say (processor.kitName()); patterns.say (st.name);
    gridTitle.setText (q.name + "   " + st.words, juce::dontSendNotification);
    barWords.setText ("Bar " + juce::String (grid.bar + 1) + " of " + juce::String (q.bars), juce::dontSendNotification);
    earlier.setEnabled (grid.bar > 0); later.setEnabled (grid.bar < q.bars - 1); follow.setToggleState (grid.follow, juce::dontSendNotification);
    cards.repaint(); grid.repaint(); strip.repaint();
}

void ContraptionEditor::timerCallback()
{
    const int b = grid.bar; stage.tick(); grid.glow = stage.glow; grid.tick(); strip.tick(); if (b != grid.bar) refresh();
    const int m = processor.mode.load();
    playPart.setToggleState (m == ContraptionProcessor::playPart, juce::dontSendNotification); playSong.setToggleState (m == ContraptionProcessor::playSong, juce::dontSendNotification);
    if (std::abs (processor.tempo() - lastTempo) > 0.01) { lastTempo = processor.tempo(); knobs[0]->repaint(); processor.songChanged(); }

    juce::String s = "Click a card to hear it, then drag it onto a track in your DAW";
    if (newsLeft > 0) { --newsLeft; s = news; }
    else if (processor.fromDaw.load()) s = "Playing the notes on your DAW's track";
    else if (m == ContraptionProcessor::playPart) s = "Like it? Drag the card onto a track in your DAW";
    else if (m == ContraptionProcessor::playSong) s = "Playing the song. Drag Whole Song to take all of it";
    if (s != says.getText()) says.setText (s, juce::dontSendNotification);
}

juce::Array<juce::File> ContraptionEditor::foldersIn (const juce::File& f, const juce::StringArray& except)
{
    auto a = f.findChildFiles (juce::File::findDirectories, false);
    a.removeIf ([&] (const juce::File& d) { return except.contains (d.getFileName()) || d.getFileName() == "My Sounds"; });
    std::sort (a.begin(), a.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()) < 0; });
    return a;
}

void ContraptionEditor::soundsMenu()
{
    juce::PopupMenu m; const auto kits = ContraptionProcessor::builtInKits(); const auto mine = foldersIn (ContraptionProcessor::soundsFolder(), kits);
    const char* what[] = { "as it was played", "close, dry and tight", "big and loud", "one old microphone", "no drummer at all" };
    m.addSectionHeader ("Built in"); for (int i = 0; i < kits.size(); ++i) m.addItem (1 + i, kits[i] + ", " + what[i], true, processor.kitId() == kits[i]);
    if (! mine.isEmpty()) { m.addSectionHeader ("Your Sounds folder"); for (int i = 0; i < mine.size(); ++i) m.addItem (100 + i, mine[i].getFileName(), true, processor.kitId() == mine[i].getFullPathName()); }
    m.addSeparator(); m.addItem (9001, "Load a folder of sounds from somewhere else..."); m.addItem (9002, "Open the Sounds folder");
    juce::Component::SafePointer<ContraptionEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sounds), [safe, kits, mine] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->processor;
        if (r < 100) p.loadKit (kits[r - 1]); else if (r < 9000) p.loadKit (mine[r - 100].getFullPathName());
        if (r == 9002) { const auto f = ContraptionProcessor::soundsFolder(); f.createDirectory(); f.startAsProcess(); }
        if (r != 9001) return;
        safe->chooser = std::make_unique<juce::FileChooser> ("Choose a folder with drum sounds", ContraptionProcessor::soundsFolder());
        safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& c)
        { if (safe != nullptr && c.getResult().isDirectory()) safe->processor.loadKit (c.getResult().getFullPathName()); });
    });
}

void ContraptionEditor::patternsMenu()
{
    juce::PopupMenu m; juce::StringArray names; for (auto& d : styleData) names.add (d.name);
    const auto mine = foldersIn (ContraptionProcessor::patternsFolder(), names); const auto now = processor.getStyle().name;
    m.addSectionHeader ("Built in"); for (int i = 0; i < names.size(); ++i) m.addItem (1 + i, names[i] + ", " + juce::String (juce::roundToInt (styleData[i].bpm)) + " BPM", true, now == names[i]);
    if (! mine.isEmpty()) { m.addSectionHeader ("Your MIDI Patterns folder"); for (int i = 0; i < mine.size(); ++i) m.addItem (100 + i, mine[i].getFileName(), true, now == mine[i].getFileName()); }
    m.addSeparator(); m.addItem (9001, "Load a folder of MIDI files from somewhere else..."); m.addItem (9003, "Add one MIDI file to the cards..."); m.addItem (9002, "Open the MIDI Patterns folder");
    juce::Component::SafePointer<ContraptionEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (patterns), [safe, mine] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->processor;
        auto load = [safe] (const juce::File& f) { if (! safe->processor.loadStyle (f)) safe->tell ("No drum patterns found in " + f.getFileName()); };
        if (r < 100) p.loadStyle (r - 1); else if (r < 9000) load (mine[r - 100]);
        if (r == 9002) { const auto f = ContraptionProcessor::patternsFolder(); f.createDirectory(); f.startAsProcess(); }
        if (r != 9001 && r != 9003) return;
        safe->chooser = std::make_unique<juce::FileChooser> (r == 9001 ? "Choose a folder with MIDI files" : "Choose a MIDI file", ContraptionProcessor::patternsFolder(), "*.mid;*.midi");
        safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | (r == 9001 ? juce::FileBrowserComponent::canSelectDirectories : juce::FileBrowserComponent::canSelectFiles), [safe, load, r] (const juce::FileChooser& c)
        {
            const auto f = c.getResult(); if (safe == nullptr || f == juce::File()) return;
            if (r == 9001) load (f); else if (safe->processor.addMidiFile (f) < 0) safe->tell ("No room for more cards, or no drums in " + f.getFileName());
        });
    });
}

// ---------------------------------------------------------------- files dropped on us
bool ContraptionEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (juce::File (f).hasFileExtension ("mid;midi;wav;aif;aiff;flac;ogg;mp3") || juce::File (f).isDirectory()) return true;
    return false;
}

void ContraptionEditor::fileDragMove (const juce::StringArray& files, int x, int y)
{
    const auto at = content.getLocalPoint (this, juce::Point<int> (x, y)); const bool midi = juce::File (files[0]).hasFileExtension ("mid;midi");
    strip.wanted = midi && strip.getBounds().contains (at); strip.repaint();
    const int l = ! midi && grid.getBounds().contains (at) ? grid.laneAt ((float) (at.y - grid.getY())) : -1; if (l != grid.dropLane) { grid.dropLane = l; grid.repaint(); }
}
void ContraptionEditor::fileDragExit (const juce::StringArray&) { strip.wanted = false; grid.dropLane = -1; strip.repaint(); grid.repaint(); }

void ContraptionEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    fileDragExit (files); const auto at = content.getLocalPoint (this, juce::Point<int> (x, y));
    for (auto& path : files)
    {
        const juce::File f (path);
        if (f.isDirectory()) { if (! processor.loadStyle (f)) processor.loadKit (path); continue; }
        if (f.hasFileExtension ("mid;midi"))
        {
            if (f.isAChildOf (DragSource::outbox()))                    // one of our own cards came back
            {
                if (! strip.getBounds().contains (at) || processor.song.size() >= 32) continue;
                const auto& parts = processor.getStyle().parts;
                for (int i = 0; i < (int) parts.size(); ++i)
                    if (f.getFileName().startsWith (juce::File::createLegalFileName (processor.getStyle().name + " - " + parts[(size_t) i].name + " - "))) { processor.song.push_back ({ i, 1 }); processor.songChanged(); break; }
                continue;
            }
            tell (processor.addMidiFile (f) >= 0 ? "Added " + f.getFileNameWithoutExtension() : "No room for more cards, or no drums in " + f.getFileName()); continue;
        }
        int l = grid.getBounds().contains (at) ? grid.laneAt ((float) (at.y - grid.getY())) : stage.getBounds().contains (at) ? Stage::laneAt ((at - stage.getPosition()).toFloat()) : -1;
        if (l < 0) l = laneForName (f.getFileNameWithoutExtension());
        if (l < 0) tell ("Drop the sound on the drum it should replace");
        else tell (processor.loadSound (l, f) ? juce::String (lanes[l].name) + " is now " + f.getFileNameWithoutExtension() : "Could not read " + f.getFileName());
    }
}

// ---------------------------------------------------------------- drawing
void ContraptionEditor::paint (juce::Graphics& g) { g.fillAll (buff); }

void ContraptionEditor::paintBack (juce::Graphics& g)
{
    g.fillAll (buff); juce::Random grain (38); g.setColour (ink.withAlpha (0.05f));
    for (int i = 0; i < 300; ++i) { const float x = grain.nextFloat() * baseW, y = grain.nextFloat() * baseH; cutLine (g, { x, y }, { x + 20 + grain.nextFloat() * 90, y + grain.nextFloat() }, 1.4f); }
    g.setColour (ink); g.setFont (Fonts::of (fonts.title, 34.0f)); g.drawText ("The Contraption", 22, 8, 400, 40, J::centredLeft, false);

    const R panel (12, 54, baseW - 24, baseH - 64);
    g.setColour (ink); g.fillRoundedRectangle (panel.translated (3, 4), 9); g.setColour (wine); g.fillRoundedRectangle (panel, 9);
    g.setColour (wineDark.withAlpha (0.55f)); for (int i = 0; i < 160; ++i) { const float x = panel.getX() + 6 + grain.nextFloat() * (panel.getWidth() - 100), y = panel.getY() + 6 + grain.nextFloat() * (panel.getHeight() - 12); cutLine (g, { x, y }, { x + 20 + grain.nextFloat() * 70, y }, 1.6f); }
    g.setColour (ink); g.drawRoundedRectangle (panel, 9, 3); g.setColour (paper.withAlpha (0.55f)); g.drawRoundedRectangle (panel.reduced (5), 6, 1);
    g.setColour (paper.withAlpha (0.85f)); g.setFont (Fonts::of (fonts.label, 14.0f)); g.drawText ("Level", 141, 313, 54, 18, J::centred, false); g.drawText ("Tune", 198, 313, 40, 18, J::centredLeft, false);      // over the columns beside the grid

    // the stage: a painted backdrop, footlights and a curtain
    const auto s = stage.getBounds().toFloat(); juce::Path frame; frame.addRoundedRectangle (s, 6);
    {
        juce::Graphics::ScopedSaveState save (g); g.reduceClipRegion (frame); g.setColour (night); g.fillRect (s);
        const P o (s.getX() + 193, s.getBottom() - 30); g.setColour (nightLight);
        for (int i = -8; i <= 8; ++i) { juce::Path ray; const float a = 0.196f * (float) i; ray.addTriangle (o, turned (o, a - 0.05f, 420), turned (o, a + 0.05f, 420)); g.fillPath (ray); }
        g.setColour (wood); g.fillRect (s.withTop (s.getBottom() - 30)); g.setColour (ink); g.fillRect (s.getX(), s.getBottom() - 31, s.getWidth(), 2.4f);
        for (int i = 0; i < 26; ++i) { const float x = s.getX() + 15.0f * (float) i; cutLine (g, { x, s.getBottom() - 28 }, { x - 12, s.getBottom() }, 1.6f); }
        g.setColour (red); juce::Path swag; swag.startNewSubPath (s.getTopLeft()); swag.lineTo (s.getTopRight()); swag.lineTo (s.getRight(), s.getY() + 14);
        for (int i = 0; i < 8; ++i) { const float w = s.getWidth() / 8, x = s.getRight() - w * (float) i; swag.quadraticTo (x - w * 0.5f, s.getY() + 28, x - w, s.getY() + 12); }
        swag.closeSubPath(); g.fillPath (swag); g.setColour (ink); g.strokePath (swag, juce::PathStrokeType (2));
        for (int i = 0; i < 33; ++i) cutLine (g, { s.getX() + 12.0f * (float) i, s.getY() }, { s.getX() + 12.0f * (float) i + 3, s.getY() + 14 }, 1.8f);
    }
    g.setColour (ink); g.strokePath (frame, juce::PathStrokeType (3));

    const R sign (20, baseH - 46, baseW - 40, 28);
    g.setColour (ink); g.fillRoundedRectangle (sign, 4); g.setColour (paper.withAlpha (0.7f)); g.drawRoundedRectangle (sign.reduced (2.5f), 3, 1);

    // the maker's mark
    const P m (948, 536); const auto e = emblem.getTransformToScaleToFit (R (m.x, m.y, 40, 40), true);
    g.setColour (paper); g.fillPath (emblem, e);
    g.setFont (Fonts::of (fonts.title, 20.0f)); g.drawText ("Umberfield", juce::Rectangle<float> (m.x + 47, m.y, 110, 24), J::centredLeft, false);
    g.setFont (Fonts::of (fonts.caps, 13.0f)); g.drawText ("Audio", juce::Rectangle<float> (m.x + 48, m.y + 23, 110, 16), J::centredLeft, false);
}

void ContraptionEditor::resized()
{
    content.setBounds (0, 0, baseW, baseH); content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    back.setBounds (content.getLocalBounds());
    presets->setBounds (baseW - 500, 14, 482, 30);
    stage.setBounds (22, 64, 380, 236);
    sounds.setBounds (414, 64, 338, 48); patterns.setBounds (760, 64, 338, 48);
    cards.setBounds (410, 118, 692, 186);
    gridTitle.setBounds (22 + (int) Grid::left - 5, 308, 300, 24);
    earlier.setBounds (560, 308, 28, 23); barWords.setBounds (590, 308, 90, 23); later.setBounds (682, 308, 28, 23); follow.setBounds (716, 308, 66, 23); clear.setBounds (784, 308, 54, 23);
    grid.setBounds (22, 335, 816, 264);
    for (int i = 0; i < (int) knobs.size(); ++i) knobs[(size_t) i]->setBounds (850 + (i % 3) * 84, 316 + (i / 3) * 97, 84, 92);
    playPart.setBounds (22, 610, 122, 54); playSong.setBounds (150, 610, 128, 54);
    strip.setBounds (286, 610, 812, 54);
    says.setBounds (24, baseH - 46, baseW - 48, 28);
}
