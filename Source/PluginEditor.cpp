#include "PluginEditor.h"

namespace
{
    // lays `items` into a row of equal cells within `area`
    void row (juce::Rectangle<int> area, std::initializer_list<juce::Component*> items)
    {
        const int n = (int) items.size(); if (n == 0) return;
        const int w = area.getWidth() / n;
        for (auto* c : items) { auto cell = area.removeFromLeft (w); if (c) c->setBounds (cell); }
    }
}

CyberpsychosisEditor::CyberpsychosisEditor (CyberpsychosisProcessor& p)
    : AudioProcessorEditor (&p), proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    content.setSize (baseW, baseH);
    auto& s = proc.apvts;

    // ---------------- header
    content.addAndMakeVisible (presetBox);
    refreshPresetBox();
    presetBox.onChange = [this] { const int i = presetBox.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) { proc.loadPreset (i); triggerGlitch(); } };
    prevBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.loadPreset ((proc.getCurrentProgram() + n - 1) % n); triggerGlitch(); };
    nextBtn.onClick = [this] { const int n = proc.getNumPrograms(); proc.loadPreset ((proc.getCurrentProgram() + 1) % n); triggerGlitch(); };
    glitchBtn.onClick = [this] { proc.randomize(); triggerGlitch(); };
    glitchBtn.getProperties().set ("accent2", true);
    themeBtn.setClickingTogglesState (true);
    themeBtn.onClick = [this] { if (auto* t = proc.apvts.getParameter (P::theme)) t->setValueNotifyingHost (themeBtn.getToggleState() ? 1.f : 0.f); };
    panicBtn.getProperties().set ("danger", true);
    panicBtn.onClick = [this]
    {
        if (auto* cp = proc.apvts.getParameter (P::clipPlay)) cp->setValueNotifyingHost (0.f);
        if (auto* sl = proc.apvts.getParameter (P::seqLatch)) sl->setValueNotifyingHost (0.f); // stops a latched sequence
        for (int ch = 1; ch <= 16; ++ch) proc.keyboardState.allNotesOff (ch);
    };
    for (auto* b : { &prevBtn, &nextBtn, &glitchBtn, &themeBtn, &panicBtn }) content.addAndMakeVisible (b);
    masterKnob = std::make_unique<Knob> (s, P::masterGain, "MASTER");
    content.addAndMakeVisible (*masterKnob);
    infoLabel.setJustificationType (juce::Justification::centredRight);
    infoLabel.setFont (Theme::mono (10.f, true));
    content.addAndMakeVisible (infoLabel);

    // ---------------- panels
    auto mkPanel = [&] (std::unique_ptr<Panel>& ptr, const char* title, bool alt = false) { ptr = std::make_unique<Panel> (lnf, title, alt); content.addAndMakeVisible (*ptr); return ptr.get(); };
    auto* oscA = mkPanel (oscAPanel, "OSC A");
    auto* oscB = mkPanel (oscBPanel, "OSC B");
    auto* mix = mkPanel (mixPanel, "SUB // NOISE // MOD");
    auto* filt = mkPanel (filterPanel, "FILTER  //  DRAG THE CURVE");
    auto* fenv = mkPanel (fenvPanel, "FILTER ENV");
    auto* aenv = mkPanel (aenvPanel, "AMP ENV");
    auto* lfo1 = mkPanel (lfo1Panel, "LFO 1");
    auto* lfo2 = mkPanel (lfo2Panel, "LFO 2");
    auto* chaosP = mkPanel (chaosPanel, "CHAOS", true);
    auto* voice = mkPanel (voicePanel, "VOICE");
    auto* fx = mkPanel (fxPanel, "FX CHAIN  //  DIST > CRUSH > CHORUS > DELAY > REVERB > PUMP", true);
    auto* seqP = mkPanel (seqPanel, "STEP SEQUENCER  //  THE NOTE YOU HOLD SETS THE KEY");
    auto* arpP = mkPanel (arpPanel, "ARPEGGIATOR  //  HOLD A CHORD");
    auto* midiP = mkPanel (midiPanel, "MIDI CLIPS  //  RIFFS . MELODIES . PADS", true);

    const int m = 10, gap = 8;
    int y = 74;
    // row 1
    {
        const int h = 236; int x = m;
        auto place = [&] (Panel* pnl, int w) { pnl->setBounds (x, y, w, h); x += w + gap; };
        place (oscA, 268); place (oscB, 268); place (mix, 160); place (filt, 440);
        y += h + gap;
    }
    // row 2
    {
        const int h = 172; int x = m;
        auto place = [&] (Panel* pnl, int w) { pnl->setBounds (x, y, w, h); x += w + gap; };
        place (fenv, 240); place (aenv, 240); place (lfo1, 210); place (lfo2, 210); place (chaosP, 90); place (voice, 130);
        y += h + gap;
    }
    fx->setBounds (m, y, baseW - 2 * m, 150); y += 150 + gap;
    seqP->setBounds (m, y, baseW - 2 * m, 186); y += 186 + gap;
    {
        const int h = 150; int x = m;
        arpP->setBounds (x, y, 500, h); x += 500 + gap;
        midiP->setBounds (x, y, 404, h); x += 404 + gap;
        scope = std::make_unique<Scope> (proc, lnf); content.addAndMakeVisible (*scope);
        scope->setBounds (x, y, baseW - m - x, h);
        y += h + gap;
    }
    content.addAndMakeVisible (keyboard);
    keyboard.setBounds (m, y, baseW - 2 * m, 56);
    keyboard.setAvailableRange (24, 108);
    keyboard.setKeyWidth (16.f);
    keyboard.setLowestVisibleKey (36);
    keyboard.setOctaveForMiddleC (4);

    // header widgets
    presetBox.setBounds (420, 20, 240, 26);
    prevBtn.setBounds (392, 20, 26, 26); nextBtn.setBounds (662, 20, 26, 26);
    glitchBtn.setBounds (700, 20, 70, 26);
    themeBtn.setBounds (778, 20, 90, 26);
    panicBtn.setBounds (876, 20, 60, 26);
    infoLabel.setBounds (940, 14, 150, 40);
    masterKnob->setBounds (1100, 0, 70, 62);

    // ---------------- OSC panels
    auto buildOsc = [&] (Panel& pnl, bool b)
    {
        auto c = pnl.content();
        auto top = c.removeFromTop (26);
        auto* wave = make<Choice> (pnl, s, b ? P::oscBWave : P::oscAWave);
        wave->setBounds (top.removeFromLeft (120));
        if (b) { auto* sync = make<Toggle> (pnl, s, P::oscBSync, "SYNC>A"); sync->setBounds (top.removeFromRight (84)); }
        const int rh = c.getHeight() / 2;
        using M = Knob::ModMode;
        row (c.removeFromTop (rh), { make<Knob> (pnl, s, b ? P::oscBOct : P::oscAOct, "OCT"), &make<Knob> (pnl, s, b ? P::oscBSemi : P::oscASemi, "SEMI")->setModulation (proc, 0, M::Add),
                                     make<Knob> (pnl, s, b ? P::oscBFine : P::oscAFine, "FINE"), &make<Knob> (pnl, s, b ? P::oscBLevel : P::oscALevel, "LEVEL")->setModulation (proc, 6, M::Multiply) });
        row (c, { make<Knob> (pnl, s, b ? P::oscBUnison : P::oscAUnison, "UNISON"), make<Knob> (pnl, s, b ? P::oscBDetune : P::oscADetune, "DETUNE"),
                  make<Knob> (pnl, s, b ? P::oscBSpread : P::oscASpread, "SPREAD"), &make<Knob> (pnl, s, b ? P::oscBShape : P::oscAShape, "SHAPE")->setModulation (proc, 3, M::Add) });
    };
    buildOsc (*oscA, false); buildOsc (*oscB, true);

    // ---------------- MIX
    {
        auto c = mix->content();
        auto top = c.removeFromTop (26);
        make<Choice> (*mix, s, P::subWave)->setBounds (top.removeFromLeft (c.getWidth() / 2 - 2));
        make<Choice> (*mix, s, P::subOct)->setBounds (top.removeFromRight (c.getWidth() / 2 - 2));
        const int rh = c.getHeight() / 2;
        using M = Knob::ModMode;
        row (c.removeFromTop (rh), { make<Knob> (*mix, s, P::subLevel, "SUB"), make<Knob> (*mix, s, P::noiseLevel, "NOISE"), &make<Knob> (*mix, s, P::fold, "FOLD", true)->setModulation (proc, 5, M::Add) });
        row (c, { &make<Knob> (*mix, s, P::fmAmount, "FM B>A", true)->setModulation (proc, 4, M::Add), make<Knob> (*mix, s, P::ringMod, "RING", true), make<Choice> (*mix, s, P::noiseColor, "NOISE") });
    }

    // ---------------- FILTER (interactive response display + knobs)
    {
        auto c = filt->content();
        auto* disp = make<FilterDisplay> (*filt, proc, lnf);
        disp->setBounds (c.removeFromTop (112));
        c.removeFromTop (4);
        auto typeArea = c.removeFromLeft (100);
        make<Choice> (*filt, s, P::filtType, "TYPE")->setBounds (typeArea.withSizeKeepingCentre (96, 40));
        using M = Knob::ModMode;
        row (c, { &make<Knob> (*filt, s, P::filtCutoff, "CUTOFF")->setModulation (proc, 1, M::Octaves), &make<Knob> (*filt, s, P::filtRes, "RESO")->setModulation (proc, 2, M::Add),
                  make<Knob> (*filt, s, P::filtDrive, "DRIVE", true), make<Knob> (*filt, s, P::filtEnv, "ENV AMT", true), make<Knob> (*filt, s, P::filtKey, "KEYTRK") });
    }

    // ---------------- ENVELOPES (draggable curve + knobs)
    auto buildEnv = [&] (Panel& pnl, const char* a, const char* d, const char* su, const char* r, bool alt)
    {
        auto c = pnl.content();
        auto* disp = make<EnvDisplay> (pnl, proc, lnf, a, d, su, r, alt);
        disp->setBounds (c.removeFromTop (78));
        c.removeFromTop (2);
        row (c, { make<Knob> (pnl, s, a, "ATK", alt), make<Knob> (pnl, s, d, "DEC", alt), make<Knob> (pnl, s, su, "SUS", alt), make<Knob> (pnl, s, r, "REL", alt) });
    };
    buildEnv (*fenv, P::fenvA, P::fenvD, P::fenvS, P::fenvR, true);
    buildEnv (*aenv, P::aenvA, P::aenvD, P::aenvS, P::aenvR, false);

    // ---------------- LFOs
    auto buildLfo = [&] (Panel& pnl, int n)
    {
        auto c = pnl.content();
        auto top = c.removeFromTop (26);
        const bool two = n == 2;
        make<Choice> (pnl, s, two ? P::lfo2Wave : P::lfo1Wave)->setBounds (top.removeFromLeft (68));
        top.removeFromLeft (3);
        make<Choice> (pnl, s, two ? P::lfo2Dest : P::lfo1Dest)->setBounds (top.removeFromLeft (78));
        make<Toggle> (pnl, s, two ? P::lfo2Sync : P::lfo1Sync, "SYNC")->setBounds (top.removeFromRight (44));
        c.removeFromTop (3);
        make<LfoDisplay> (pnl, proc, lnf, n - 1)->setBounds (c.removeFromTop (36));
        row (c, { make<Knob> (pnl, s, two ? P::lfo2Rate : P::lfo1Rate, "RATE"), make<Choice> (pnl, s, two ? P::lfo2Div : P::lfo1Div, "SYNC DIV"),
                  make<Knob> (pnl, s, two ? P::lfo2Amt : P::lfo1Amt, "AMOUNT", true) });
    };
    buildLfo (*lfo1, 1); buildLfo (*lfo2, 2);

    // ---------------- CHAOS
    {
        auto c = chaosP->content();
        auto* k = make<Knob> (*chaosP, s, P::chaos, "PSYCHOSIS", true);
        k->setBounds (c.withSizeKeepingCentre (c.getWidth(), 100));
    }

    // ---------------- VOICE
    {
        auto c = voice->content();
        auto top = c.removeFromTop (26);
        make<Choice> (*voice, s, P::voiceMode)->setBounds (top);
        meter = std::make_unique<Meter> (proc, lnf); voice->addAndMakeVisible (*meter);
        auto right = c.removeFromRight (30);
        meter->setBounds (right.reduced (2, 4));
        row (c, { make<Knob> (*voice, s, P::glide, "GLIDE"), make<Knob> (*voice, s, P::velSens, "VEL") });
    }

    // ---------------- FX
    {
        auto c = fx->content();
        auto section = [&] (int width, const char* name, std::function<void (juce::Rectangle<int>)> fill)
        {
            auto area = c.removeFromLeft (width);
            auto* lbl = new juce::Label ({}, name); widgets.add (lbl); fx->addAndMakeVisible (lbl);
            lbl->setJustificationType (juce::Justification::centredLeft); lbl->setFont (Theme::mono (9.5f, true));
            lbl->setBounds (area.removeFromTop (14));
            fill (area);
            c.removeFromLeft (6);
        };
        section (236, "DISTORTION", [&] (juce::Rectangle<int> a) {
            auto top = a.removeFromTop (26); make<Choice> (*fx, s, P::distMode)->setBounds (top.removeFromLeft (120));
            row (a, { make<Knob> (*fx, s, P::distDrive, "DRIVE", true), make<Knob> (*fx, s, P::distTone, "TONE"), make<Knob> (*fx, s, P::distMix, "MIX"), make<Knob> (*fx, s, P::distGate, "GATE", true) }); });
        section (166, "BITCRUSHER", [&] (juce::Rectangle<int> a) {
            a.removeFromTop (26);
            row (a, { make<Knob> (*fx, s, P::crushBits, "BITS"), make<Knob> (*fx, s, P::crushRate, "RATE"), make<Knob> (*fx, s, P::crushMix, "MIX") }); });
        section (166, "CHORUS", [&] (juce::Rectangle<int> a) {
            a.removeFromTop (26);
            row (a, { make<Knob> (*fx, s, P::chorusRate, "RATE"), make<Knob> (*fx, s, P::chorusDepth, "DEPTH"), make<Knob> (*fx, s, P::chorusMix, "MIX") }); });
        section (236, "DELAY", [&] (juce::Rectangle<int> a) {
            auto top = a.removeFromTop (26); make<Choice> (*fx, s, P::delayDiv)->setBounds (top.removeFromLeft (80));
            top.removeFromLeft (6); make<Toggle> (*fx, s, P::delayPing, "PING PONG")->setBounds (top.removeFromLeft (100));
            row (a, { make<Knob> (*fx, s, P::delayFb, "FEEDBK"), make<Knob> (*fx, s, P::delayMix, "MIX"), make<Knob> (*fx, s, P::delayTone, "TONE"), nullptr }); });
        section (166, "REVERB", [&] (juce::Rectangle<int> a) {
            a.removeFromTop (26);
            row (a, { make<Knob> (*fx, s, P::revSize, "SIZE"), make<Knob> (*fx, s, P::revDamp, "DAMP"), make<Knob> (*fx, s, P::revMix, "MIX") }); });
        section (134, "PUMP // SIDECHAIN", [&] (juce::Rectangle<int> a) {
            a.removeFromTop (26);
            row (a, { make<Knob> (*fx, s, P::pumpAmt, "PUMP", true), make<Choice> (*fx, s, P::pumpDiv, "RATE") }); });
    }

    // ---------------- STEP SEQUENCER
    {
        auto c = seqP->content();
        auto top = c.removeFromTop (26);
        make<Toggle> (*seqP, s, P::seqOn, "SEQ ON", true)->setBounds (top.removeFromLeft (80));
        top.removeFromLeft (6); make<Toggle> (*seqP, s, P::seqLatch, "LATCH")->setBounds (top.removeFromLeft (72));
        top.removeFromLeft (6); make<Choice> (*seqP, s, P::seqDiv)->setBounds (top.removeFromLeft (76));
        top.removeFromLeft (6); make<Choice> (*seqP, s, P::seqScale)->setBounds (top.removeFromLeft (122));
        top.removeFromLeft (12);
        auto* patterns = make<juce::ComboBox> (*seqP);
        patterns->setTextWhenNothingSelected ("PATTERNS");
        for (int i = 0; i < cp::numSeqPatterns; ++i) patterns->addItem (cp::seqPatterns[i].name, i + 1);
        patterns->onChange = [this, patterns]
        {
            const int i = patterns->getSelectedId() - 1;
            if (juce::isPositiveAndBelow (i, cp::numSeqPatterns)) seqedit::applyPattern (proc.apvts, cp::seqPatterns[i]);
        };
        patterns->setBounds (top.removeFromLeft (140));
        auto button = [&] (const char* text, int w, std::function<void()> fn)
        {
            top.removeFromLeft (6);
            auto* b = make<juce::TextButton> (*seqP, text);
            b->onClick = std::move (fn);
            b->setBounds (top.removeFromLeft (w));
            return b;
        };
        button ("RND", 44, [this, patterns] { seqedit::randomize (proc.apvts); patterns->setSelectedId (0, juce::dontSendNotification); })->getProperties().set ("accent2", true);
        button ("CLR", 44, [this, patterns] { seqedit::clear (proc.apvts); patterns->setSelectedId (0, juce::dontSendNotification); });
        button ("<", 26, [this] { seqedit::rotate (proc.apvts, -1); });
        button (">", 26, [this] { seqedit::rotate (proc.apvts, 1); });
        top.removeFromLeft (8);
        make<SeqStatus> (*seqP, proc, lnf)->setBounds (top);
        c.removeFromTop (6);
        auto knobs = c.removeFromLeft (232);
        row (knobs.withSizeKeepingCentre (232, 84), { make<Knob> (*seqP, s, P::seqGate, "GATE"), make<Knob> (*seqP, s, P::seqSwing, "SWING"),
                                                      make<Knob> (*seqP, s, P::seqLen, "LENGTH", true), make<Knob> (*seqP, s, P::seqOct, "OCTAVE", true) });
        c.removeFromLeft (8);
        make<SeqGrid> (*seqP, proc, lnf)->setBounds (c);
    }

    // ---------------- ARP
    {
        auto c = arpP->content();
        auto top = c.removeFromTop (26);
        make<Toggle> (*arpP, s, P::arpOn, "ARP ON", true)->setBounds (top.removeFromLeft (80));
        top.removeFromLeft (6); make<Choice> (*arpP, s, P::arpMode)->setBounds (top.removeFromLeft (100));
        top.removeFromLeft (6); make<Choice> (*arpP, s, P::arpDiv)->setBounds (top.removeFromLeft (80));
        auto knobs = c.removeFromLeft (150);
        row (knobs, { make<Knob> (*arpP, s, P::arpOct, "OCTAVES"), make<Knob> (*arpP, s, P::arpGate, "GATE"), make<Knob> (*arpP, s, P::arpSwing, "SWING") });
        stepSeq = std::make_unique<StepSeq> (proc, lnf); arpP->addAndMakeVisible (*stepSeq);
        stepSeq->setBounds (c.withSizeKeepingCentre (c.getWidth(), 34));
    }

    // ---------------- MIDI CLIPS
    {
        auto c = midiP->content();
        auto top = c.removeFromTop (26);
        make<Choice> (*midiP, s, P::clipSel)->setBounds (top.removeFromLeft (200));
        top.removeFromLeft (6);
        make<Toggle> (*midiP, s, P::clipPlay, "PLAY  >", true)->setBounds (top.removeFromLeft (76));
        c.removeFromTop (4);
        auto right = c.removeFromRight (54);
        make<Knob> (*midiP, s, P::clipTrans, "TRANS", true)->setBounds (right);
        c.removeFromRight (4);
        make<ClipView> (*midiP, proc, lnf)->setBounds (c);
    }

    applyTheme();
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setResizeLimits (baseW / 2, baseH / 2, baseW * 2, baseH * 2);
    // open at a size that fits the screen (the UI is taller than a 13"/14" laptop display at 100 %)
    float initScale = 1.f;
    if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        initScale = juce::jlimit (0.5f, 1.f, (float) (d->userBounds.getHeight() - 110) / (float) baseH);
    setSize (juce::roundToInt ((float) baseW * initScale), juce::roundToInt ((float) baseH * initScale));
    prevSeqOn = proc.apvts.getRawParameterValue (P::seqOn)->load() > 0.5f;
    prevArpOn = proc.apvts.getRawParameterValue (P::arpOn)->load() > 0.5f;
    startTimerHz (30);
}

CyberpsychosisEditor::~CyberpsychosisEditor() { setLookAndFeel (nullptr); }

void CyberpsychosisEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    auto& list = getFactoryPresets();
    for (int i = 0; i < (int) list.size(); ++i)
        presetBox.addItem ("[" + list[(size_t) i].category + "] " + list[(size_t) i].name, i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void CyberpsychosisEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content.setTransform (juce::AffineTransform::scale (scale));
}

void CyberpsychosisEditor::paint (juce::Graphics& g) { g.fillAll (lnf.t.bg); }

void CyberpsychosisEditor::applyTheme()
{
    const int idx = (int) std::lround (proc.apvts.getRawParameterValue (P::theme)->load());
    if (idx == currentThemeIdx) return;
    currentThemeIdx = idx;
    lnf.setTheme (idx == 1 ? Theme::hell() : Theme::neon());
    themeBtn.setToggleState (idx == 1, juce::dontSendNotification);
    themeBtn.setButtonText (idx == 1 ? "NEON MODE" : "HELL MODE");
    infoLabel.setColour (juce::Label::textColourId, lnf.t.dim);
    sendLookAndFeelChange();
    repaint();
}

void CyberpsychosisEditor::triggerGlitch()
{
    snapshot = content.createComponentSnapshot (content.getLocalBounds(), false, 1.f);
    glitchFrames = 10;
}

void CyberpsychosisEditor::timerCallback()
{
    applyTheme();
    const int cur = proc.getCurrentProgram();
    if (presetBox.getSelectedId() != cur + 1) presetBox.setSelectedId (cur + 1, juce::dontSendNotification);
    infoLabel.setText ("BPM " + juce::String (proc.hostBpm.load(), 1) + "\nVOICES " + juce::String (proc.activeVoices.load()) + "/8", juce::dontSendNotification);
    if (glitchFrames > 0) { --glitchFrames; content.repaint(); }

    // sequencer and arp both turn held keys into a line: switching one on switches the other off
    const bool seqOn = proc.apvts.getRawParameterValue (P::seqOn)->load() > 0.5f, arpOn = proc.apvts.getRawParameterValue (P::arpOn)->load() > 0.5f;
    if (seqOn && arpOn)
    {
        const bool seqIsNewer = seqOn && ! prevSeqOn;
        if (auto* loser = proc.apvts.getParameter (seqIsNewer || prevSeqOn == prevArpOn ? P::arpOn : P::seqOn)) loser->setValueNotifyingHost (0.f);
    }
    prevSeqOn = seqOn; prevArpOn = arpOn;
}

void CyberpsychosisEditor::paintBackground (juce::Graphics& g)
{
    auto& t = lnf.t;
    g.fillAll (t.bg);
    // grid
    g.setColour (t.grid);
    for (int x = 0; x < baseW; x += 24) g.drawVerticalLine (x, 0.f, (float) baseH);
    for (int y = 0; y < baseH; y += 24) g.drawHorizontalLine (y, 0.f, (float) baseW);
    // glow blobs
    juce::ColourGradient g1 (t.accent.withAlpha (0.10f), 160.f, 40.f, t.accent.withAlpha (0.f), 700.f, 400.f, true);
    g.setGradientFill (g1); g.fillRect (0, 0, baseW, baseH);
    juce::ColourGradient g2 (t.accent2.withAlpha (0.09f), 1100.f, 800.f, t.accent2.withAlpha (0.f), 500.f, 300.f, true);
    g.setGradientFill (g2); g.fillRect (0, 0, baseW, baseH);

    // header logo
    const juce::String logo = "CYBERPSYCHOSIS";
    auto f = Theme::mono (30.f, true);
    g.setFont (f);
    auto area = juce::Rectangle<int> (14, 10, 370, 36);
    g.setColour (t.accent3.withAlpha (0.7f)); g.drawText (logo, area.translated (-2, 0), juce::Justification::centredLeft);
    g.setColour (t.accent.withAlpha (0.7f));  g.drawText (logo, area.translated (2, 1), juce::Justification::centredLeft);
    g.setColour (t.accent2);                   g.drawText (logo, area, juce::Justification::centredLeft);
    g.setFont (Theme::mono (9.5f, true)); g.setColour (t.dim);
    g.drawText ("// DOOM . CYBERPUNK . INDUSTRIAL SYNTHESIZER  v" + juce::String (ProjectInfo::versionString), 16, 46, 400, 14, juce::Justification::centredLeft);
    // hazard stripe bar under the header
    Theme::hazardStripes (g, juce::Rectangle<float> (10.f, 63.f, (float) baseW - 20.f, 5.f), t.accent2, 0.55f, 18.f);
    g.setColour (t.accent2.withAlpha (0.6f)); g.drawLine (10.f, 68.f, (float) baseW - 10.f, 68.f, 1.f);
    g.setColour (t.dim); g.setFont (Theme::mono (9.f, true));
    g.drawText ("PRESET", 392, 6, 100, 12, juce::Justification::centredLeft);
}

void CyberpsychosisEditor::paintOverlay (juce::Graphics& g)
{
    auto& t = lnf.t;
    // CRT scanlines
    g.setColour (juce::Colours::black.withAlpha (0.07f));
    for (int y = 0; y < baseH; y += 3) g.drawHorizontalLine (y, 0.f, (float) baseW);

    if (glitchFrames > 0 && snapshot.isValid())
    {
        const float intensity = (float) glitchFrames / 10.f;
        for (int i = 0; i < 9; ++i)
        {
            const int y = rng.nextInt (baseH), h = 4 + rng.nextInt (40);
            const int dx = (int) ((rng.nextFloat() * 2.f - 1.f) * 60.f * intensity);
            g.drawImage (snapshot, dx, y, baseW, h, 0, y, baseW, h);
            g.setColour ((i & 1 ? t.accent : t.accent2).withAlpha (0.12f * intensity));
            g.fillRect (0, y, baseW, h);
        }
        g.setColour (t.accent2.withAlpha (0.05f * intensity)); g.fillAll();
    }
}
