#include "PluginEditor.h"
#include "ui/LayoutGen.h"
#include "BinaryData.h"

using namespace juce;
namespace L = pvc::layout;

namespace {
namespace col {
    // the three colour looks of the suite, the same values as the mockup's CSS (:root, data-look navy, data-look soda)
    struct Look { uint32 disp, grid, inkDim, cL, cAcc, cR, cM, panel, panel2, line; };
    const Look looks[3] = { { 0xff06080a, 0xff1b2523, 0xffa9adb8, 0xff02EBBA, 0xffFFD100, 0xffFF1383, 0xffA43DFF, 0xff15161a, 0xff1c1d22, 0xff2b2d34 },
                            { 0xff05060d, 0xff1b1f3c, 0xffb4b8e6, 0xff02EBBA, 0xffFFA600, 0xffFF1383, 0xff6CC9F5, 0xff1c1c4a, 0xff2C2C62, 0xff42428a },
                            { 0xff07031a, 0xff241356, 0xffcdbcf7, 0xff01FCDC, 0xffFEE400, 0xffFF7BB1, 0xffC0A9FE, 0xff1b0a52, 0xff2b1478, 0xff4f2fb0 } };
    const Colour ink { 0xfff4f5f7 }, track { 0xff33353d };
    Colour disp, grid, inkDim, cL, cAcc, cR, cM, panel, panel2, line;
    void use (int i)
    {
        const auto& k = looks[jlimit (0, 2, i)];
        disp = Colour (k.disp); grid = Colour (k.grid); inkDim = Colour (k.inkDim); cL = Colour (k.cL); cAcc = Colour (k.cAcc); cR = Colour (k.cR); cM = Colour (k.cM);
        panel = Colour (k.panel); panel2 = Colour (k.panel2); line = Colour (k.line);
    }
    // layout colours are stored in the default look; translate them to the current one
    Colour themed (unsigned c) { const auto& k = looks[0]; return c == k.cL ? cL : c == k.cAcc ? cAcc : c == k.cR ? cR : c == k.cM ? cM : Colour (c); }
}
Rectangle<float> rf (const L::R& r) { return { (float) r.x, (float) r.y, (float) r.w, (float) r.h }; }
Rectangle<int> ri (const L::R& r) { return { r.x, r.y, r.w, r.h }; }

struct Fonts
{
    Typeface::Ptr label, labelBold, mono;
    Fonts()
    {
        label = Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        labelBold = Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize);
        mono = Typeface::createSystemTypefaceFor (BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize);
    }
    static Fonts& get() { static Fonts f; return f; }
};
Font labelFont (float h, bool bold = false, float kern = 0.05f) { return Font (FontOptions (bold ? Fonts::get().labelBold : Fonts::get().label).withHeight (h).withKerningFactor (kern)); }
Font monoFont (float h) { return Font (FontOptions (Fonts::get().mono).withHeight (h)); }
// the same, sized like CSS: the height is the letter size, not the line height, so the text matches the mockup exactly
Font labelPx (float px, bool bold = false, float kern = 0.05f) { return Font (FontOptions (bold ? Fonts::get().labelBold : Fonts::get().label).withPointHeight (px).withKerningFactor (kern)); }
Font monoPx (float px) { return Font (FontOptions (Fonts::get().mono).withPointHeight (px)); }

// text of the displays: y is the base line and size the letter size, like the mockup's canvas text
void text (Graphics& g, const String& s, float x, float y, Colour c, Justification j, float size)
{
    const Font f = monoPx (size); g.setColour (c); g.setFont (f);
    const float w = 900.0f, h = f.getHeight();
    const float x0 = j.testFlags (Justification::horizontallyCentred) ? x - w / 2 : j.testFlags (Justification::right) ? x - w : x;
    g.drawText (s, Rectangle<float> (x0, y - f.getAscent(), w, h), j.getOnlyHorizontalFlags() | Justification::top, false);
}

struct Tube { const char* name; const char* eu; const char* rate; int lvl; };
const Tube kTubes[purrvc::kNumTubes] = {
    { "Kit Cat", "12AU7 / ECC82", "Clean", 1 }, { "Tabby Tom", "12AU7 / ECC82, aged", "Warm", 2 }, { "Tuxedo", "12AT7 / ECC81", "Warm", 2 },
    { "Old Tux", "12AT7 / ECC81, aged", "Rich", 3 }, { "Gold Cat", "12AX7 / ECC83", "Rich", 3 }, { "Meowlard", "12AX7 / ECC83", "Rich", 3 },
    { "Bengal", "12AX7 / ECC83", "Punchy", 3 }, { "Black Cat", "12AX7 / ECC83", "Dark", 3 }, { "Snowy", "12AX7 / ECC83", "Neutral", 2 },
    { "Alley Cat", "12AX7 / ECC83, aged", "Heavy", 4 } };

double magDb (const purrvc::Coef& c, double f, double sr)
{
    const double w = 2 * MathConstants<double>::pi * f / sr, cw = std::cos (w), sw = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
    const double nr = c[0] + c[1] * cw + c[2] * c2, ni = -(c[1] * sw + c[2] * s2), dr = 1 + c[3] * cw + c[4] * c2, di = -(c[3] * sw + c[4] * s2);
    return 10 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di + 1e-30));
}

String tipFor (const String& id)
{
    for (auto& k : pvc::knobDefs()) if (id == k.id) return String (k.name) + "\n" + k.tip + " Double-click resets.";
    for (auto& b : pvc::boolDefs()) if (id == b.id) return String (b.name) + "\n" + b.tip;
    return {};
}
} // namespace

//==============================================================================
struct Bubbles { bool* on; };

class KnobW : public Component, public SettableTooltipClient
{
public:
    KnobW (RangedAudioParameter& p, const L::Knob& d, bool& bub) : param (p), def (d), bubbles (bub), attach (p, [this] (float) { repaint(); })
    {
        { const auto k = ri (d.r), v = ri (d.v); setBounds (k.getUnion (v.withSizeKeepingCentre (jmax (v.getWidth(), roundToInt (d.f * 5.6f)), v.getHeight())).expanded (2)); } attach.sendInitialUpdate(); setTooltip (tipFor (d.id)); setWantsKeyboardFocus (true);
        setMouseCursor (MouseCursor::UpDownResizeCursor);
        mid = String (d.id) == "itrim" || String (d.id) == "out";
    }
    String getTooltip() override { return bubbles ? SettableTooltipClient::getTooltip() : String(); }
    void paint (Graphics& g) override
    {
        const auto kr = rf (def.r).translated ((float) -getX(), (float) -getY());
        const float s = kr.getWidth() / 54.0f, cx = kr.getCentreX(), cy = kr.getCentreY(), r = 23.0f * s, n = pos();
        const float a0 = degreesToRadians (-135.0f), a1 = degreesToRadians (135.0f), av = a0 + n * (a1 - a0);
        auto arc = [&] (float from, float to, Colour c) { Path p; p.addCentredArc (cx, cy, r, r, 0.0f, from, to, true); g.setColour (c); g.strokePath (p, PathStrokeType (3.0f * s, PathStrokeType::curved, PathStrokeType::rounded)); };
        arc (a0, a1, col::track);
        if (mid) { const float am = a0 + param.convertTo0to1 (0.0f) * (a1 - a0); if (std::abs (av - am) > 0.01f) arc (jmin (am, av), jmax (am, av), col::themed (def.col)); }
        else if (n > 0.002f) arc (a0, av, col::themed (def.col));
        const float br = 19.0f * s; const Rectangle<float> body (cx - br, cy - br, 2 * br, 2 * br);
        g.setGradientFill (ColourGradient (Colour (0xff3a3d47), cx - br * 0.3f, cy - br * 0.45f, Colour (0xff121317), cx + br, cy + br, true)); g.fillEllipse (body);
        g.setColour (Colours::black); g.drawEllipse (body, 1.0f); g.setColour (Colours::white.withAlpha (0.08f)); g.drawEllipse (body.reduced (1.5f), 1.0f);
        Path t; t.addRoundedRectangle (-1.0f * s, -19.0f * s, 2.0f * s, 15.0f * s, 1.0f * s);
        g.setColour (col::ink); g.fillPath (t, AffineTransform::rotation (av).translated (cx, cy));
        if (hasKeyboardFocus (false)) { g.setColour (col::cM.withAlpha (0.6f)); g.drawEllipse (body.expanded (3.0f), 1.5f); }
        const auto vr = rf (def.v).translated ((float) -getX(), (float) -getY());
        g.setColour (col::cL); { const Font fo = monoPx (def.f); g.setFont (fo); }
        g.drawText (pvc::formatValue (def.id, value (n)), vr.expanded (40, 0).withHeight (def.f * 1.4f), Justification::centredTop, false);
    }
    void mouseDown (const MouseEvent& e) override { grabKeyboardFocus(); start = pos(); y0 = e.position.y; attach.beginGesture(); }
    void mouseDrag (const MouseEvent& e) override
    {
        const float dy = (y0 - e.position.y) * jmax (0.3f, getParentComponent()->getTransform().getScaleFactor());   // screen pixels
        attach.setValueAsPartOfGesture (value (jlimit (0.0f, 1.0f, start + dy / (e.mods.isShiftDown() ? 700.0f : 160.0f))));
    }
    void mouseUp (const MouseEvent&) override { attach.endGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { attach.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue())); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    { if (w.deltaY != 0) attach.setValueAsCompleteGesture (value (jlimit (0.0f, 1.0f, pos() + (w.deltaY > 0 ? 0.02f : -0.02f) * (w.isReversed ? -1.0f : 1.0f)))); }
    bool keyPressed (const KeyPress& k) override
    {
        float d = 0; const int c = k.getKeyCode();
        if (c == KeyPress::upKey || c == KeyPress::rightKey) d = 0.02f; else if (c == KeyPress::downKey || c == KeyPress::leftKey) d = -0.02f;
        else if (c == KeyPress::homeKey) { attach.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue())); return true; } else return false;
        attach.setValueAsCompleteGesture (value (jlimit (0.0f, 1.0f, pos() + d * (k.getModifiers().isShiftDown() ? 0.25f : 1.0f)))); return true;
    }
    bool hitTest (int x, int y) override { return ri (def.r).expanded (6).contains (x + getX(), y + getY()) || ri (def.v).expanded (8, 0).contains (x + getX(), y + getY()); }
private:
    bool hw() const { return hwRange && hwRange->load() > 0.5f; }
    float pos() const { return hw() ? jlimit (0.0f, 1.0f, std::log (jmax (100.0f, param.convertFrom0to1 (param.getValue())) / 100.0f) / std::log (30.0f)) : param.getValue(); }
    float value (float n) const { return hw() ? 100.0f * std::pow (30.0f, n) : param.convertFrom0to1 (n); }
    RangedAudioParameter& param; const L::Knob& def; bool& bubbles; ParameterAttachment attach; float start = 0, y0 = 0; bool mid = false;
public:
    std::atomic<float>* hwRange = nullptr;   // only set on the Release knob
};

//==============================================================================
void drawLed (Graphics& g, Rectangle<float> r, bool on, bool blue = false)
{
    const auto c = r.getCentre(); const float rad = r.getHeight() * 0.5f;
    if (on)
    {
        const Colour hi = blue ? Colour (0xffbcd8ff) : Colour (0xffffb09a), mid = blue ? Colour (0xff3b86ff) : Colour (0xffe8402a), lo = blue ? Colour (0xff1240a0) : Colour (0xff8a1208);
        g.setColour (mid.withAlpha (0.35f)); g.fillRoundedRectangle (r.expanded (4), rad + 4);
        ColourGradient cg (hi, c.x, c.y, lo, c.x + r.getWidth() * 0.55f, c.y, true); cg.addColour (0.55, mid); g.setGradientFill (cg);
    }
    else g.setGradientFill (ColourGradient (Colour (0xff6a2620), c.x, c.y, Colour (0xff2e0c0c), c.x + r.getWidth() * 0.55f, c.y, true));
    g.fillRoundedRectangle (r, rad); g.setColour (Colour (0xff140606)); g.drawRoundedRectangle (r, rad, 1.0f);
}

class LedW : public Component, public SettableTooltipClient
{
public:
    LedW (RangedAudioParameter& p, const L::Led& d, bool& bub, bool big) : param (p), def (d), bubbles (bub), attach (p, [this] (float) { repaint(); }), large (big)
    {
        setBounds (ri (d.r)); attach.sendInitialUpdate(); setTooltip (tipFor (id())); setMouseCursor (MouseCursor::PointingHandCursor);
        const String i (d.id);
        label = i == "hpon" ? (d.f > 16 && d.r.h > 50 ? "HIGH\nPASS" : "HIGH PASS") : i == "lpon" ? (d.f > 16 && d.r.h > 50 ? "LOW\nPASS" : "LOW PASS") : i == "tnoise" ? "VINTAGE\nNOISE" : i == "amk" ? "AUTO\nMAKEUP" : i == "lim" ? "TP\nLIMITER" : i == "lmt" ? "LEVEL\nMATCH" : String (d.txt).toUpperCase();
    }
    String id() const { return String (def.id) == "byp" ? "power" : String (def.id); }
    String getTooltip() override { return bubbles ? SettableTooltipClient::getTooltip() : String(); }
    void paint (Graphics& g) override
    {
        const bool on = param.getValue() > 0.5f; const auto b = getLocalBounds().toFloat();
        if (String (def.id) == "byp")
        {
            const float w = large ? 40.0f : 34.0f, h = large ? 21.0f : 18.0f; drawLed (g, Rectangle<float> (b.getX() + 4, b.getCentreY() - h / 2, w, h), on);
            g.setColour (col::cL); g.setFont (labelPx (def.f, true, 0.02f)); g.drawText ("POWER", b.withTrimmedLeft (w + 12), Justification::centredLeft, false); return;
        }
        const float lw = large ? (def.mini ? 30.0f : 40.0f) : def.mini ? 22.0f : 34.0f, lh = large ? (def.mini ? 16.0f : 21.0f) : def.mini ? 12.0f : 18.0f;
        g.setColour (def.mini ? col::cAcc : col::ink); const Font fo = labelPx (def.f, true, large ? 0.02f : 0.04f); g.setFont (fo);
        { const auto lines = StringArray::fromLines (label); float y = b.getBottom() - lh - 3 - def.f * 1.12f * (float) lines.size(); for (auto& l : lines) { g.drawText (l, Rectangle<float> (-20, y, b.getWidth() + 40, def.f * 1.12f), Justification::centred, false); y += def.f * 1.12f; } }
        drawLed (g, Rectangle<float> (b.getCentreX() - lw / 2, b.getBottom() - lh - 1, lw, lh), on);
    }
    void mouseUp (const MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) attach.setValueAsCompleteGesture (param.getValue() > 0.5f ? 0.0f : 1.0f); }
private:
    RangedAudioParameter& param; const L::Led& def; bool& bubbles; ParameterAttachment attach; String label; bool large;
};

class SwitchW : public Component, public SettableTooltipClient
{
public:
    SwitchW (RangedAudioParameter& p, const L::Sw& sw, bool& bub, bool big) : param (p), s (sw), large (big), bubbles (bub), attach (p, [this] (float) { repaint(); })
    {
        const auto all = ri (s.r).getUnion (ri (s.lu)).getUnion (ri (s.ru)).getUnion (ri (s.lt)).getUnion (ri (s.rt));
        setBounds (all.expanded (2)); attach.sendInitialUpdate(); setMouseCursor (MouseCursor::PointingHandCursor);
        setTooltip (tipFor (p.paramID));
    }
    String getTooltip() override { return bubbles ? SettableTooltipClient::getTooltip() : String(); }
    void paint (Graphics& g) override
    {
        const auto o = Point<float> ((float) -getX(), (float) -getY()); const bool right = param.getValue() > 0.5f;
        const bool blue = String (s.id) == "tvolt";
        drawLed (g, rf (s.r).translated (o.x, o.y).withSizeKeepingCentre (large ? 40.0f : 34.0f, large ? 21.0f : 18.0f), true, blue);
        const Colour ledc = blue ? Colour (0xff3b86ff) : Colour (0xffff4a36);
        for (int k = 0; k < 2; ++k)
        {
            const bool act = (k == 1) == right; const auto u = rf (k ? s.ru : s.lu).translated (o.x, o.y);
            g.setColour (act ? ledc : Colour (0xff2a2c34)); g.fillRect (u);
            const auto tr = rf (k ? s.rt : s.lt).translated (o.x, o.y); g.setColour (act ? col::ink : col::inkDim); g.setFont (large ? labelPx (s.f, true, 0.02f) : monoPx (s.f)); g.drawText (k ? s.rs : s.ls, tr.expanded (8, 2), Justification::centred, false);
        }
    }
    void mouseUp (const MouseEvent& e) override
    {
        if (! getLocalBounds().contains (e.getPosition())) return;
        const float x = (float) e.x + (float) getX();
        bool right = param.getValue() > 0.5f;
        if (x < (float) s.r.x) right = false; else if (x > (float) (s.r.x + s.r.w)) right = true; else right = ! right;   // click a label to pick it, the LED to flip
        attach.setValueAsCompleteGesture (right ? 1.0f : 0.0f);
    }
private:
    RangedAudioParameter& param; const L::Sw& s; bool large; bool& bubbles; ParameterAttachment attach;
};

//==============================================================================
// The big display: EQ, Dynamics, Tube, GR history, Signal flow, Recall notes (same drawings as the mockup's canvases)
class Display : public Component, public SettableTooltipClient
{
public:
    Display (PurrVoiceProcessor& p, const L::Lay& l) : ck (l.ck), proc (p), fft (13), win ((size_t) PurrVoiceProcessor::specN, dsp::WindowingFunction<float>::hann, false)
    {
        setBounds (ri (l.disp)); spec.assign (PurrVoiceProcessor::specN / 2, -140.0f);
        notes.setMultiLine (true); notes.setReturnKeyStartsNewLine (true); notes.setFont (monoPx (l.ts >= 2 ? 20.0f : l.ts == 1 ? 17.0f : 14.0f));
        lookChanged();
        notes.setTextToShowWhenEmpty ("Recall notes: mic, distance, singer, song, anything you want to find again. Saved with the project.", col::inkDim);
        notes.setText (proc.notes, false); notes.onTextChange = [this] { proc.notes = notes.getText(); };
        addChildComponent (notes); notes.setBounds (getLocalBounds().reduced (14));
        for (auto* a : { &gh, &eh, &dh }) a->assign (240, 0.0f);
    }
    // larger text sizes draw the whole display ck times larger: vw and vh are its size in drawing units
    float vw() const { return (float) getWidth() / ck; }
    float vh() const { return (float) getHeight() / ck; }
    Point<float> pt (const MouseEvent& e) const { return e.position / ck; }
    void lookChanged() { notes.setColour (TextEditor::backgroundColourId, col::disp); notes.setColour (TextEditor::textColourId, col::ink); notes.setColour (TextEditor::outlineColourId, col::line); repaint(); }
    int view = 0;   // 0 eq, 1 dyn, 2 tube, 3 gr, 4 flow, 5 notes
    void setView (int v) { view = v; notes.setVisible (v == 5); repaint(); }

    float f (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    bool b (const char* id) const { return f (id) > 0.5f; }
    void set (const char* id, float v) { if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    double sr() const { return proc.sampleRateNow() > 0 ? proc.sampleRateNow() : 48000.0; }
    float totalGain() const { return 0.6f * f ("gpos") - (b ("pad") ? 20.0f : 0.0f) + 1.5f * proc.live.tubeK.load(); }
    bool playing() const { return proc.live.lvIn.load() > -100.0f; }

    void tick()
    {
        // spectrum (EQ view) and gain reduction history
        if (view == 0)
        {
            const int w = proc.specW.load (std::memory_order_acquire), N = PurrVoiceProcessor::specN;
            for (int i = 0; i < N; ++i) buf[(size_t) i] = proc.specBuf[(size_t) ((w + i) & (N - 1))];
            win.multiplyWithWindowingTable (buf.data(), (size_t) N); fft.performFrequencyOnlyForwardTransform (buf.data());
            for (int i = 1; i < N / 2; ++i) { const float db = 20.0f * std::log10 (buf[(size_t) i] * 4.0f / (float) N + 1e-9f); spec[(size_t) i] = 0.8f * spec[(size_t) i] + 0.2f * db; }
        }
        auto push = [] (std::vector<float>& a, float v) { a.erase (a.begin()); a.push_back (v); };
        push (gh, proc.live.gr.load()); push (eh, proc.live.eg.load()); push (dh, proc.live.dgr.load());
        if (view != 5) repaint();
    }

    // ---- EQ ----
    static constexpr float pad = 36.0f;
    float fx (double fr) const { return pad + (float) (std::log (fr / 20.0) / std::log (1000.0)) * (vw() - 2 * pad); }
    double xf (float x) const { return 20.0 * std::pow (1000.0, (x - pad) / (vw() - 2 * pad)); }
    float dy (double d) const { return 14.0f + (float) (18.0 - d) / 36.0f * (vh() - 34.0f); }
    double yd (float y) const { return 18.0 - (y - 14.0) / (vh() - 34.0) * 36.0; }
    struct Node { float x, y; const char* g; const char* fr; const char* q; Colour c; };
    std::array<Node, 4> nodes() const
    {
        return { Node { fx (b ("lf") ? 150 : 50), dy (f ("lg")), "lg", "lf", "lq", col::cL }, Node { fx (f ("m1f")), dy (f ("m1g")), "m1g", "m1f", "m1q", col::cAcc },
                 Node { fx (f ("m2f")), dy (f ("m2g")), "m2g", "m2f", "m2q", col::cR }, Node { fx (b ("hf") ? 15000 : 5000), dy (f ("hg")), "hg", "hf", "hq", col::cM } };
    }
    void paintEQ (Graphics& g)
    {
        const float w = vw(), h = vh(); const double s = sr();
        g.setColour (col::grid);
        for (double fr : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 }) { g.drawVerticalLine ((int) fx (fr), 14.0f, h - 20); text (g, fr >= 1000 ? String (fr / 1000) + "k" : String ((int) fr), fx (fr), h - 6, col::inkDim, Justification::horizontallyCentred, 10.0f); g.setColour (col::grid); }
        for (int d = -18; d <= 18; d += 6) { g.setColour (col::grid); g.drawHorizontalLine ((int) dy (d), pad, w - pad); text (g, (d > 0 ? "+" : "") + String (d), pad - 6, dy (d) + 3, col::inkDim, Justification::right, 10.0f); }
        g.setColour (col::inkDim.withAlpha (0.5f)); g.drawHorizontalLine ((int) dy (0), pad, w - pad);
        if (playing())
        {   // output spectrum
            Path p; p.startNewSubPath (pad, h - 20); const double bw = s / PurrVoiceProcessor::specN;
            for (int i = 1; i < PurrVoiceProcessor::specN / 2; ++i) { const double fr = i * bw; if (fr < 20) continue; if (fr > 20000) break;
                const float db = jlimit (-100.0f, 0.0f, spec[(size_t) i]); p.lineTo (fx (fr), h - 20 - (db + 100) / 100 * (h - 40) * 0.8f); }
            p.lineTo (w - pad, h - 20); p.closeSubPath(); g.setColour (col::cL.withAlpha (0.22f)); g.fillPath (p);
        }
        const bool off = b ("eqbyp");
        purrvc::Coef cs[4] = { purrvc::VoiceDsp::design (1, b ("lf") ? 150 : 50, f ("lg"), f ("lq"), s), purrvc::VoiceDsp::design (0, f ("m1f"), f ("m1g"), f ("m1q"), s),
                               purrvc::VoiceDsp::design (0, f ("m2f"), f ("m2g"), f ("m2q"), s), purrvc::VoiceDsp::design (2, b ("hf") ? 15000 : 5000, f ("hg"), f ("hq"), s) };
        Path c; for (int i = 0; i <= 300; ++i) { const double fr = 20 * std::pow (1000.0, i / 300.0); double d = 0; if (! off) for (auto& k : cs) d += magDb (k, fr, s);
            { static const int od[5] = { 1, 2, 4, 8, 16 }; if (b ("hpon")) { const double r = std::pow (fr / f ("hpf"), 2.0 * od[jlimit (0, 4, (int) f ("hps"))]); d += 10 * std::log10 (r / (1 + r) + 1e-12); }
              if (b ("lpon")) { const double r = std::pow (fr / f ("lpf"), 2.0 * od[jlimit (0, 4, (int) f ("lps"))]); d += 10 * std::log10 (1 / (1 + r) + 1e-12); } }
            const float px = fx (fr), py = dy (jlimit (-18.0, 18.0, d)); if (i) c.lineTo (px, py); else c.startNewSubPath (px, py); }
        g.setColour (off ? col::inkDim.withAlpha (0.5f) : col::ink); g.strokePath (c, PathStrokeType (2.4f));
        const double z = purrvc::VoiceDsp::toneZ (f ("imp")); const purrvc::Coef t0 = purrvc::VoiceDsp::design (2, 3500, 3 * z, 0.6, s), t1 = purrvc::VoiceDsp::design (0, 220, -1.5 * z, 0.5, s);
        Path tp; for (int i = 0; i <= 120; ++i) { const double fr = 20 * std::pow (1000.0, i / 120.0), d = magDb (t0, fr, s) + magDb (t1, fr, s); const float px = fx (fr), py = dy (jlimit (-18.0, 18.0, d)); if (i) tp.lineTo (px, py); else tp.startNewSubPath (px, py); }
        Path dashed; const float dl[] = { 2.0f, 4.0f }; PathStrokeType (1.6f).createDashedStroke (dashed, tp, dl, 2); g.setColour (col::cAcc); g.fillPath (dashed);
        text (g, "dotted: impedance tone " + String (z >= 0 ? "+" : "") + String (3 * z, 1) + " dB top (our modelling)", pad + 6, 12, col::cAcc, Justification::left, 11.0f);
        if (b ("lc"))
        {
            Path lp; for (int i = 0; i <= 120; ++i) { const double fr = 20 * std::pow (1000.0, i / 120.0), m = fr / std::sqrt (fr * fr + 1e4); const float py = dy (jlimit (-18.0, 18.0, 20 * std::log10 (m))); if (i) lp.lineTo (fx (fr), py); else lp.startNewSubPath (fx (fr), py); }
            Path d2; const float dl2[] = { 4.0f, 4.0f }; PathStrokeType (1.4f).createDashedStroke (d2, lp, dl2, 2); g.setColour (col::cR); g.fillPath (d2);
            text (g, "low cut 100 Hz", fx (30), dy (-12), col::cR, Justification::left, 10.0f);
        }
        int k = 0; for (auto& n : nodes()) { const float r = k == drag ? 9.0f : 7.0f; g.setColour (n.c.withAlpha (off ? 0.4f : 1.0f)); g.fillEllipse (n.x - r, n.y - r, 2 * r, 2 * r); g.setColour (Colours::black); g.drawEllipse (n.x - r, n.y - r, 2 * r, 2 * r, 2.0f); ++k; }
        text (g, off ? String ("EQ bypassed") : String ("EQ ") + (b ("eqpre") ? "before" : "after") + " dynamics", w - pad, 12, col::inkDim, Justification::right, 11.0f);
    }

    // ---- Dynamics ----
    // The gate threshold is a level at the plugin input; the axis of the Dynamics view is the level after Gain and input trim.
    float gateX (float v) const { return v + totalGain() + f ("itrim"); }
    float gateDot() const { return jlimit (-70.0f, 0.0f, gateX (f ("ethr"))); }
    // Lift for a steady tone of this peak level in the middle band, the same curve as the engine
    float liftAt (float p) const { const float L = p - 3, o = (playing() ? proc.live.liftP.load() : -18.0f) - L, v = o > 4 ? o : o > -4 ? (o + 4) * (o + 4) / 16 : 0; return f ("lift") / 100 * jmin (18.0f, 0.75f * v) * jlimit (0.0f, 1.0f, (L + 74) / 16); }
    float transfer (float inp) const
    {
        float out = inp; const float ratio = f ("ratio"), thr = f ("thr"), ethr = f ("ethr");
        if (ratio > 1.05f) { const float o = inp - thr, W = 6, half = W / 2, sl = 1 - 1 / ratio; if (o > half) out = inp - o * sl; else if (o > -half) out = inp - sl * (o + half) * (o + half) / (2 * W); out += b ("amk") ? proc.live.mk.load() : f ("makeup"); }
        const float gx = gateX (ethr), cut = ethr > -79.5f && inp < gx ? (b ("emode") ? f ("erange") : jmin (f ("erange"), (gx - inp) * 0.5f)) : 0.0f, amt = f ("lift") / 100;
        out -= cut; if (amt > 0) out += jmax (0.0f, liftAt (out) - amt * cut) - 3 * amt;
        return out;
    }
    bool narrow() const { return vw() < 1000; }   // the Huge text size: a narrow window gets a wide graph on the left
    float dyW (float s) const { return narrow() ? vw() * 0.52f : s; }
    Point<float> dyxy (float in, float out, float& s, float& ox) const
    {
        const float m = 34, w = vw(), h = vh(); s = jmin (w, h) - (narrow() ? 58.0f : 2 * m); ox = narrow() ? 62.0f : (w - s) / 2;
        return { ox + (in + 70) / 70 * dyW (s), h - m - (out + 70) / 70 * s };
    }
    void paintDyn (Graphics& g)
    {
        float s, ox; const float h = vh(); dyxy (-70, -70, s, ox); const float sx = dyW (s); const bool nw = narrow();
        for (int v = -70; v <= 0; v += 10)
        { const auto a = dyxy ((float) v, -70, s, ox), bb = dyxy (-70, (float) v, s, ox); g.setColour (col::grid); g.drawLine (a.x, a.y, a.x, a.y - s); g.drawLine (bb.x, bb.y, bb.x + sx, bb.y);
          text (g, String (v), a.x, a.y + 14, col::inkDim, Justification::horizontallyCentred, 10.0f); if (! nw || v % 20 == 0) text (g, String (v), bb.x - 6, bb.y + 3, col::inkDim, Justification::right, 10.0f); }
        text (g, "input dB", ox + sx / 2, h - 6, col::inkDim, Justification::horizontallyCentred, 11.0f);
        { Graphics::ScopedSaveState ss (g); g.addTransform (AffineTransform::rotation (-MathConstants<float>::halfPi, ox - (nw ? 38.0f : 26.0f), h / 2)); text (g, "output dB", ox - (nw ? 38.0f : 26.0f), h / 2, col::inkDim, Justification::horizontallyCentred, 11.0f); }
        { const auto u0 = dyxy (-70, -70, s, ox), u1 = dyxy (0, 0, s, ox); Path p; p.startNewSubPath (u0); p.lineTo (u1); Path d; const float dl[] = { 4.0f, 4.0f }; PathStrokeType (1.0f).createDashedStroke (d, p, dl, 2); g.setColour (col::inkDim); g.fillPath (d); }
        Path c; for (int i = 0; i <= 240; ++i) { const float iv = -70 + i / 240.0f * 70; const auto pp = dyxy (iv, jlimit (-70.0f, 0.0f, transfer (iv)), s, ox); if (i) c.lineTo (pp); else c.startNewSubPath (pp); }
        g.setColour (col::cAcc); g.strokePath (c, PathStrokeType (2.6f));
        const auto th = dyxy (f ("thr"), f ("thr"), s, ox), re = dyxy (0, transfer (0), s, ox), ex = dyxy (gateDot(), gateDot(), s, ox);
        auto dot = [&] (Point<float> p, float r, Colour c2, float a = 1.0f) { g.setColour (c2.withAlpha (a)); g.fillEllipse (p.x - r, p.y - r, 2 * r, 2 * r); if (a >= 1) { g.setColour (Colours::black); g.drawEllipse (p.x - r, p.y - r, 2 * r, 2 * r, 2.0f); } };
        if (f ("ratio") > 1.05f) { dot (th, 8, col::cAcc); dot (re, 7, col::cR); text (g, "thr " + String (f ("thr"), 1), th.x + 12, th.y + (ck > 1 ? 20.0f : -8.0f), col::cAcc, Justification::left, 11.0f);
            text (g, f ("ratio") >= 19.9f ? String ("20:1") : String (f ("ratio"), 1) + ":1", re.x - 10, re.y - 10, col::cR, Justification::right, 11.0f); }
        else { dot (th, 8, col::inkDim, 0.55f); text (g, nw ? "compressor off" : "compressor off (ratio fully left)", th.x + 12, th.y - 8, col::inkDim, Justification::left, 11.0f); }
        if (f ("ethr") > -79.5f) { dot (ex, 8, col::cM); text (g, String (b ("emode") ? "gate " : "expander ") + String (f ("ethr"), 1), ex.x + 12, ex.y - 8, col::cM, Justification::left, 11.0f); }
        else { dot (ex, 8, col::inkDim, 0.55f); text (g, "expander / gate off", ex.x + 12, ex.y - 8, col::inkDim, Justification::left, 11.0f); }
        if (playing()) { const float li = jlimit (-70.0f, 0.0f, proc.live.lvIn.load() + totalGain() + f ("itrim")), lo = jlimit (-70.0f, 0.0f, li - proc.live.gr.load() - proc.live.eg.load() + proc.live.lift[1].load() - 0.03f * f ("lift"));
            const auto lp = dyxy (li, lo, s, ox); g.setColour (col::ink); g.fillEllipse (lp.x - 5, lp.y - 5, 10, 10); }
        // Lift meters: how much each band is turned up now
        const float lx = nw ? vw() - 160 : ox + s + 240, lt = h - 34 - s + 16, lb = h - 34; const bool on = f ("lift") > 0.5f;
        if (lx + 150 < vw())
        {
            text (g, on ? "LIFT " + String (roundToInt (f ("lift"))) + (nw ? " %, dB up" : " %, dB up per band") : String ("lift off"), lx, h - 34 - s + 2, on ? col::cL : col::inkDim, Justification::left, 11.0f);
            for (int i = 0; i <= 18; i += 6) { const float y = lb - (float) i / 18 * (lb - lt); g.setColour (col::grid); g.drawLine (lx, y, lx + 132, y); text (g, i ? "+" + String (i) : String ("0"), lx - 6, y + 3, col::inkDim, Justification::right, 10.0f); }
            const char* nm[3] = { "low", "mid", "high" };
            for (int k = 0; k < 3; ++k)
            {
                const float v = on && playing() ? proc.live.lift[k].load() : 0.0f, bx = lx + 6 + (float) k * 44, bh = jlimit (0.0f, 1.0f, v / 18) * (lb - lt);
                g.setColour (col::panel2); g.fillRect (bx, lt, 30.0f, lb - lt); g.setColour (col::cL); g.fillRect (bx, lb - bh, 30.0f, bh);
                text (g, nm[k], bx + 15, h - 20, on ? col::cL : col::inkDim, Justification::horizontallyCentred, 11.0f); if (on) text (g, "+" + String (v, 1), bx + 15, h - 6, col::cAcc, Justification::horizontallyCentred, 10.0f);
            }
        }
        if (f ("ds") > 1) text (g, "de-esser " + String (roundToInt (f ("ds"))) + " % at " + pvc::fmtHz (f ("dsf")), ox + 6, nw ? 13.0f : 16.0f, col::cR, Justification::left, 11.0f);
    }

    // ---- Tube ----
    struct TubeCfg { int id; double k, col, fc, ap; };
    TubeCfg tubeCfg() const
    {
        const int id = jlimit (0, purrvc::kNumTubes - 1, (int) f ("tube")); const auto sp = purrvc::VoiceDsp::spec (id); const double k = proc.live.tubeK.load(), tv = f ("tvar");
        const double ex = tv <= 0 ? 0.2 : 0.2 + 4.8 * std::pow (tv / 100, 1.2), vm = jlimit (0.0, 3.0, (double) f ("tvoice") / 100);
        return { id, k, f ("tcol") / 100.0, 24000 + jmax (-20500.0, (sp.fc * (1 + 0.3 * k) - 24000) * ex * (vm <= 1 ? vm : 1 + 0.2 * (vm - 1))), 0.1 };
    }
    static double tubeOut (double x, const TubeCfg& T)
    {
        double y = purrvc::VoiceDsp::xfer (T.id, T.k, x); const double cc = 0.7 * T.col * T.col + 0.1 * T.col, g2 = jlimit (0.0, 1.0, (T.col - 0.4) / 0.6), ce = jmax (T.ap, 1e-6);
        y += cc * y * y / (std::abs (y) + 0.02); if (g2 > 0.001) y += g2 * (ce * std::tanh (y / (0.35 * ce)) - y); return y;
    }
    void paintTube (Graphics& g)
    {
        const float w = vw(), h = vh(); auto T = tubeCfg(); const auto& tb = kTubes[T.id];
        const float cw = jmin (h - 44, w * 0.3f), cx = 44, cy = 22;
        const double amp = jmin (1.5, std::pow (10.0, (playing() ? jmax (-60.0f, proc.live.lvIn.load()) + totalGain() : -12 + totalGain()) / 20.0)); T.ap = amp;
        g.setColour (col::grid); g.drawRect (cx, cy, cw, cw); g.drawVerticalLine ((int) (cx + cw / 2), cy, cy + cw); g.drawHorizontalLine ((int) (cy + cw / 2), cx, cx + cw);
        text (g, "Transfer curve", cx, 14, col::inkDim, Justification::left, 11.0f);
        const double R = 1.5; auto mx = [&] (double v) { return cx + (float) ((v + R) / (2 * R)) * cw; }; auto my = [&] (double v) { return cy + cw - (float) ((v + R) / (2 * R)) * cw; };
        { Path p; p.startNewSubPath (mx (-R), my (-R)); p.lineTo (mx (R), my (R)); Path d; const float dl[] = { 4.0f, 4.0f }; PathStrokeType (1.0f).createDashedStroke (d, p, dl, 2); g.setColour (col::inkDim); g.fillPath (d); }
        Path c; for (int i = 0; i <= 200; ++i) { const double xv = -R + i / 200.0 * 2 * R, yv = jlimit (-R, R, tubeOut (xv, T)); if (i) c.lineTo (mx (xv), my (yv)); else c.startNewSubPath (mx (xv), my (yv)); }
        g.setColour (col::cAcc); g.strokePath (c, PathStrokeType (2.6f));
        g.setColour (col::cR); for (double a : { amp, -amp }) g.fillEllipse (mx (a) - 5, my (jlimit (-R, R, tubeOut (a, T))) - 5, 10, 10);
        text (g, "drive now: " + String (20 * std::log10 (amp), 1) + " dBFS peak", cx, cy + cw + 16, col::cR, Justification::left, 11.0f);
        const float hx = cx + cw + 50, hw = w - hx - 20, base = cy + cw * 0.58f; text (g, "Harmonics added at this level (dB below the fundamental)", hx, 14, col::inkDim, Justification::left, 11.0f);
        double hm[8] {}; const int N = 512;
        for (int m = 1; m <= 8; ++m) { double a = 0, bb = 0; for (int i = 0; i < N; ++i) { const double ph = 2 * MathConstants<double>::pi * i / N, y = tubeOut (amp * std::sin (ph), T); a += y * std::sin (m * ph); bb += y * std::cos (m * ph); } hm[m - 1] = 2 * std::sqrt (a * a + bb * bb) / N; }
        const float bw = jmin (46.0f, (hw - 10) / 7); double thd = 0;
        for (int i = 1; i < 8; ++i)
        {
            const double r = hm[i] / (hm[0] + 1e-12), dbc = 20 * std::log10 (r + 1e-6); thd += r * r;
            const float bh = (float) jlimit (0.0, 1.0, (dbc + 90) / 90) * (cw * 0.5f), bx = hx + (float) (i - 1) * (bw + 4), by = base - bh;
            g.setColour (i % 2 == 1 ? col::cM : col::cL); g.fillRect (bx, by, bw, bh);
            text (g, "H" + String (i + 1), bx + bw / 2, base + 14, col::inkDim, Justification::horizontallyCentred, 11.0f);
            text (g, dbc < -89 ? String ("-90") : String (roundToInt (dbc)), bx + bw / 2, by - 4, col::ink, Justification::horizontallyCentred, 10.0f);
        }
        text (g, "even (H2, H4) sound warm, odd (H3, H5) sound edgy. THD " + String (std::sqrt (thd) * 100, 2) + " %", hx, base + 32, col::inkDim, Justification::left, 11.0f);
        const float fy = base + 54, fh = h - 30 - fy - 8;
        if (fh > 14)
        {
            text (g, "Bandwidth", hx, fy, col::inkDim, Justification::left, 11.0f);
            Path bp; for (int i = 0; i <= 100; ++i) { const double fr = 20 * std::pow (1000.0, i / 100.0), m = 20 * std::log10 (1 / std::sqrt (1 + std::pow (fr / T.fc, 2))); const float px = hx + i / 100.0f * hw, py = fy + 8 + (float) jlimit (0.0, 1.0, -m / 12) * fh; if (i) bp.lineTo (px, py); else bp.startNewSubPath (px, py); }
            g.setColour (col::cAcc); g.strokePath (bp, PathStrokeType (2.0f)); text (g, "-3 dB at " + pvc::fmtHz ((float) T.fc), hx + hw, fy, col::cAcc, Justification::right, 11.0f);
        }
        const float k = proc.live.tubeK.load();
        if (! narrow()) text (g, "Active tube: " + String (tb.name) + " (" + tb.eu + ")  ·  " + tb.rate + "  ·  Voicing " + String (roundToInt (f ("tvoice"))) + " %  ·  Colour " + String (roundToInt (f ("tcol"))) + " %  ·  voltage "
                 + (b ("tvolt") ? "HIGH" : "NORMAL") + (k > 0.02f && k < 0.98f ? " (settling)" : ""), w - 14, h - 8, col::cAcc, Justification::right, 12.0f);
    }

    // ---- GR history ----
    void paintGR (Graphics& g)
    {
        const float w = vw(), h = vh(), m = 40, top = 16, bot = h - 20;
        for (int d = 0; d <= 24; d += 6) { const float y = top + d / 24.0f * (bot - top); g.setColour (col::grid); g.drawHorizontalLine ((int) y, m, w - 14); text (g, d ? "-" + String (d) : String ("0"), m - 6, y + 3, col::inkDim, Justification::right, 10.0f); }
        text (g, "last 8 seconds, dB of gain reduction", m, 11, col::inkDim, Justification::left, 11.0f);
        const std::vector<float>* ser[3] = { &gh, &eh, &dh }; const Colour cc[3] = { col::cAcc, col::cM, col::cR }; const char* nm[3] = { "compressor", "expander / gate", "de-esser" };
        for (int k = 0; k < 3; ++k)
        {
            const auto& a = *ser[k]; Path p; p.startNewSubPath (m, top); const float n = (float) a.size() - 1;
            for (size_t i = 0; i < a.size(); ++i) p.lineTo (m + (float) i / n * (w - m - 14), top + jlimit (0.0f, 1.0f, a[i] / 24) * (bot - top));
            p.lineTo (w - 14, top); p.closeSubPath();
            g.setColour (cc[k].withAlpha (0.35f)); g.fillPath (p); g.setColour (cc[k]); g.strokePath (p, PathStrokeType (2.0f));
            text (g, nm[k], w - 20 - k * 120, bot + 14, cc[k], Justification::right, 11.0f);
        }
    }

    // ---- Signal flow ----
    std::vector<std::pair<Rectangle<float>, int>> flowBoxes;
    void paintFlow (Graphics& g)
    {
        flowBoxes.clear();
        const bool pre = b ("eqpre"), eqOff = b ("eqbyp");
        struct B { String t, s; bool on; int act; };
        std::vector<B> bs { { "Input", "", true, 0 }, { "Preamp", "gain " + pvc::fmtDb (totalGain()) + (b ("pad") ? ", pad" : ""), true, 0 },
            { "Tube", String (kTubes[jlimit (0, 9, (int) f ("tube"))].name) + ", " + (b ("tvolt") ? "high" : "normal"), true, 0 } };
        const B eqb { "EQ", eqOff ? "bypassed" : "4 band", ! eqOff, 1 };
        if (pre) bs.push_back (eqb);
        bs.push_back ({ "Exp / gate", f ("ethr") > -79.5f ? (b ("emode") ? "gate" : "1:1.5") : "off", f ("ethr") > -79.5f, 0 });
        StringArray on; if (f ("ratio") > 1.05f) on.add (String (f ("ratio"), 1) + ":1"); if (f ("lift") > 0.5f) on.add ("lift " + String (roundToInt (f ("lift"))) + " %"); if (f ("ds") > 1) on.add ("de-ess"); bs.push_back ({ "Comp, Lift, de-ess", on.isEmpty() ? String ("off") : on.joinIntoString (", "), ! on.isEmpty(), 0 });
        if (! pre) bs.push_back (eqb);
        bs.push_back ({ "Output", pvc::formatValue ("out", f ("out")), true, 0 }); bs.push_back ({ "TP limiter", b ("lim") ? "-1.2 dBFS" : "off", b ("lim"), 2 });
        const float w = vw(), h = vh(), gap = 26, bh = narrow() ? 58.0f : 100.0f, y0 = narrow() ? 6.0f : h / 2 - 50; const size_t per = narrow() ? 4 : bs.size(); const float n = (float) per, bw = (w - 60 - gap * (n - 1)) / n;
        for (size_t i = 0; i < bs.size(); ++i)
        {
            const Rectangle<float> r (30 + (float) (i % per) * (bw + gap), y0 + (float) (i / per) * (bh + 10), bw, bh);
            g.setColour (bs[i].on ? Colour (0xff12201c) : col::panel); g.fillRoundedRectangle (r, 6); g.setColour (bs[i].on ? col::cL : col::line); g.drawRoundedRectangle (r, 6, 1.5f);
            g.setColour (bs[i].on ? col::ink : col::inkDim); g.setFont (labelFont (18.0f, true)); g.drawFittedText (bs[i].t.toUpperCase(), r.withHeight (narrow() ? 36.0f : 60.0f).reduced (5, 0).toNearestInt(), Justification::centred, 1, 0.7f);
            g.setColour (col::cL); g.setFont (monoPx (10.0f)); g.drawFittedText (bs[i].s, r.withTrimmedTop (narrow() ? 31.0f : 56.0f).withHeight (24).reduced (4, 0).toNearestInt(), Justification::centred, 1, 0.6f);
            if (i + 1 < bs.size() && (i + 1) % per) { Path a; a.addArrow ({ r.getRight() + 3, r.getCentreY(), r.getRight() + gap - 3, r.getCentreY() }, 2.0f, 10, 8); g.setColour (col::inkDim); g.fillPath (a); }
            if (bs[i].act) flowBoxes.push_back ({ r, bs[i].act });
        }
        text (g, "Click EQ to move it before or after the dynamics; click the limiter to switch it.", 30, narrow() ? h - 5 : h - 14, col::inkDim, Justification::left, 11.0f);
    }

    void paint (Graphics& g) override
    {
        g.fillAll (col::disp); g.addTransform (AffineTransform::scale (ck));
        switch (view) { case 0: paintEQ (g); break; case 1: paintDyn (g); break; case 2: paintTube (g); break; case 3: paintGR (g); break; case 4: paintFlow (g); break; default: break; }
    }
    int nearest (Point<float> p) const { int best = -1; float bd = 2500; int k = 0; for (auto& n : nodes()) { const float d = p.getDistanceSquaredFrom ({ n.x, n.y }); if (d < bd) { bd = d; best = k; } ++k; } return best; }
    void mouseDown (const MouseEvent& e) override
    {
        if (view == 0) { drag = nearest (pt (e)); repaint(); }
        else if (view == 1)
        {
            float s, ox; const auto th = dyxy (f ("thr"), f ("thr"), s, ox), re = dyxy (0, transfer (0), s, ox), ex = dyxy (gateDot(), gateDot(), s, ox);
            float bd = 900; dragDyn = 0; int k = 1; for (auto p : { th, re, ex }) { const float d = pt (e).getDistanceSquaredFrom (p); if (d < bd) { bd = d; dragDyn = k; } ++k; }
        }
        else if (view == 4) for (auto& [r, a] : flowBoxes) if (r.contains (pt (e))) { if (a == 1) set ("eqpre", b ("eqpre") ? 0.0f : 1.0f); else set ("lim", b ("lim") ? 0.0f : 1.0f); }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (view == 0 && drag >= 0)
        {
            const auto n = nodes()[(size_t) drag]; const double fr = xf (pt (e).x);
            set (n.g, (float) jlimit (-15.0, 15.0, std::round (yd (pt (e).y) * 10) / 10));
            if (drag == 0) set ("lf", fr < 87 ? 0.0f : 1.0f); else if (drag == 3) set ("hf", fr < 8660 ? 0.0f : 1.0f);
            else set (n.fr, (float) fr);
        }
        else if (view == 1 && dragDyn)
        {
            float s, ox; const auto a = dyxy (-70, -70, s, ox); const float inv = -70 + (pt (e).x - ox) / dyW (s) * 70, outv = -70 + (a.y - pt (e).y) / s * 70;
            if (dragDyn == 1) set ("thr", jlimit (-64.0f, -4.0f, std::round (inv * 2) / 2));
            else if (dragDyn == 3) set ("ethr", jlimit (-80.0f, 0.0f, std::round ((inv - gateX (0)) * 2) / 2));
            else { const float d = outv - f ("thr"); set ("ratio", d < 0.4f ? 20.0f : jlimit (1.0f, 20.0f, std::round ((0 - f ("thr")) / jmax (0.3f, d) * 10) / 10)); }
        }
    }
    void mouseUp (const MouseEvent&) override { drag = -1; dragDyn = 0; repaint(); }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        if (view != 0) return; const int k = nearest (pt (e)); if (k < 0) return;
        const auto n = nodes()[(size_t) k]; if (auto* p = proc.apvts.getParameter (n.q)) p->setValueNotifyingHost (jlimit (0.0f, 1.0f, p->getValue() + (w.deltaY > 0 ? 0.03f : -0.03f)));
    }
    String getTooltip() override
    {
        static const char* t[] = { "EQ: drag a dot to set gain and frequency (low and high snap to their two frequencies), the wheel sets Q. Shaded: the output spectrum.",
            "Dynamics: drag the yellow dot (threshold), the pink dot (ratio) or the purple dot (expander or gate threshold).",
            "Tube: the transfer curve of the active tube at its voltage, the harmonics it adds at the current drive, and its bandwidth.",
            "Gain reduction of the last 8 seconds: compressor, expander or gate, de-esser.", "Signal flow. Click EQ to move it before or after the dynamics.", "" };
        return proc.bubbles ? String (t[jlimit (0, 5, view)]) : String();
    }
private:
    float ck; PurrVoiceProcessor& proc; dsp::FFT fft; dsp::WindowingFunction<float> win;
    std::array<float, 2 * PurrVoiceProcessor::specN> buf {}; std::vector<float> spec, gh, eh, dh; TextEditor notes; int drag = -1, dragDyn = 0;
};

//==============================================================================
class HitButton : public Component, public SettableTooltipClient
{
public:
    HitButton (const L::R& r, String tip, std::function<void()> fn) : onClick (std::move (fn)) { setBounds (ri (r)); setTooltip (tip); setMouseCursor (MouseCursor::PointingHandCursor); }
    void paint (Graphics& g) override { if (isMouseOver()) { g.setColour (Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 3.0f); } }
    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }
    void mouseUp (const MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    std::function<void()> onClick;
};

// A card over the plugin's own window (Guide, Settings, About, preset names), like the mockup's cards. It is a normal child
// component, so it shows wherever the plugin window shows, in every host.
class Sheet : public Component
{
public:
    Sheet (const String& t, std::function<void()> onClose) : title (t), close (std::move (onClose)) { setWantsKeyboardFocus (true); }
    void head (const String& s) { rows.push_back ({ 0, s }); }
    void text (const String& s) { rows.push_back ({ 1, s }); }
    void edit (const String& s) { rows.push_back ({ 2, s }); }
    void choice (const String& s, StringArray o, int sel, std::function<void (int)> f) { Row r { 3, s }; r.opts = o; r.sel = sel; r.pick = std::move (f); rows.push_back (std::move (r)); }
    void button (const String& s, std::function<void()> f, bool main = false) { btns.push_back ({ s, std::move (f), main, {} }); }
    String editText() const { return editor ? editor->getText().trim() : String(); }
    void build()
    {
        const float w = 940, pad = 28, in = w - 2 * pad; float y = pad + 44;
        for (auto& r : rows)
        {
            if (r.kind == 0) { r.area = { pad, y + 4, in, 24 }; y += 32; }
            else if (r.kind == 1) { const auto tl = layout (r.s, in); r.area = { pad, y, in, tl.getHeight() }; y += tl.getHeight() + 14; }
            else if (r.kind == 2) { r.area = { pad, y, in, 44 }; y += 60; }
            else { r.boxes.clear(); float x = w - pad; for (int i = r.opts.size(); --i >= 0;) { const float bw = tw (r.opts[i], 20) + 30; x -= bw; r.boxes.insert (r.boxes.begin(), Rectangle<float> (x, y, bw, 40)); x -= 8; } r.area = { pad, y, x - pad, 40 }; y += 52; }
        }
        float x = w - pad; for (int i = (int) btns.size(); --i >= 0;) { auto& b = btns[(size_t) i]; const float bw = tw (b.s, 20) + 34; x -= bw; b.r = { x, y + 8, bw, 42 }; x -= 10; }
        const float h = y + 50 + pad; box = Rectangle<float> (0, 0, w, h).withCentre (getLocalBounds().toFloat().getCentre());
        for (auto& r : rows) if (r.kind == 2)
        {
            editor = std::make_unique<TextEditor>(); editor->setFont (monoFont (20.0f)); editor->setJustification (Justification::centredLeft); editor->setInputRestrictions (60); editor->setText (r.s, false);
            editor->setColour (TextEditor::backgroundColourId, col::disp); editor->setColour (TextEditor::textColourId, col::ink); editor->setColour (TextEditor::outlineColourId, col::line); editor->setColour (TextEditor::focusedOutlineColourId, col::cL);
            addAndMakeVisible (*editor); editor->setBounds (r.area.translated (box.getX(), box.getY()).toNearestInt()); editor->onReturnKey = [this] { press ((int) btns.size() - 1); }; editor->onEscapeKey = [this] { close(); };
            if (editor->isShowing()) { editor->grabKeyboardFocus(); editor->selectAll(); }
        }
        if (! editor && isShowing()) grabKeyboardFocus();
        repaint();
    }
    void refresh() { repaint(); }
    void paint (Graphics& g) override
    {
        g.fillAll (Colours::black.withAlpha (0.67f)); DropShadow (Colours::black, 40, { 0, 14 }).drawForRectangle (g, box.toNearestInt());
        g.setColour (col::panel); g.fillRoundedRectangle (box, 8); g.setColour (col::inkDim.withAlpha (0.45f)); g.drawRoundedRectangle (box.reduced (0.5f), 8, 1.2f);
        Graphics::ScopedSaveState ss (g); g.addTransform (AffineTransform::translation (box.getX(), box.getY()));
        g.setColour (col::ink); g.setFont (labelFont (32.0f, true, 0.14f)); g.drawText (title.toUpperCase(), Rectangle<float> (28, 24, 880, 36), Justification::centredLeft, false);
        for (auto& r : rows)
        {
            if (r.kind == 0) { g.setColour (col::cL); g.setFont (labelFont (19.0f, true, 0.18f)); g.drawText (r.s.toUpperCase(), r.area, Justification::centredLeft, false); }
            else if (r.kind == 1) layout (r.s, r.area.getWidth()).draw (g, r.area);
            else if (r.kind == 3)
            {
                g.setColour (col::ink); g.setFont (labelFont (21.0f)); g.drawFittedText (r.s, r.area.toNearestInt(), Justification::centredLeft, 2, 0.9f);
                for (int i = 0; i < r.opts.size(); ++i) chip (g, r.boxes[(size_t) i], r.opts[i], i == r.sel);
            }
        }
        for (auto& b : btns) chip (g, b.r, b.s, b.main);
    }
    void mouseDown (const MouseEvent& e) override { if (! box.contains (e.position)) close(); }
    void mouseUp (const MouseEvent& e) override
    {
        const auto p = e.position - box.getPosition();
        for (int i = 0; i < (int) btns.size(); ++i) if (btns[(size_t) i].r.contains (p)) { press (i); return; }
        for (auto& r : rows) for (int i = 0; i < (int) r.boxes.size(); ++i) if (r.boxes[(size_t) i].contains (p)) { r.sel = i; repaint(); if (auto f = r.pick) f (i); return; }
    }
    void mouseMove (const MouseEvent& e) override
    {
        const auto p = e.position - box.getPosition(); bool on = false; for (auto& b : btns) on = on || b.r.contains (p); for (auto& r : rows) for (auto& q : r.boxes) on = on || q.contains (p);
        setMouseCursor (on ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
    }
    bool keyPressed (const KeyPress& k) override { if (k == KeyPress::escapeKey || k == KeyPress::returnKey) { if (k == KeyPress::returnKey && editor) press ((int) btns.size() - 1); else close(); } return true; }
private:
    struct Row { int kind; String s; StringArray opts {}; int sel = 0; std::function<void (int)> pick {}; Rectangle<float> area {}; std::vector<Rectangle<float>> boxes {}; };
    struct Btn { String s; std::function<void()> f; bool main; Rectangle<float> r; };
    void press (int i) { auto f = btns[(size_t) i].f; if (f) f(); close(); }
    static float tw (const String& s, float h) { return GlyphArrangement::getStringWidth (labelFont (h, true, 0.06f), s.toUpperCase()); }
    static TextLayout layout (const String& s, float w) { AttributedString a; a.setLineSpacing (3.0f); a.append (s, labelFont (21.0f, false, 0.02f), Colour (0xffd6d8de)); TextLayout t; t.createLayout (a, w); return t; }
    static void chip (Graphics& g, Rectangle<float> r, const String& s, bool on)
    {
        g.setColour (on ? col::cL.withAlpha (0.13f) : col::panel2); g.fillRoundedRectangle (r, 3); g.setColour (on ? col::cL : col::line); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1.4f);
        g.setColour (on ? col::cL : col::ink); g.setFont (labelFont (20.0f, true, 0.06f)); g.drawText (s.toUpperCase(), r, Justification::centred, false);
    }
    String title; std::function<void()> close; std::vector<Row> rows; std::vector<Btn> btns; Rectangle<float> box; std::unique_ptr<TextEditor> editor;
};

class LaF : public LookAndFeel_V4
{
public:
    LaF() { refresh(); }
    void refresh()
    {
        setColour (PopupMenu::backgroundColourId, col::panel); setColour (PopupMenu::textColourId, col::ink); setColour (PopupMenu::highlightedBackgroundColourId, col::panel2);
        setColour (PopupMenu::highlightedTextColourId, col::cL); setColour (PopupMenu::headerTextColourId, col::cL);
        setColour (ComboBox::backgroundColourId, Colour (0xff101115)); setColour (ComboBox::textColourId, col::ink); setColour (ComboBox::outlineColourId, col::line); setColour (ComboBox::arrowColourId, col::ink);
        setColour (TooltipWindow::backgroundColourId, Colour (0xff1c1d22)); setColour (TooltipWindow::textColourId, col::ink); setColour (TooltipWindow::outlineColourId, col::line);
        setColour (TextButton::buttonColourId, Colour (0xff1c1d22)); setColour (TextButton::textColourOffId, col::ink); setColour (TextEditor::backgroundColourId, Colour (0xff101115));
    }
    int ts = 0; float comboPx = 11;   // the text size of this window
    float big (float a, float b, float c) const { return ts >= 2 ? c : ts == 1 ? b : a; }
    Font getComboBoxFont (ComboBox&) override { return labelPx (comboPx, true, 0.02f); }
    Font getPopupMenuFont() override { return labelFont (big (22, 26, 31)); }
    // menus open inside the plugin window, not as windows of their own: hosts keep those behind, or on another screen
    PopupMenu::Options getOptionsForComboBoxPopupMenu (ComboBox& b, Label& l) override { return LookAndFeel_V4::getOptionsForComboBoxPopupMenu (b, l).withParentComponent (menuParent).withStandardItemHeight ((int) big (30, 36, 42)); }
    Component* menuParent = nullptr;
    Font getTextButtonFont (TextButton&, int) override { return labelFont (15.0f, true); }
    Rectangle<int> getTooltipBounds (const String& t, Point<int> pos, Rectangle<int> parent) override
    {
        const TextLayout tl = layoutTip (t); const int w = (int) tl.getWidth() + 18, h = (int) tl.getHeight() + 14;
        return Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 12, pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 18, w, h).constrainedWithin (parent);
    }
    void drawTooltip (Graphics& g, const String& t, int w, int h) override
    {
        g.fillAll (Colour (0xff1c1d22)); g.setColour (col::cL.withAlpha (0.6f)); g.drawRect (0, 0, w, h);
        layoutTip (t).draw (g, Rectangle<float> (9.0f, 7.0f, (float) w - 18.0f, (float) h - 14.0f));
    }
    TextLayout layoutTip (const String& t) const
    {
        AttributedString s; const auto head = t.upToFirstOccurrenceOf ("\n", false, false), body = t.fromFirstOccurrenceOf ("\n", false, false);
        s.append (head + (body.isNotEmpty() ? "\n" : ""), labelFont (big (15, 18, 21), true), col::cL); if (body.isNotEmpty()) s.append (body, labelFont (big (14, 17, 20)), col::ink);
        TextLayout tl; tl.createLayout (s, big (340, 400, 460)); return tl;
    }
};

//==============================================================================
struct PurrVoiceEditor::Content : public Component
{
    Content (PurrVoiceEditor& o, PurrVoiceProcessor& p, const L::Lay& l) : lay (l), owner (o), proc (p), display (p, l)
    {
        laf.ts = lay.ts; laf.comboPx = lay.f_tubeSel; laf.menuParent = this; setLookAndFeel (&laf); applyLook();
        // the walnut wood cheeks of the suite (same files as cat-ui assets/wood, see catui::drawWoodCheeks)
        woodL = ImageCache::getFromMemory (BinaryData::woodleft_jpg, BinaryData::woodleft_jpgSize); woodR = ImageCache::getFromMemory (BinaryData::woodright_jpg, BinaryData::woodright_jpgSize);
        for (auto& k : lay.knobs) if (k.r.w > 0) if (auto* prm = proc.apvts.getParameter (k.id)) { auto* w = new KnobW (*prm, k, proc.bubbles); if (String (k.id) == "rel") w->hwRange = proc.apvts.getRawParameterValue ("hwr"); addAndMakeVisible (knobs.add (w)); }
        for (auto& l2 : lay.leds) if (l2.r.w > 0) if (auto* prm = proc.apvts.getParameter (String (l2.id) == "byp" ? "power" : l2.id)) addAndMakeVisible (leds.add (new LedW (*prm, l2, proc.bubbles, lay.ts > 0)));
        for (auto& sd : lay.sws) if (sd.r.w > 0)
        { const String id (sd.id); if (auto* prm = proc.apvts.getParameter (id == "eqpos" ? "eqpre" : id)) addAndMakeVisible (sws.add (new SwitchW (*prm, sd, proc.bubbles, lay.ts > 0))); }
        addAndMakeVisible (display);
        // tube menu
        tubeBox.setBounds (ri (lay.tubeSel)); for (int i = 0; i < purrvc::kNumTubes; ++i) tubeBox.addItem (String (kTubes[i].name) + " · " + String (kTubes[i].eu).upToFirstOccurrenceOf (" /", false, false) + (String (kTubes[i].eu).contains ("aged") ? " aged" : ""), i + 1);
        tubeAttach = std::make_unique<ComboBoxParameterAttachment> (*proc.apvts.getParameter ("tube"), tubeBox); if (lay.tubeSel.w > 0) addAndMakeVisible (tubeBox);
        tubeBox.setTooltip ("Tube\nPick the tube type: cat names, the real type in small text. Each has its own curve, voicing, bandwidth, sag and noise.");
        // header and tabs
        auto add = [this] (const L::R& r, String tip, std::function<void()> fn) { addAndMakeVisible (hits.add (new HitButton (r, tip, std::move (fn)))); };
        add (lay.pPrev, "Previous preset", [this] { step (-1); }); add (lay.pNext, "Next preset", [this] { step (1); });
        add (lay.pName, "Presets\nClick to pick a preset. Double-click to rename your own.", [this] { presetMenu(); });
        add (lay.pSave, "Save\nSave the sound as your own preset.", [this] { savePreset(); }); add (lay.pMore, "More\nRename, delete, export, import, init.", [this] { moreMenu(); });
        add (lay.bHelp, "Guide", [this] { guide(); }); add (lay.bSet, "Settings", [this] { settings(); }); add (lay.bAbout, "About & Support", [this] { about(); });
        for (int i = 0; i < (int) std::size (lay.tabs); ++i) add (lay.tabs[i].r, {}, [this, i] { pickView (i); });
        auto cycle = [this] (const char* id) { if (auto* p = proc.apvts.getParameter (id)) { const int v = ((int) p->convertFrom0to1 (p->getValue()) + 1) % 5; p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); p->endChangeGesture(); } repaint(); };
        if (lay.pageA.w > 0) { add (lay.pageA, "Preamp and Dynamics\nShow the Preamp and Dynamics panels.", [this] { owner.page = 0; if (view == 0) setView (1); }); add (lay.pageB, "EQ and Output\nShow the EQ and Output panels.", [this] { owner.page = 1; if (view == 1 || view == 2) setView (0); }); }
        if (lay.hpsB.w > 0) add (lay.hpsB, "High pass slope\nClick to step the steepness: 6, 12, 24, 48 or 96 dB per octave. 6 is gentle, 96 is a wall.", [cycle] { cycle ("hps"); });
        if (lay.lpsB.w > 0) add (lay.lpsB, "Low pass slope\nClick to step the steepness: 6, 12, 24, 48 or 96 dB per octave. 6 is gentle, 96 is a wall.", [cycle] { cycle ("lps"); });
        setWantsKeyboardFocus (true);
    }
    ~Content() override { setLookAndFeel (nullptr); }

    void setView (int v) { view = v; display.setView (v); repaint(); }
    // Huge text: the EQ, Dynamics and Tube views bring the page with their knobs (the editor swaps it on its next tick)
    void pickView (int v) { setView (v); if (v == 0) owner.page = 1; else if (v == 1 || v == 2) owner.page = 0; }
    float f (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

    void paint (Graphics& g) override
    {
        const float px = g.getInternalContext().getPhysicalPixelScaleFactor(); faceWant = jlimit (400, face.getWidth(), roundToInt (px * (float) lay.W));
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (faceFit.isValid() ? faceFit : face, Rectangle<float> (0, 0, (float) lay.W, (float) lay.H));
        g.drawImage (woodL, Rectangle<float> (0, 0, (float) kCheek, (float) lay.H)); g.drawImage (woodR, Rectangle<float> ((float) (lay.W - kCheek), 0, (float) kCheek, (float) lay.H));
        g.setColour (Colours::black.withAlpha (0.6f)); g.drawRect (Rectangle<float> (0, 0, (float) kCheek, (float) lay.H), 1.0f); g.drawRect (Rectangle<float> ((float) (lay.W - kCheek), 0, (float) kCheek, (float) lay.H), 1.0f);
        // active tab
        static const char* tn[] = { "EQ", "DYNAMICS", "TUBE", "GR HISTORY", "SIGNAL FLOW", "RECALL NOTES" };
        { const auto r = rf (lay.tabs[view].r); g.setColour (Colour (0xff0d2622)); g.fillRoundedRectangle (r, 2); g.setColour (col::cL); g.drawRoundedRectangle (r.reduced (0.5f), 2, 1.0f);
          g.setFont (labelPx (lay.f_tab, true, lay.ts ? 0.06f : 0.1f)); g.drawText (tn[view], r, Justification::centred); }
        // preset name
        g.setColour (col::ink); g.setFont (monoPx (lay.f_pName)); g.drawText (proc.presetName, rf (lay.pName).withTrimmedLeft (12).withTrimmedRight (40), Justification::centredLeft, true);
        // preamp readouts
        const bool pageDyn = lay.tubeSel.w > 0, pageOut = lay.ro.w > 0;   // Huge shows two panels at a time
        if (pageDyn)
        {
        const float tk = proc.live.tubeK.load(), gain = 0.6f * f ("gpos") - (f ("pad") > 0.5f ? 20.0f : 0.0f) + 1.5f * tk;
        g.setColour (col::inkDim); g.setFont (monoPx (lay.f_gTot)); g.drawText ("gain " + pvc::fmtDb (gain), rf (lay.gTot).withTrimmedLeft (-80).expanded (0, 2), Justification::centredRight, false);
        const auto& tb = kTubes[jlimit (0, 9, (int) f ("tube"))];
        g.setColour (col::cAcc); g.setFont (labelPx (lay.f_tRate, true)); { const auto rr = rf (lay.tRate); g.drawText (tb.rate, Rectangle<float> (rr.getRight() - 110, rr.getY() - 2, 110, rr.getHeight() + 4), Justification::centredRight, false); }
        for (int i = 0; i < 4; ++i) { const auto d = rf (lay.tDots); g.setColour (i < tb.lvl ? col::cAcc : Colour (0xff3a3d48)); g.fillEllipse (d.getX() + 3 + (float) i * 12, d.getCentreY() - 4.5f, 9, 9); }
        { const auto r = rf (lay.tLine); g.setColour (col::ink); g.setFont (labelPx (lay.f_tLine, true)); const float n = lay.f_tLine * 1.12f; g.drawText (tb.name, r.withHeight (n), Justification::centredLeft, false);
          g.setColour (col::inkDim); g.setFont (labelPx (lay.f_tLineS)); g.drawText (String (tb.eu).toUpperCase(), Rectangle<float> (r.getX(), r.getY() + n + 1, r.getWidth() + 20, lay.f_tLineS * 1.2f), Justification::centredLeft, false); }
        { const float tgt = f ("tvolt") > 0.5f ? 1.0f : 0.0f, left = std::abs (tgt - tk), done = 1 - left; const auto r = rf (lay.settleB);
          g.setColour (Colour (0xff2a2c34)); g.fillRoundedRectangle (r, 2); g.setColour (col::cL); g.fillRoundedRectangle (r.withWidth (r.getWidth() * done), 2);
          g.setColour (col::inkDim); g.setFont (labelPx (lay.f_settleT, false, 0.1f)); g.drawText (left > 0.03f ? "SETTLING " + String (roundToInt (done * 100)) + " %" : String ("SETTLED"), rf (lay.settleT).withTrimmedRight (-60), Justification::centredLeft, false); }
        // dynamics GR meter
        { Rectangle<float> r; const Zoom zz (g, lay.cvGR, lay.ck, r); g.setColour (col::disp); g.fillRect (r); const float bw = (r.getWidth() - 44) / 24, gr = jmin (24.0f, mGr);
          for (int i = 0; i < 24; ++i) { const bool on = gr >= (float) i + 0.5f; g.setColour ((i >= 16 ? col::cR : i >= 6 ? col::cAcc : col::cL).withAlpha (on ? 1.0f : 0.15f)); g.fillRect (r.getX() + 6 + (float) i * bw, r.getY() + 8, bw - 1.5f, 16.0f); }
          for (int d : { 0, 3, 6, 12, 18, 24 }) text (g, String (d), r.getX() + 6 + (float) d * bw, r.getBottom() - 6, col::inkDim, Justification::horizontallyCentred, 9.0f);
          const float br = mEg <= 0.2f ? 0.1f : mEg < 5 ? 0.45f : 1.0f; g.setColour (col::cAcc.withAlpha (br)); g.fillEllipse (r.getRight() - 26, r.getY() + 9, 16, 16); }
        }
        if (pageOut)
        { static const char* sl[5] = { "6 dB/OCT", "12 dB/OCT", "24 dB/OCT", "48 dB/OCT", "96 dB/OCT" }; int k = 0;
          for (auto r0 : { lay.hpsB, lay.lpsB }) { const auto r = rf (r0); g.setColour (Colour (0xff101115)); g.fillRoundedRectangle (r, 3); g.setColour (col::line); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1.0f);
            g.setColour (col::cAcc); g.setFont (lay.ts ? labelPx (lay.f_hpsB, true, 0.02f) : monoPx (lay.f_hpsB)); g.drawText (sl[jlimit (0, 4, (int) f (k ? "lps" : "hps"))], r, Justification::centred, false); ++k; } }
        if (pageDyn)
        { const bool hw = f ("hwr") > 0.5f; const String t[3] = { hw ? "300ms" : "3ms", hw ? "1s" : "100ms", hw ? "100ms" : "0.1ms" }; int k = 0;   // corner scale of the Release knob
          for (auto r0 : { lay.relC0, lay.relC1, lay.relC2 }) { const auto r = rf (r0); g.setColour (col::inkDim); g.setFont (lay.ts ? labelPx (lay.f_relC0, true, 0.02f) : monoPx (lay.f_relC0)); g.drawText (t[k], k == 1 ? r.withWidth (90) : r.withTrimmedLeft (-60), k == 1 ? Justification::centredLeft : Justification::centredRight, false); ++k; } }
        if (pageOut) { paintVU (g); paintMeters (g); paintRo (g); }
    }
    // meters and displays of the larger text sizes are drawn ck times larger, from their top left corner; r becomes their area in drawing units
    struct Zoom
    {
        Zoom (Graphics& g, const L::R& q, float k, Rectangle<float>& r) : ss (g) { g.addTransform (AffineTransform::scale (k).translated ((float) q.x, (float) q.y)); r = { 0, 0, (float) q.w / k, (float) q.h / k }; }
        Graphics::ScopedSaveState ss;
    };
    void paintVU (Graphics& g)
    {
        Rectangle<float> r; const Zoom zz (g, lay.cvVU, lay.ck, r); g.setColour (Colour (0xffe9dfb8)); g.fillRect (r); const float w = r.getWidth(), h = r.getHeight(), cx = r.getX() + w / 2, cy = r.getY() + h + 22, R = h + 2;
        auto ang = [] (float vu) { return -MathConstants<float>::halfPi - 0.82f + (jlimit (-20.0f, 3.0f, vu) + 20) / 23 * 1.64f; };
        for (int v : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
        {
            const float a = ang ((float) v), r0 = R - 10, r1 = R - 2 - ((v % 5 == 0) ? 5.0f : 0.0f) + 4; g.setColour (v > 0 ? Colour (0xffb01030) : Colour (0xff222222));
            g.drawLine (cx + std::cos (a) * r0, cy + std::sin (a) * r0, cx + std::cos (a) * r1, cy + std::sin (a) * r1, 1.2f);
            if (v == -20 || v == -10 || v == -5 || v == 0 || v == 3) text (g, String (v), cx + std::cos (a) * (R - 22), cy + std::sin (a) * (R - 22) + 3, v > 0 ? Colour (0xffb01030) : Colour (0xff222222), Justification::horizontallyCentred, 10.0f);
        }
        text (g, "VU", cx, r.getY() + h - 26, Colour (0xff222222), Justification::horizontallyCentred, 10.0f);
        Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt());
        const float a2 = ang (mVu + 20); g.setColour (Colour (0xff111111)); g.drawLine (cx, cy, cx + std::cos (a2) * (R - 6), cy + std::sin (a2) * (R - 6), 1.6f);
    }
    void paintMeters (Graphics& g)
    {
        Rectangle<float> r; const Zoom zz (g, lay.cvM, lay.ck, r); g.setColour (col::disp); g.fillRect (r);
        const float x0 = r.getX() + 26, x1 = r.getRight() - 52, lo = -50, sw = (x1 - x0) / 50, rh = (r.getHeight() - 26) / 2 - 3;
        const float lv[2] = { mAl, mAr }, pk[2] = { mPl, mPr };
        for (int k = 0; k < 2; ++k)
        {
            const float y = r.getY() + 6 + (float) k * (rh + 4); text (g, k ? "R" : "L", r.getX() + 12, y + rh / 2 + 4, col::inkDim, Justification::horizontallyCentred, 11.0f);
            for (int s = 0; s < 50; ++s) { const float d = lo + (float) (s + 1) * (0 - lo) / 50, on = lv[k] >= d - 0.5f * (0 - lo) / 50; g.setColour ((d > -0.01f ? Colour (0xffFF1383) : d > -12 ? Colour (0xffA43DFF) : Colour (0xff6CC9F5)).withAlpha (on ? 1.0f : 0.13f)); g.fillRect (x0 + (float) s * sw, y, sw - 1, rh); }
            const float px = x0 + jlimit (0.0f, 1.0f, (pk[k] - lo) / (0 - lo)) * (x1 - x0); g.setColour (col::ink); g.fillRect (px - 1, y - 1, 2.0f, rh + 2);
            const bool clip = pk[k] > -0.2f; g.setColour (col::cR.withAlpha (clip ? 1.0f : 0.2f)); g.fillRect (x1 + 8, y, 38.0f, rh);
            if (k == 0) text (g, "CLIP", x1 + 27, y + rh / 2 + 3, clip ? Colours::white : col::inkDim, Justification::horizontallyCentred, 9.0f);
        }
        for (int d : { -50, -40, -30, -20, -10, -5, 0 }) if (! (lay.ts && d == -5) && ! (lay.ts >= 2 && d != -40 && d != -20 && d != 0)) text (g, String (d), x0 + (d - lo) / (0 - lo) * (x1 - x0), r.getBottom() - 3, d == -20 ? col::cAcc : col::inkDim, Justification::horizontallyCentred, 9.0f);
    }
    void paintRo (Graphics& g)
    {
        auto fmt = [] (float v) { return v > -89 ? String (v, 1) : String ("-inf"); }; auto gr = [] (float v) { return v > 0.05f ? "-" + String (v, 1) : String ("0.0"); };
        const String rows[7][2] = { { "In peak", fmt (mIn) }, { "Out peak", fmt (mOut) }, { "Comp GR", gr (mGr) }, { "Exp/gate", gr (mEg) }, { "De-ess GR", gr (mDg) },
                                    { "Tube", kTubes[jlimit (0, 9, (int) f ("tube"))].name }, { "Voltage", f ("tvolt") > 0.5f ? "HIGH" : "NORMAL" } };
        const auto r = rf (lay.ro); const float cw = r.getWidth() / 2, rh = lay.f_roRow;
        for (int i = 0; i < 7; ++i)
        {
            const Rectangle<float> c (r.getX() + (float) (i % 2) * cw + (i % 2 ? 6.0f : 0.0f), r.getY() + (float) (i / 2) * rh, cw - 8, lay.f_ro * 1.32f);
            g.setColour (col::inkDim); g.setFont (monoPx (lay.f_ro)); g.drawText (rows[i][0], c, Justification::centredLeft, false);
            g.setColour (col::cAcc); g.drawText (rows[i][1], c, Justification::centredRight, false);
        }
    }
    void tick()
    {
        if (! isShowing()) return;   // pause drawing while hidden; audio keeps running
        const auto& lv = proc.live; const double now = Time::getMillisecondCounterHiRes();
        auto db = [] (float v) { return 20.0f * std::log10 (v + 1e-9f); };
        const float ol = db (lv.outL.load()), orr = db (lv.outR.load()), i = jmax (db (lv.inL.load()), db (lv.inR.load())), o = jmax (ol, orr);
        mAl += (ol - mAl) * (ol > mAl ? 0.85f : 0.23f); mAr += (orr - mAr) * (orr > mAr ? 0.85f : 0.23f);
        if (ol > mPl || now - tPl > 2000) { mPl = ol; tPl = now; } if (orr > mPr || now - tPr > 2000) { mPr = orr; tPr = now; }
        if (i > mIn || now - tIn > 2000) { mIn = i; tIn = now; } if (o > mOut || now - tOut > 2000) { mOut = o; tOut = now; }
        mVu += (db (lv.rms.load()) - mVu) * 0.33f; mGr = lv.gr.load(); mEg = lv.eg.load(); mDg = lv.dgr.load();
        if (const float hw = f ("hwr"); hw != lastHw) { lastHw = hw; for (auto* k : knobs) if (k->hwRange) k->repaint(); }
        if (lookShown != proc.look) applyLook();
        if (faceWant > 0 && (! faceFit.isValid() || faceFit.getWidth() != faceWant)) { faceFit = shrink (face, faceWant); repaint(); }
        display.tick();
        for (auto r : { lay.cvGR, lay.cvVU, lay.cvM, lay.ro, lay.gTot, lay.settleB, lay.settleT, lay.hpsB, lay.lpsB, lay.relC0, lay.relC1, lay.relC2 }) if (r.w > 0) repaint (ri (r).expanded (80, 4));
        if (proc.presetName != shownName) { shownName = proc.presetName; repaint (ri (lay.pName)); }
    }
    void mouseDoubleClick (const MouseEvent& e) override { if (e.x < kCheek || e.x > lay.W - kCheek) owner.resetZoom(); }
    bool keyPressed (const KeyPress& k) override
    {
        const auto c = k.getTextCharacter(); if (c >= '1' && c <= '6') { pickView (c - '1'); return true; }
        if (c == 'b' || c == 'B') { if (auto* p = proc.apvts.getParameter ("power")) p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f); return true; }
        return false;
    }

    // ---- presets ----
    struct Item { bool user; int index; String name; };
    std::vector<Item> allPresets() const
    {
        std::vector<Item> v; for (int i = 0; i < (int) proc.factory.size(); ++i) v.push_back ({ false, i, proc.factory[(size_t) i].name });
        for (auto& n : proc.userPresetNames()) v.push_back ({ true, -1, n }); return v;
    }
    void load (const Item& it) { if (it.user) proc.loadUser (it.name); else proc.loadFactory (it.index); repaint(); }
    // The faceplate picture is twice the design size. Shrinking it with a plain resampler drops one pixel lines (minus signs), so it is
    // averaged down once to the exact window size (every source pixel counts), whenever the size or the look changes.
    static Image shrink (const Image& src, int w)
    {
        const int sw = src.getWidth(), sh = src.getHeight(), h = jmax (1, roundToInt ((double) w * sh / sw)); if (w >= sw) return src;
        Image out (Image::RGB, w, h, false); Image s2 = src.convertedToFormat (Image::RGB); const Image::BitmapData a (s2, Image::BitmapData::readOnly); Image::BitmapData b (out, Image::BitmapData::writeOnly);
        std::vector<float> acc ((size_t) w * 3), row ((size_t) w * 3); const double kx = (double) sw / w, ky = (double) sh / h;
        auto rowAt = [&] (int y) { const uint8* p = a.getLinePointer (y); for (int x = 0; x < w; ++x) { const double x0 = x * kx, x1 = x0 + kx; float c[3] = { 0, 0, 0 };
            for (int i = (int) x0; i < sw && i < x1; ++i) { const float q = (float) (jmin (x1, i + 1.0) - jmax (x0, (double) i)); const uint8* t = p + i * a.pixelStride; for (int k = 0; k < 3; ++k) c[k] += q * (float) t[k]; }
            for (int k = 0; k < 3; ++k) row[(size_t) (x * 3 + k)] = c[k] / (float) kx; } };
        int have = -1;
        for (int y = 0; y < h; ++y)
        {
            const double y0 = y * ky, y1 = y0 + ky; std::fill (acc.begin(), acc.end(), 0.0f);
            for (int i = (int) y0; i < sh && i < y1; ++i) { if (i != have) { rowAt (i); have = i; } const float q = (float) ((jmin (y1, i + 1.0) - jmax (y0, (double) i)) / ky); for (size_t k = 0; k < acc.size(); ++k) acc[k] += q * row[k]; }
            uint8* o = b.getLinePointer (y); for (int x = 0; x < w; ++x) for (int k = 0; k < 3; ++k) o[x * b.pixelStride + k] = (uint8) jlimit (0, 255, roundToInt (acc[(size_t) (x * 3 + k)]));
        }
        return out;
    }
    void applyLook()
    {
        lookShown = proc.look; col::use (proc.look); laf.refresh();
        static const char* const nm[3][5] = { { "faceplate_png", "faceplatel_png", "faceplatexl_png", "faceplateh1_png", "faceplateh2_png" }, { "faceplatenavy_png", "faceplatenavyl_png", "faceplatenavyxl_png", "faceplatenavyh1_png", "faceplatenavyh2_png" }, { "faceplatesoda_png", "faceplatesodal_png", "faceplatesodaxl_png", "faceplatesodah1_png", "faceplatesodah2_png" } };
        int bytes = 0; const char* data = BinaryData::getNamedResource (nm[jlimit (0, 2, lookShown)][lay.ts], bytes); face = ImageCache::getFromMemory (data, bytes);
        faceFit = {}; if (faceWant > 0) faceFit = shrink (face, faceWant);
        display.lookChanged(); sendLookAndFeelChange(); repaint();
    }
    void step (int d)
    {
        auto v = allPresets(); if (v.empty()) return; int cur = 0;
        for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i].name == proc.presetName && v[(size_t) i].user == (proc.currentFactory < 0)) cur = i;
        load (v[(size_t) ((cur + d + (int) v.size()) % (int) v.size())]);
    }
    void presetMenu()
    {
        PopupMenu m; auto v = allPresets(); m.addSectionHeader ("Factory"); int id = 1;
        for (auto& it : v) { if (it.user && id == (int) proc.factory.size() + 1) m.addSectionHeader ("Yours"); m.addItem (id++, it.name, true, it.name == proc.presetName); }
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (hits[2]).withParentComponent (this), [this, v] (int r) { if (r > 0 && r <= (int) v.size()) load (v[(size_t) r - 1]); });
    }
    // ---- cards: drawn inside the plugin window, never a window of their own ----
    Sheet& card (const String& title) { const int id = ++sheetId; const SafePointer<Content> sp (this); sheet = std::make_unique<Sheet> (title, [sp, id] { MessageManager::callAsync ([sp, id] { if (sp && sp->sheetId == id) { sp->sheet.reset(); sp->grabKeyboardFocus(); } }); }); return *sheet; }   // a card only closes itself, never the next one
    void show() { const float k = laf.big (1, 1.12f, 1.25f); addAndMakeVisible (*sheet); sheet->setTransform (AffineTransform::scale (k)); sheet->setBounds (0, 0, (int) std::ceil ((float) getWidth() / k), (int) std::ceil ((float) getHeight() / k)); sheet->build(); }
    void ask (const String& title, const String& msg, const String& def, std::function<void (String)> done)
    { const SafePointer<Content> sp (this); auto& c = card (title); c.text (msg); c.edit (def); c.button ("Cancel", {}); c.button ("OK", [this, sp, done] { const String s = sheet->editText(); if (s.isNotEmpty()) MessageManager::callAsync ([done, s, sp] { if (sp) done (s); }); }, true); show(); }
    void info (const String& title, const String& msg) { auto& c = card (title); c.text (msg); c.button ("Close", {}, true); show(); }
    void savePreset()
    {
        const bool isFactory = proc.currentFactory >= 0;
        ask ("Save preset", "Name for your preset:", isFactory ? "My " + proc.presetName : proc.presetName, [this] (String n)
        {
            if (proc.userPresetNames().contains (n))
            {
                auto& c = card ("Preset exists"); c.text ("\"" + n + "\" already exists."); c.button ("Cancel", {});
                c.button ("Save as new", [this, n] { int k = 2; while (proc.userPresetNames().contains (n + " " + String (k))) ++k; proc.saveUser (n + " " + String (k)); repaint(); });
                c.button ("Overwrite", [this, n] { proc.saveUser (n); repaint(); }, true); show();
            }
            else { if (! proc.saveUser (n)) info ("Save", "Could not write the preset file."); repaint(); }
        });
    }
    void moreMenu()
    {
        const bool user = proc.currentFactory < 0 && proc.userPresetNames().contains (proc.presetName);
        PopupMenu m; m.addItem (1, "Rename", user); m.addItem (2, "Delete", user); m.addSeparator(); m.addItem (3, "Export preset..."); m.addItem (4, "Import preset..."); m.addSeparator(); m.addItem (5, "Init (clean start)");
        m.addItem (6, "Open the preset folder");
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (hits[4]).withParentComponent (this), [this] (int r)
        {
            if (r == 1) ask ("Rename", "New name:", proc.presetName, [this] (String n) { const String old = proc.presetName; if (proc.saveUser (n)) proc.deleteUser (old); repaint(); });
            else if (r == 2) { auto& c = card ("Delete"); c.text ("Delete \"" + proc.presetName + "\"?"); c.button ("Cancel", {}); c.button ("Delete", [this] { proc.deleteUser (proc.presetName); proc.loadFactory (0); repaint(); }, true); show(); }
            else if (r == 3) { chooser = std::make_unique<FileChooser> ("Export preset", File::getSpecialLocation (File::userDocumentsDirectory).getChildFile (File::createLegalFileName (proc.presetName) + ".pvcpreset"), "*.pvcpreset");
                chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { if (c.getResult() != File()) proc.exportTo (c.getResult().withFileExtension ("pvcpreset")); }); }
            else if (r == 4) { chooser = std::make_unique<FileChooser> ("Import preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.pvcpreset");
                chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& c) { if (c.getResult() != File() && ! proc.importFrom (c.getResult())) info ("Import", "That file is not a Purrr Voice Channel preset."); repaint(); }); }
            else if (r == 5) { proc.loadFactory (0); repaint(); }
            else if (r == 6) { PurrVoiceProcessor::presetDir().createDirectory(); PurrVoiceProcessor::presetDir().startAsProcess(); }
        });
    }
    void guide()
    {
        auto& c = card ("Quick guide");
        c.head ("Signal path"); c.text ("Input, preamp (gain, tube, low cut, invert), high pass and low pass, the EQ (if set to pre), the expander or gate, the compressor, Lift, the de-esser, the EQ (if set to post) and the output level.");
        c.head ("Start here"); c.text ("Pick a preset, raise Gain to push the tube, then shape it: Voicing is the tube's own tone (above 100 % also air, sparkle and width), Colour goes from warm to nasty, Variation sets how different the tubes are. Level match keeps the loudness steady, so you compare tone and not volume.");
        c.head ("Views"); c.text ("EQ: drag the four dots, wheel for Q. Dynamics: drag the threshold, the ratio end and the expander or gate dot. Tube, GR history, Signal flow and Recall notes show the rest. Keys 1 to 6 switch the view, B toggles Power.");
        c.head ("Expander and gate"); c.text ("They only turn the sound down while it is quieter than the threshold. Raise the threshold until the Exp./gate light and the GR numbers move.");
        c.head ("Lift"); c.text ("OTT style: turns up whatever is quiet compared with the rest of the sound, in three bands. 20 to 40 % adds detail and tail, more gives the big pumped sound. The Dynamics view shows how much each band goes up.");
        c.head ("Knobs and window"); c.text ("Drag up or down (Shift is fine), wheel, arrow keys, double-click resets. Drag any edge or corner of the window; double-click a wood side for 100 %. Text too small? Settings has four text sizes; Huge shows two panels at a time.");
        c.button ("Close", {}, true); show();
    }
    void settings()
    {
        auto& c = card ("Settings");
        c.choice ("Info bubbles after 1 s of hovering", { "Off", "On" }, proc.bubbles ? 1 : 0, [this] (int i) { proc.bubbles = i == 1; proc.saveSettings(); });
        c.choice ("Eco mode (fewer screen updates, less CPU; audio is not affected)", { "Off", "On" }, proc.eco ? 1 : 0, [this] (int i) { proc.eco = i == 1; proc.saveSettings(); owner.startTimerHz (proc.eco ? 12 : 30); });
        c.choice ("Look (colour theme)", { "PurrOne", "Neon Navy", "Purple Soda Pop" }, proc.look, [this] (int i) { proc.look = i; proc.saveSettings(); applyLook(); if (sheet) sheet->refresh(); });
        c.choice ("Text size (Huge shows two panels at a time)", { "Normal", "Large", "Extra large", "Huge" }, proc.text, [this] (int i) { proc.text = i; proc.saveSettings(); reopen = 2; });   // the editor swaps the layout on its next tick
        const int ps[] = { 70, 85, 100, 115, 130 }; int cur = -1; for (int i = 0; i < 5; ++i) if (std::abs ((float) owner.getWidth() / (float) owner.defaultWidth() * 100 - (float) ps[i]) < 1.5f) cur = i;
        c.choice ("Window size", { "70 %", "85 %", "100 %", "115 %", "130 %" }, cur, [this] (int i) { const int w = owner.defaultWidth() * std::array<int, 5> { 70, 85, 100, 115, 130 }[(size_t) i] / 100; owner.setSize (w, owner.heightFor (w)); });
        c.text ("Drawing stops by itself while the window is hidden. Audio and automation keep running."); c.button ("Close", {}, true); show();
    }
    void about()
    {
        auto& c = card ("About & Support"); const auto gh = [] { URL ("https://github.com/SpeakingColors/purrrvoicechannel").launchInDefaultBrowser(); };
        c.text (String ("Purrr Voice Channel v") + JucePlugin_VersionString + " by Studio 87, AGPL-3.0-or-later. Free and open source. It collects nothing and makes no network calls; the buttons below only open a page in your browser when you click them.");
        c.text ("A tube channel strip for voices and instruments, made as a software companion to a hardware channel strip. All voicing is our own; nothing is measured from any real tube or unit.");
        c.head ("Your presets live in"); c.text (PurrVoiceProcessor::presetDir().getFullPathName());
        c.head ("Support"); c.text ("If it helps your music, a coffee on Ko-fi keeps new plugins coming.");
        c.button ("Support on Ko-fi", [] { URL ("https://ko-fi.com/studio87").launchInDefaultBrowser(); });
        c.text ("Open Studio 87 Gear Updater checks this plugin for updates. Nothing is sent anywhere. If it is not installed, the GitHub page opens instead. Open on GitHub opens this plugin's home page in your browser.");
        const SafePointer<Content> sp (this);
        c.button ("Open Studio 87 Gear Updater", [gh, sp]
        {
            if (URL ("studio87://open?product=purrrvoicechannel").launchInDefaultBrowser()) return;
            gh();   // nothing handles studio87://: the GitHub page opens instead, and a one-line note says so
            MessageManager::callAsync ([sp] { if (sp) sp->info ("Studio 87 Gear Updater", "Gear Updater not found, opened the GitHub page instead. Get Studio 87 Gear Updater from github.com/SpeakingColors/gearupdater/releases"); });
        });
        c.button ("Open on GitHub", gh); c.button ("Close", {}, true); show();
    }

    const L::Lay& lay; int reopen = 0;   // reopen: the Settings card comes back after a text size change
    PurrVoiceEditor& owner; PurrVoiceProcessor& proc; LaF laf; Image face, faceFit; int faceWant = 0; Image woodL, woodR; static constexpr int kCheek = 30; Display display;
    OwnedArray<KnobW> knobs; OwnedArray<LedW> leds; OwnedArray<SwitchW> sws; OwnedArray<HitButton> hits; ComboBox tubeBox; std::unique_ptr<ComboBoxParameterAttachment> tubeAttach;
    std::unique_ptr<FileChooser> chooser; int view = 0; String shownName;
    std::unique_ptr<Sheet> sheet; int sheetId = 0; float lastHw = -1; int lookShown = -1;
    float mAl = -90, mAr = -90, mPl = -90, mPr = -90, mIn = -90, mOut = -90, mVu = -90, mGr = 0, mEg = 0, mDg = 0; double tPl = 0, tPr = 0, tIn = 0, tOut = 0;
};

//==============================================================================
PurrVoiceEditor::PurrVoiceEditor (PurrVoiceProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    makeContent();
    if (const char* v = std::getenv ("PVC_VIEW")) content->setView (jlimit (0, 5, std::atoi (v)));   // test hook for screenshots
    if (const char* v = std::getenv ("PVC_CARD")) { const int k = std::atoi (v); MessageManager::callAsync ([sp = SafePointer<PurrVoiceEditor> (this), k] { if (sp) { auto& c = *sp->content; k == 1 ? c.guide() : k == 2 ? c.settings() : k == 3 ? c.about() : k == 4 ? c.savePreset() : k == 5 ? c.presetMenu() : c.tubeBox.showPopup(); } }); }
    setConstrainer (&constrainer);
    border = std::make_unique<ResizableBorderComponent> (this, &constrainer); border->setBorderThickness (BorderSize<int> (6)); addAndMakeVisible (*border);   // every side and corner
    corner = std::make_unique<ResizableCornerComponent> (this, &constrainer); addAndMakeVisible (*corner);
    setResizable (true, false);
    const int w = jlimit (900, 2800, proc.editorWidth > 0 ? proc.editorWidth : kDefaultW) * defaultWidth() / kDefaultW;
    setSize (w, heightFor (w));
    startTimerHz (proc.eco ? 12 : 30);
}
PurrVoiceEditor::~PurrVoiceEditor() { stopTimer(); tips.setLookAndFeel (nullptr); }
void PurrVoiceEditor::resetZoom() { setSize (defaultWidth(), heightFor (defaultWidth())); }
int PurrVoiceEditor::defaultWidth() const { return content != nullptr && content->lay.ts >= 3 ? kDefaultWHuge : kDefaultW; }   // 100 %
int PurrVoiceEditor::layoutIndex() const { const int t = jlimit (0, 3, proc.text.load()); return t == 3 ? 3 + page : t; }
int PurrVoiceEditor::heightFor (int w) const { return (int) std::lround (w * (double) content->lay.H / content->lay.W); }
// builds the window for the chosen text size: each size has its own layout and height; the zoom stays. Huge has two pages, each a layout
void PurrVoiceEditor::makeContent()
{
    const int oldDef = defaultWidth(), view = content ? content->view : 0, card = content ? content->reopen : 0;
    tips.hideTip(); tips.setLookAndFeel (nullptr); content.reset();
    content = std::make_unique<Content> (*this, proc, L::lays[layoutIndex()]); addAndMakeVisible (*content, 0); tips.setLookAndFeel (&content->laf); content->setView (view);
    const double k = (double) content->lay.H / content->lay.W; constrainer.setFixedAspectRatio (1.0 / k); const int lo = 900 * defaultWidth() / kDefaultW, hi = 2800 * defaultWidth() / kDefaultW; constrainer.setSizeLimits (lo, (int) (lo * k), hi, (int) (hi * k));
    if (getWidth() > 0) { const int w = roundToInt ((double) getWidth() * defaultWidth() / oldDef), h = heightFor (w); if (w != getWidth() || h != getHeight()) setSize (w, h); else resized(); }
    if (card == 2) content->settings();
}
void PurrVoiceEditor::resized()
{
    const float s = (float) getWidth() / (float) content->lay.W;
    content->setTransform (AffineTransform::scale (s)); content->setBounds (0, 0, content->lay.W, content->lay.H);
    if (border) { border->setBounds (getLocalBounds()); border->toFront (false); }
    if (corner) { corner->setBounds (getWidth() - 18, getHeight() - 18, 18, 18); corner->toFront (false); }
    proc.editorWidth = roundToInt ((double) getWidth() * kDefaultW / defaultWidth());   // kept as the zoom, so it fits every text size
}
void PurrVoiceEditor::timerCallback() { if (content->lay.ts != layoutIndex()) makeContent(); content->tick(); }
