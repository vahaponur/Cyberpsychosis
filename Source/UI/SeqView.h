#pragma once
#include <JuceHeader.h>
#include "LookAndFeel.h"
#include "Widgets.h"
#include "../PluginProcessor.h"

// ---------------------------------------------------------------------------------------------
// Pattern helpers for the step sequencer (message thread; every change is a host-visible gesture).
// ---------------------------------------------------------------------------------------------
namespace seqedit
{
    inline void set (APVTS& s, const juce::String& id, float value)
    {
        if (auto* p = s.getParameter (id))
        {
            const float n = p->convertTo0to1 (value);
            if (std::abs (n - p->getValue()) < 1.0e-6f) return;
            p->beginChangeGesture(); p->setValueNotifyingHost (n); p->endChangeGesture();
        }
    }
    inline float get (APVTS& s, const juce::String& id) { return s.getRawParameterValue (id)->load(); }

    inline void applyPattern (APVTS& s, const cp::SeqPattern& pat)
    {
        set (s, P::seqLen, (float) pat.len);
        for (int i = 0; i < 16; ++i)
        {
            set (s, P::seqNote (i), (float) pat.notes[i]);
            set (s, P::seqStepOn (i), pat.on[i] == 'x' ? 1.f : 0.f);
            set (s, P::seqAcc (i), pat.acc[i] == 'x' ? 1.f : 0.f);
            set (s, P::seqTie (i), pat.tie[i] == 'x' ? 1.f : 0.f);
        }
    }

    inline void clear (APVTS& s)
    {
        for (int i = 0; i < 16; ++i)
        {
            set (s, P::seqNote (i), 0.f); set (s, P::seqStepOn (i), 1.f);
            set (s, P::seqAcc (i), i % 4 == 0 ? 1.f : 0.f); set (s, P::seqTie (i), 0.f);
        }
    }

    // musical random: mostly root, some octaves / fifths / colour notes, a few rests, accents and slides
    inline void randomize (APVTS& s)
    {
        juce::Random r;
        static const int pool[] { 0, 0, 0, 0, 0, 0, 7, 7, 4, 4, 2, 2, 1, 6, -1, -3, 9, 5, 3 };
        for (int i = 0; i < 16; ++i)
        {
            const bool on = i == 0 || r.nextFloat() < 0.78f;
            set (s, P::seqStepOn (i), on ? 1.f : 0.f);
            set (s, P::seqNote (i), i == 0 ? 0.f : (float) pool[r.nextInt ((int) (sizeof (pool) / sizeof (pool[0])))]);
            set (s, P::seqAcc (i), (i % 4 == 0 ? r.nextFloat() < 0.6f : r.nextFloat() < 0.15f) ? 1.f : 0.f);
            set (s, P::seqTie (i), r.nextFloat() < 0.12f ? 1.f : 0.f);
        }
    }

    // rotate the pattern inside the active length (dir = -1 left, +1 right)
    inline void rotate (APVTS& s, int dir)
    {
        const int len = juce::jlimit (1, 16, (int) std::lround (get (s, P::seqLen)));
        float n[16], o[16], a[16], t[16];
        for (int i = 0; i < len; ++i) { n[i] = get (s, P::seqNote (i)); o[i] = get (s, P::seqStepOn (i)); a[i] = get (s, P::seqAcc (i)); t[i] = get (s, P::seqTie (i)); }
        for (int i = 0; i < len; ++i)
        {
            const int src = ((i - dir) % len + len) % len;
            set (s, P::seqNote (i), n[src]); set (s, P::seqStepOn (i), o[src]); set (s, P::seqAcc (i), a[src]); set (s, P::seqTie (i), t[src]);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// 16-step grid with four lanes: NOTE (draw the melody), ON (step on/off), ACC (accent), TIE (slide
// into the next step). Note names follow the key the sequencer is currently receiving.
// ---------------------------------------------------------------------------------------------
class SeqGrid : public juce::Component, private juce::Timer
{
public:
    SeqGrid (CyberpsychosisProcessor& p, CyberLookAndFeel& l) : proc (p), lnf (l)
    {
        for (int i = 0; i < 16; ++i)
        {
            noteP[i] = p.apvts.getParameter (P::seqNote (i)); onP[i] = p.apvts.getParameter (P::seqStepOn (i));
            accP[i] = p.apvts.getParameter (P::seqAcc (i)); tieP[i] = p.apvts.getParameter (P::seqTie (i));
        }
        startTimerHz (30);
    }

    enum Lane { None, Note, On, Acc, Tie };
    static constexpr int labelW = 36, tieH = 13, accH = 13, onH = 18, gapY = 3, blockH = 13, range = 12;

    juce::Rectangle<int> laneRect (Lane which) const
    {
        auto r = getLocalBounds().withTrimmedLeft (labelW);
        auto tie = r.removeFromBottom (tieH); r.removeFromBottom (gapY);
        auto acc = r.removeFromBottom (accH); r.removeFromBottom (gapY);
        auto on = r.removeFromBottom (onH); r.removeFromBottom (gapY);
        switch (which) { case Note: return r; case On: return on; case Acc: return acc; case Tie: return tie; case None: break; }
        return {};
    }
    float cellW() const { return (float) (getWidth() - labelW) / 16.f; }
    int stepAt (int x) const { const int s = (int) std::floor ((float) (x - labelW) / cellW()); return juce::isPositiveAndBelow (s, 16) ? s : -1; }
    Lane laneAt (int y) const { for (auto l : { Note, On, Acc, Tie }) if (laneRect (l).getY() <= y && y < laneRect (l).getBottom()) return l; return None; }
    float yForDeg (int deg) const
    {
        const auto r = laneRect (Note).toFloat();
        return r.getY() + (float) (range - deg) / (float) (2 * range) * (r.getHeight() - (float) blockH);
    }
    int degAt (int y) const
    {
        const auto r = laneRect (Note).toFloat();
        const float t = ((float) y - r.getY() - (float) blockH * 0.5f) / (r.getHeight() - (float) blockH);
        return juce::jlimit (-range, range, (int) std::lround ((float) range - t * (float) (2 * range)));
    }

    void timerCallback() override { repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        auto& s = proc.apvts;
        const int len = juce::jlimit (1, 16, (int) std::lround (seqedit::get (s, P::seqLen)));
        const int scale = (int) std::lround (seqedit::get (s, P::seqScale));
        const int oct = (int) std::lround (seqedit::get (s, P::seqOct));
        const bool seqOn = seqedit::get (s, P::seqOn) > 0.5f;
        const int playing = proc.seqStep.load(), root = proc.seqRoot.load();
        const float cw = cellW();
        const auto noteR = laneRect (Note), onR = laneRect (On), accR = laneRect (Acc), tieR = laneRect (Tie);

        // lane captions
        g.setFont (Theme::mono (8.5f, true)); g.setColour (t.dim);
        g.drawText ("NOTE", 0, noteR.getY(), labelW - 4, noteR.getHeight(), juce::Justification::centredLeft);
        g.drawText ("ON", 0, onR.getY(), labelW - 4, onR.getHeight(), juce::Justification::centredLeft);
        g.drawText ("ACC", 0, accR.getY(), labelW - 4, accR.getHeight(), juce::Justification::centredLeft);
        g.drawText ("TIE", 0, tieR.getY(), labelW - 4, tieR.getHeight(), juce::Justification::centredLeft);

        // note lane background + guide lines (root and octaves)
        g.setColour (t.bg); g.fillRoundedRectangle (noteR.toFloat(), 3.f);
        const int octDeg = cp::seqScales[juce::jlimit (0, cp::numSeqScales - 1, scale)].size;
        for (int dgr : { -octDeg, 0, octDeg })
        {
            if (std::abs (dgr) > range) continue;
            const float y = yForDeg (dgr) + (float) blockH * 0.5f;
            g.setColour (dgr == 0 ? t.accent2.withAlpha (0.35f) : t.grid.brighter (0.35f));
            g.drawHorizontalLine ((int) y, (float) noteR.getX(), (float) noteR.getRight());
        }

        for (int i = 0; i < 16; ++i)
        {
            const float x = (float) labelW + (float) i * cw;
            const bool inLen = i < len, on = onP[i]->getValue() > 0.5f, acc = accP[i]->getValue() > 0.5f, tie = tieP[i]->getValue() > 0.5f;
            const bool isPlaying = playing == i;
            const float alpha = inLen ? 1.f : 0.25f;
            const auto col = (acc ? t.accent2 : t.accent).withMultipliedAlpha (alpha);

            // column shading: beats in groups of four, playhead in the modulation colour
            if ((i / 4) % 2 == 0) { g.setColour (juce::Colours::white.withAlpha (0.025f)); g.fillRect (x, (float) noteR.getY(), cw, (float) noteR.getHeight()); }
            g.setColour (t.grid.brighter (i % 4 == 0 ? 0.4f : 0.12f)); g.drawVerticalLine ((int) x, (float) noteR.getY(), (float) noteR.getBottom());
            if (isPlaying) { g.setColour (t.accent3.withAlpha (0.16f)); g.fillRect (x, (float) noteR.getY(), cw, (float) (tieR.getBottom() - noteR.getY())); }

            // note block
            const int deg = (int) std::lround (noteP[i]->convertFrom0to1 (noteP[i]->getValue()));
            const juce::Rectangle<float> block (x + 2.f, yForDeg (deg), cw - 4.f, (float) blockH);
            if (on)
            {
                if (isPlaying) { g.setColour (t.accent3.withAlpha (0.45f)); g.fillRoundedRectangle (block.expanded (2.5f), 4.f); }
                g.setColour (col.withMultipliedAlpha (isPlaying ? 0.95f : 0.30f)); g.fillRoundedRectangle (block, 2.5f);
                g.setColour (isPlaying ? t.accent3 : col); g.drawRoundedRectangle (block, 2.5f, 1.2f);
            }
            else { g.setColour (t.dim.withAlpha (0.35f * alpha)); g.drawRoundedRectangle (block, 2.5f, 1.f); }
            juce::String txt;
            if (root >= 0) txt = juce::MidiMessage::getMidiNoteName (juce::jlimit (0, 127, root + 12 * oct + cp::seqDegreeToSemis (scale, deg)), true, true, 4);
            else txt = deg > 0 ? "+" + juce::String (deg) : juce::String (deg);
            g.setFont (Theme::mono (8.5f, true));
            g.setColour (on ? (isPlaying ? t.bg : t.text.withMultipliedAlpha (alpha)) : t.dim.withAlpha (0.5f * alpha));
            g.drawText (txt, block.toNearestInt(), juce::Justification::centred);

            // ON lane: numbered step buttons
            {
                auto b = juce::Rectangle<float> (x + 2.f, (float) onR.getY(), cw - 4.f, (float) onR.getHeight());
                const auto c2 = (i % 4 == 0 ? t.accent2 : t.accent).withMultipliedAlpha (alpha);
                g.setColour (on ? c2.withMultipliedAlpha (0.28f) : t.bg.brighter (0.04f)); g.fillRoundedRectangle (b, 3.f);
                g.setColour (isPlaying ? t.accent3 : (on ? c2 : t.panelBorder.brighter (0.2f).withMultipliedAlpha (alpha))); g.drawRoundedRectangle (b, 3.f, isPlaying ? 1.6f : 1.f);
                g.setColour (on ? t.text.withMultipliedAlpha (alpha) : t.dim.withAlpha (0.6f * alpha)); g.setFont (Theme::mono (9.f, true));
                g.drawText (juce::String (i + 1), b.toNearestInt(), juce::Justification::centred);
            }
            // ACC lane
            {
                auto b = juce::Rectangle<float> (x + 2.f, (float) accR.getY(), cw - 4.f, (float) accR.getHeight()).reduced (0.f, 2.f);
                g.setColour (acc ? t.accent2.withMultipliedAlpha (alpha) : t.panelBorder.withMultipliedAlpha (alpha)); g.fillRoundedRectangle (b, 2.f);
                if (acc) { g.setColour (t.accent2.withAlpha (0.25f * alpha)); g.fillRoundedRectangle (b.expanded (1.5f), 3.f); }
            }
            // TIE lane: bar reaching into the next step
            {
                auto b = juce::Rectangle<float> (x + 2.f, (float) tieR.getY(), cw - 4.f, (float) tieR.getHeight()).reduced (0.f, 2.f);
                g.setColour (t.panelBorder.withMultipliedAlpha (alpha)); g.fillRoundedRectangle (b, 2.f);
                if (tie)
                {
                    auto link = juce::Rectangle<float> (x + cw * 0.5f, b.getY() + 1.f, cw, b.getHeight() - 2.f);
                    g.setColour (t.accent3.withMultipliedAlpha (alpha)); g.fillRoundedRectangle (link.getIntersection (getLocalBounds().toFloat()), 2.f);
                }
            }
        }

        // frame: brighter when the sequencer is armed
        g.setColour (juce::Colours::black.withAlpha (0.10f));
        for (int y = noteR.getY(); y < noteR.getBottom(); y += 3) g.drawHorizontalLine (y, (float) noteR.getX(), (float) noteR.getRight());
        g.setColour ((seqOn ? t.accent : t.panelBorder.brighter (0.2f)).withAlpha (seqOn ? 0.7f : 1.f)); g.drawRoundedRectangle (noteR.toFloat().reduced (0.5f), 3.f, 1.f);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        lane = laneAt (e.y);
        const int s = stepAt (e.x);
        if (s < 0) { lane = None; return; }
        if (lane == Note)
        {
            if (e.mods.isPopupMenu()) { setNorm (onP[s], 0.f); lane = None; return; } // right-click = mute the step
            paintNote (e);
        }
        else if (lane != None)
        {
            auto* p = param (lane, s);
            paintValue = p->getValue() < 0.5f ? 1.f : 0.f;
            setNorm (p, paintValue);
        }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (lane == Note) paintNote (e);
        else if (lane != None) { const int s = stepAt (e.x); if (s >= 0) setNorm (param (lane, s), paintValue); }
    }
    void mouseUp (const juce::MouseEvent&) override { lane = None; }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int s = stepAt (e.x);
        if (s >= 0 && laneAt (e.y) == Note) setNorm (noteP[s], noteP[s]->convertTo0to1 (0.f));
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wd) override
    {
        const int s = stepAt (e.x);
        if (s < 0 || laneAt (e.y) != Note || std::abs (wd.deltaY) < 0.001f) return;
        const int deg = (int) std::lround (noteP[s]->convertFrom0to1 (noteP[s]->getValue()));
        setNorm (noteP[s], noteP[s]->convertTo0to1 ((float) juce::jlimit (-range, range, deg + (wd.deltaY > 0.f ? 1 : -1))));
    }

private:
    juce::RangedAudioParameter* param (Lane l, int s) const { return l == On ? onP[s] : l == Acc ? accP[s] : l == Tie ? tieP[s] : noteP[s]; }
    static void setNorm (juce::RangedAudioParameter* p, float n)
    {
        if (std::abs (p->getValue() - n) < 1.0e-6f) return;
        p->beginChangeGesture(); p->setValueNotifyingHost (n); p->endChangeGesture();
    }
    void paintNote (const juce::MouseEvent& e)
    {
        const int s = stepAt (e.x);
        if (s < 0) return;
        setNorm (noteP[s], noteP[s]->convertTo0to1 ((float) degAt (e.y)));
        setNorm (onP[s], 1.f);
    }

    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf;
    juce::RangedAudioParameter *noteP[16] {}, *onP[16] {}, *accP[16] {}, *tieP[16] {};
    Lane lane = None; float paintValue = 1.f;
};

// Key / state readout: shows which note the sequencer took as its root and what it is waiting for.
class SeqStatus : public juce::Component, private juce::Timer
{
public:
    SeqStatus (CyberpsychosisProcessor& p, CyberLookAndFeel& l) : proc (p), lnf (l) { setInterceptsMouseClicks (false, false); startTimerHz (15); }
    void timerCallback() override { repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        auto& s = proc.apvts;
        const bool on = seqedit::get (s, P::seqOn) > 0.5f, latch = seqedit::get (s, P::seqLatch) > 0.5f;
        const int root = proc.seqRoot.load();
        const bool running = proc.seqStep.load() >= 0;
        auto r = getLocalBounds();
        auto keyBox = r.removeFromRight (86).toFloat().reduced (0.f, 1.f);
        g.setColour (t.bg); g.fillRoundedRectangle (keyBox, 3.f);
        g.setColour ((running ? t.accent3 : t.accent2).withAlpha (on ? 0.9f : 0.35f)); g.drawRoundedRectangle (keyBox.reduced (0.5f), 3.f, 1.f);
        g.setFont (Theme::mono (8.5f, true)); g.setColour (t.dim);
        g.drawText ("KEY", keyBox.toNearestInt().reduced (6, 0), juce::Justification::centredLeft);
        g.setFont (Theme::mono (13.f, true)); g.setColour (on ? t.accent2 : t.dim);
        g.drawText (root >= 0 ? juce::MidiMessage::getMidiNoteName (root, true, true, 4) : "--", keyBox.toNearestInt().reduced (6, 0), juce::Justification::centredRight);

        juce::String msg;
        if (! on) msg = "SEQ ON  >  HOLD A NOTE: IT BECOMES THE KEY";
        else if (running) msg = latch ? "LATCHED  //  PLAY A NEW NOTE TO CHANGE KEY" : "RUNNING  //  CHANGE NOTE = CHANGE KEY";
        else msg = "WAITING FOR A NOTE  (KEYBOARD / DAW CLIP / MIDI CLIPS)";
        g.setFont (Theme::mono (9.f, true)); g.setColour (on ? (running ? t.accent3 : t.accent2) : t.dim);
        g.drawText (msg, r.withTrimmedRight (8), juce::Justification::centredRight);
    }
private:
    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf;
};
