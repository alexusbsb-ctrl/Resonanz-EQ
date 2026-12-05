#include "PluginEditor.h"

namespace col
{
    const juce::Colour bg (0xff0d0f14), panel (0xff161a22), grid (0xff232936), text (0xffc9d1e0), accent (0xff5ee6c8);
    const juce::Colour band[] = { juce::Colour (0xffff6b6b), juce::Colour (0xffffa94d), juce::Colour (0xffffd43b),
                                  juce::Colour (0xff69db7c), juce::Colour (0xff4dabf7), juce::Colour (0xffb197fc) };
}
static constexpr float minDb = -24.0f, maxDb = 24.0f;

ModernLookAndFeel::ModernLookAndFeel()
{
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::ComboBox::backgroundColourId, col::grid);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::ToggleButton::tickColourId, col::accent);
    setColour (juce::ToggleButton::textColourId, col::text);
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void ModernLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) / 2.0f, cx = r.getCentreX(), cy = r.getCentreY();
    const float ang = a0 + pos * (a1 - a0);
    auto c = s.findColour (juce::Slider::rotarySliderFillColourId);
    juce::Path track; track.addCentredArc (cx, cy, rad, rad, 0, a0, a1, true);
    g.setColour (col::grid); g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path val; val.addCentredArc (cx, cy, rad, rad, 0, a0, ang, true);
    g.setColour (c); g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::panel.brighter (0.15f)); g.fillEllipse (cx - rad * 0.7f, cy - rad * 0.7f, rad * 1.4f, rad * 1.4f);
    g.setColour (c.withAlpha (0.9f));
    g.drawLine (cx + std::sin (ang) * rad * 0.25f, cy - std::cos (ang) * rad * 0.25f,
                cx + std::sin (ang) * rad * 0.62f, cy - std::cos (ang) * rad * 0.62f, 2.5f);
}

// ---------------- Response curve ----------------
float ResponseCurve::xForFreq (float f) const { return (float) getWidth() * std::log (f / 20.0f) / std::log (1000.0f); }
float ResponseCurve::freqForX (float x) const { return 20.0f * std::pow (1000.0f, x / (float) getWidth()); }
float ResponseCurve::yForDb (float db) const { return juce::jmap (db, maxDb, minDb, 10.0f, (float) getHeight() - 10.0f); }
float ResponseCurve::dbForY (float y) const { return juce::jmap (y, 10.0f, (float) getHeight() - 10.0f, maxDb, minDb); }

void ResponseCurve::setParam (const juce::String& id, float v)
{
    if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void ResponseCurve::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (col::panel); g.fillRoundedRectangle (b, 10.0f);
    g.setFont (11.0f);
    for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
    {
        g.setColour (col::grid); g.drawVerticalLine ((int) xForFreq (f), 0, b.getBottom());
        g.setColour (col::text.withAlpha (0.4f));
        g.drawText (f >= 1000 ? juce::String (f / 1000, 0) + "k" : juce::String (f, 0), (int) xForFreq (f) + 3, getHeight() - 16, 40, 14, juce::Justification::left);
    }
    for (float db = minDb + 6; db < maxDb; db += 6)
    {
        g.setColour (db == 0 ? col::grid.brighter (0.4f) : col::grid); g.drawHorizontalLine ((int) yForDb (db), 0, b.getRight());
        g.setColour (col::text.withAlpha (0.4f)); g.drawText (juce::String ((int) db), 4, (int) yForDb (db) - 13, 30, 12, juce::Justification::left);
    }

    rz::BandParams bp[ResonanzAudioProcessor::numBands];
    for (int i = 0; i < ResonanzAudioProcessor::numBands; ++i) bp[i] = proc.getBand (i);

    juce::Path total; const int W = getWidth();
    for (int x = 0; x < W; ++x)
    {
        const double f = freqForX ((float) x);
        double db = 0; for (auto& p : bp) db += rz::PhysicalBand::magnitudeDb (p, f);
        const float y = yForDb ((float) juce::jlimit (-30.0, 30.0, db));
        x == 0 ? total.startNewSubPath (0, y) : total.lineTo ((float) x, y);
    }
    juce::Path fill (total); fill.lineTo ((float) W, yForDb (0)); fill.lineTo (0, yForDb (0)); fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.25f), 0, 0, col::accent.withAlpha (0.02f), 0, (float) getHeight(), false));
    g.fillPath (fill);
    g.setColour (col::accent.withAlpha (0.25f)); g.strokePath (total, juce::PathStrokeType (7.0f));
    g.setColour (col::accent); g.strokePath (total, juce::PathStrokeType (2.2f));

    for (int i = 0; i < ResonanzAudioProcessor::numBands; ++i)
    {
        const bool gainType = bp[i].type == rz::BandType::Bell || bp[i].type == rz::BandType::LowShelf || bp[i].type == rz::BandType::HighShelf;
        const float x = xForFreq (bp[i].freq), y = yForDb (gainType ? bp[i].gainDb : 0.0f);
        auto c = col::band[i].withAlpha (bp[i].on ? 1.0f : 0.3f);
        if (i == selected) { g.setColour (c.withAlpha (0.25f)); g.fillEllipse (x - 14, y - 14, 28, 28); }
        g.setColour (c); g.fillEllipse (x - 7, y - 7, 14, 14);
        g.setColour (col::bg); g.setFont (10.0f); g.drawText (juce::String (i + 1), (int) x - 7, (int) y - 7, 14, 14, juce::Justification::centred);
    }
}

void ResponseCurve::mouseDown (const juce::MouseEvent& e)
{
    selected = -1; float best = 18.0f;
    for (int i = 0; i < ResonanzAudioProcessor::numBands; ++i)
    {
        auto p = proc.getBand (i);
        const float d = e.position.getDistanceFrom ({ xForFreq (p.freq), yForDb (p.type == rz::BandType::LowCut || p.type == rz::BandType::HighCut ? 0.0f : p.gainDb) });
        if (d < best) { best = d; selected = i; }
    }
    if (selected >= 0)
        for (auto* n : { "freq", "gain" }) if (auto* p = proc.apvts.getParameter (ResonanzAudioProcessor::pid (selected, n))) p->beginChangeGesture();
}

void ResponseCurve::mouseDrag (const juce::MouseEvent& e)
{
    if (selected < 0) return;
    setParam (ResonanzAudioProcessor::pid (selected, "freq"), juce::jlimit (20.0f, 20000.0f, freqForX (e.position.x)));
    setParam (ResonanzAudioProcessor::pid (selected, "gain"), juce::jlimit (minDb, maxDb, dbForY (e.position.y)));
}

void ResponseCurve::mouseUp (const juce::MouseEvent&)
{
    if (selected >= 0)
        for (auto* n : { "freq", "gain" }) if (auto* p = proc.apvts.getParameter (ResonanzAudioProcessor::pid (selected, n))) p->endChangeGesture();
}

void ResponseCurve::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (selected < 0) return;
    const auto q = proc.getBand (selected).q;
    setParam (ResonanzAudioProcessor::pid (selected, "q"), juce::jlimit (0.1f, 18.0f, q * std::pow (1.15f, w.deltaY * 4.0f)));
}

// ---------------- Editor ----------------
juce::Slider* ResonanzAudioProcessorEditor::knob (const juce::String& id, const juce::String& label)
{
    auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
    s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    s->setColour (juce::Slider::rotarySliderFillColourId, col::accent);
    s->setName (label);
    addAndMakeVisible (s);
    sAtt.push_back (std::make_unique<SA> (proc.apvts, id, *s));
    auto* l = labels.add (new juce::Label ({}, label));
    l->setJustificationType (juce::Justification::centred); l->setFont (juce::FontOptions (11.0f));
    l->attachToComponent (s, false);
    addAndMakeVisible (l);
    return s;
}

ResonanzAudioProcessorEditor::ResonanzAudioProcessorEditor (ResonanzAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), curve (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (curve);
    const juce::StringArray types { "Low Cut", "Low Shelf", "Bell", "High Shelf", "High Cut" };
    for (int b = 0; b < ResonanzAudioProcessor::numBands; ++b)
    {
        auto* t = toggles.add (new juce::ToggleButton ("Band " + juce::String (b + 1)));
        t->setColour (juce::ToggleButton::tickColourId, col::band[b]);
        addAndMakeVisible (t); bAtt.push_back (std::make_unique<BA> (p.apvts, ResonanzAudioProcessor::pid (b, "on"), *t));
        auto* c = combos.add (new juce::ComboBox()); c->addItemList (types, 1);
        addAndMakeVisible (c); cAtt.push_back (std::make_unique<CA> (p.apvts, ResonanzAudioProcessor::pid (b, "type"), *c));
        using P = std::pair<const char*, const char*>;
        for (auto [id, name] : { P { "freq", "FREQ" }, P { "gain", "GAIN" }, P { "q", "Q" } })
            knob (ResonanzAudioProcessor::pid (b, id), name)->setColour (juce::Slider::rotarySliderFillColourId, col::band[b]);
    }
    using P2 = std::pair<const char*, const char*>;
    for (auto [id, name] : { P2 { "input", "INPUT" }, P2 { "character", "CHARACTER" }, P2 { "output", "OUTPUT" }, P2 { "ceiling", "CEILING" } })
        knob (id, name);
    auto* clip = toggles.add (new juce::ToggleButton ("Soft Clip"));
    addAndMakeVisible (clip); bAtt.push_back (std::make_unique<BA> (p.apvts, "clip", *clip));

    for (int i = 0; i < p.getNumPrograms(); ++i) presetBox.addItem (p.getProgramName (i), i + 1);
    presetBox.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] { if (const int id = presetBox.getSelectedId(); id > 0) proc.setCurrentProgram (id - 1); };
    addAndMakeVisible (presetBox);

    setResizable (true, true);
    setResizeLimits (900, 600, 1800, 1200);
    setSize (1100, 680);
    startTimerHz (24);
}

ResonanzAudioProcessorEditor::~ResonanzAudioProcessorEditor() { setLookAndFeel (nullptr); }

void ResonanzAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (col::bg.brighter (0.06f), 0, 0, col::bg, 0, (float) getHeight(), false));
    g.fillAll();
    g.setColour (col::text); g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("RESONANZ", 20, 10, 140, 30, juce::Justification::left);
    g.setColour (col::accent); g.drawText ("EQ", 140, 10, 50, 30, juce::Justification::left);
    g.setColour (col::text.withAlpha (0.45f)); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Physical-Modeling Multiband Equalizer", 190, 10, 300, 30, juce::Justification::left);

    // meters
    auto m = meterArea.toFloat();
    g.setColour (col::panel); g.fillRoundedRectangle (m, 6.0f);
    const float peak = juce::jlimit (0.0f, 1.0f, juce::jmap (proc.outPeakDb.load(), -60.0f, 0.0f, 0.0f, 1.0f));
    const float gr = juce::jlimit (0.0f, 1.0f, proc.grDb.load() / 12.0f);
    auto half = m.reduced (6, 22); auto outBar = half.removeFromLeft (half.getWidth() / 2 - 3); half.removeFromLeft (6);
    g.setColour (col::grid); g.fillRoundedRectangle (outBar, 3); g.fillRoundedRectangle (half, 3);
    g.setColour (col::accent); g.fillRoundedRectangle (outBar.withTop (outBar.getBottom() - outBar.getHeight() * peak), 3);
    g.setColour (juce::Colour (0xffff6b6b)); g.fillRoundedRectangle (half.withHeight (half.getHeight() * gr), 3);
    g.setColour (col::text.withAlpha (0.6f)); g.setFont (10.0f);
    g.drawText ("OUT", (int) outBar.getX(), (int) m.getY() + 4, (int) outBar.getWidth(), 14, juce::Justification::centred);
    g.drawText ("GR", (int) half.getX(), (int) m.getY() + 4, (int) half.getWidth(), 14, juce::Justification::centred);
}

void ResonanzAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (16);
    presetBox.setBounds (r.getRight() - 220, r.getY() + 4, 220, 24);
    r.removeFromTop (34);
    auto bottom = r.removeFromBottom (210);
    meterArea = r.removeFromRight (60); r.removeFromRight (10);
    curve.setBounds (r.reduced (0, 4));

    auto master = bottom.removeFromRight (240);
    const int bw = bottom.getWidth() / ResonanzAudioProcessor::numBands;
    for (int b = 0; b < ResonanzAudioProcessor::numBands; ++b)
    {
        auto col = bottom.removeFromLeft (bw).reduced (4, 6);
        toggles[b]->setBounds (col.removeFromTop (22));
        combos[b]->setBounds (col.removeFromTop (22)); col.removeFromTop (18);
        auto top = col.removeFromTop (col.getHeight() / 2);
        sliders[b * 3]->setBounds (top.removeFromLeft (top.getWidth() / 2));
        sliders[b * 3 + 1]->setBounds (top);
        col.removeFromTop (14);
        sliders[b * 3 + 2]->setBounds (col.withSizeKeepingCentre (col.getWidth() / 2, col.getHeight()));
    }
    const int base = ResonanzAudioProcessor::numBands * 3;
    master.removeFromTop (18);
    auto row1 = master.removeFromTop (85), row2 = master.removeFromTop (85);
    sliders[base]->setBounds (row1.removeFromLeft (120)); sliders[base + 1]->setBounds (row1);
    row2.removeFromTop (14);
    sliders[base + 2]->setBounds (row2.removeFromLeft (120)); sliders[base + 3]->setBounds (row2);
    toggles[ResonanzAudioProcessor::numBands]->setBounds (master.reduced (40, 0));
}
