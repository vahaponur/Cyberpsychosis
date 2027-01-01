#pragma once
#include <JuceHeader.h>
#include <complex>
#include "LookAndFeel.h"
#include "../PluginProcessor.h"

// ---------------------------------------------------------------------------------------------
// Serum-style interactive filter response: drag = cutoff (x) / resonance (y), wheel = cutoff.
// Live spectrum is drawn behind the curve so you can see what the filter is eating.
// ---------------------------------------------------------------------------------------------
class FilterDisplay : public juce::Component, private juce::Timer
{
public:
    FilterDisplay (CyberpsychosisProcessor& p, CyberLookAndFeel& l)
        : proc (p), lnf (l), fft (11), window (2048, juce::dsp::WindowingFunction<float>::hann)
    {
        cutoffP = p.apvts.getParameter (P::filtCutoff); resP = p.apvts.getParameter (P::filtRes);
        fftData.assign (4096, 0.f); spectrum.assign (160, 0.f);
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
        startTimerHz (30);
    }

    static constexpr float fMin = 20.f, fMax = 20000.f, dbMin = -36.f, dbMax = 24.f;

    float xForFreq (float f) const { return (float) getWidth() * std::log (f / fMin) / std::log (fMax / fMin); }
    float freqForX (float x) const { return fMin * std::pow (fMax / fMin, juce::jlimit (0.f, 1.f, x / (float) getWidth())); }
    float yForDb (float db) const { return (float) getHeight() * (1.f - (juce::jlimit (dbMin, dbMax, db) - dbMin) / (dbMax - dbMin)); }

    // Linear magnitude of the voice filter models (see DSP/Filters.h). x = f / fc.
    static float magnitude (int type, float x, float res, float drive)
    {
        using C = std::complex<float>;
        const C s (0.f, x);
        switch (type)
        {
            case 0: case 1:
            {
                const float k = res * 4.1f;
                const C g1 = 1.f / (1.f + s), g4 = g1 * g1 * g1 * g1;
                const C h = (type == 0 ? g4 : g1 * g1) / (1.f + k * g4);
                return std::abs (h) * (1.f + k * 0.3f);
            }
            case 2: case 3: case 4: case 5:
            {
                const float kq = 2.f - 1.98f * res;
                const C d = s * s + kq * s + 1.f;
                C h;
                if (type == 2) h = 1.f / d; else if (type == 3) h = s * s / d; else if (type == 4) h = 2.f * s / d; else h = (s * s + 1.f) / d;
                return std::abs (h);
            }
            default:
            {
                const float r = res * 0.8f, kq = 2.f - 1.98f * r;
                const C lp = 1.f / (s * s + kq * s + 1.f);
                const C h = lp / (1.f + 1.2f * res * lp);
                return std::abs (h) * (1.f + drive * 0.8f);
            }
        }
    }

    void timerCallback() override
    {
        proc.pullScope (samples);
        std::fill (fftData.begin(), fftData.end(), 0.f);
        std::copy (samples.begin(), samples.end(), fftData.begin());
        window.multiplyWithWindowingTable (fftData.data(), 2048);
        fft.performFrequencyOnlyForwardTransform (fftData.data());
        const int bins = (int) spectrum.size();
        const float nyq = 24000.f;
        for (int i = 0; i < bins; ++i)
        {
            const float f0 = fMin * std::pow (fMax / fMin, (float) i / (float) bins), f1 = fMin * std::pow (fMax / fMin, (float) (i + 1) / (float) bins);
            const int b0 = juce::jlimit (1, 1023, (int) (f0 / nyq * 1024.f)), b1 = juce::jlimit (b0 + 1, 1024, (int) (f1 / nyq * 1024.f) + 1);
            float mx = 0.f; for (int b = b0; b < b1; ++b) mx = juce::jmax (mx, fftData[(size_t) b]);
            const float db = juce::Decibels::gainToDecibels (mx / 200.f + 1.0e-6f);
            const float v = juce::jlimit (0.f, 1.f, (db + 66.f) / 66.f);
            spectrum[(size_t) i] = v > spectrum[(size_t) i] ? v : spectrum[(size_t) i] * 0.85f + v * 0.15f;
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        const float w = (float) getWidth(), h = (float) getHeight();
        auto r = getLocalBounds().toFloat();
        g.setColour (t.bg); g.fillRoundedRectangle (r, 4.f);

        // grid: decades + dB lines
        g.setFont (Theme::mono (8.f, true));
        for (float f : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f })
        {
            const float x = xForFreq (f);
            g.setColour (t.grid.brighter (f == 100.f || f == 1000.f || f == 10000.f ? 0.35f : 0.12f)); g.drawVerticalLine ((int) x, 0.f, h);
            if (f == 100.f || f == 1000.f || f == 10000.f) { g.setColour (t.dim); g.drawText (f >= 1000.f ? juce::String ((int) f / 1000) + "k" : juce::String ((int) f), (int) x + 3, (int) h - 12, 30, 10, juce::Justification::left); }
        }
        for (float db : { -24.f, -12.f, 0.f, 12.f }) { g.setColour (t.grid.brighter (db == 0.f ? 0.4f : 0.12f)); g.drawHorizontalLine ((int) yForDb (db), 0.f, w); }

        // live spectrum
        {
            juce::Path sp; sp.startNewSubPath (0.f, h);
            const int bins = (int) spectrum.size();
            for (int i = 0; i < bins; ++i) sp.lineTo ((float) i / (float) (bins - 1) * w, h - spectrum[(size_t) i] * h * 0.85f);
            sp.lineTo (w, h); sp.closeSubPath();
            g.setColour (t.accent3.withAlpha (0.22f)); g.fillPath (sp);
        }

        const int type = (int) std::lround (proc.apvts.getRawParameterValue (P::filtType)->load());
        const float fc = proc.apvts.getRawParameterValue (P::filtCutoff)->load();
        const float res = proc.apvts.getRawParameterValue (P::filtRes)->load();
        const float drive = proc.apvts.getRawParameterValue (P::filtDrive)->load();
        const float envAmt = proc.apvts.getRawParameterValue (P::filtEnv)->load();

        auto curve = [&] (float cutoff)
        {
            juce::Path p;
            for (int px = 0; px <= (int) w; px += 2)
            {
                const float f = freqForX ((float) px);
                const float db = juce::Decibels::gainToDecibels (magnitude (type, f / cutoff, res, drive) + 1.0e-5f);
                const float y = yForDb (db);
                if (px == 0) p.startNewSubPath (0.f, y); else p.lineTo ((float) px, y);
            }
            return p;
        };

        // ghost curve = cutoff at full filter-envelope swing
        if (std::abs (envAmt) > 0.01f)
        {
            const float fEnv = juce::jlimit (fMin, fMax, fc * std::exp2 (envAmt * 6.f));
            auto gp = curve (fEnv);
            juce::Path dashed; const float dashes[] { 4.f, 4.f };
            juce::PathStrokeType (1.f).createDashedStroke (dashed, gp, dashes, 2);
            g.setColour (t.accent2.withAlpha (0.55f)); g.fillPath (dashed);
            g.setColour (t.accent2.withAlpha (0.25f)); g.drawVerticalLine ((int) xForFreq (fEnv), 0.f, h);
        }

        // live (modulated) response: where the filter actually sits right now (LFO / env / keytrack / chaos / mod wheel)
        const float liveFc = juce::jlimit (fMin, fMax, proc.mod.cutoffHz.load());
        const float liveRes = juce::jlimit (0.f, 1.f, res + proc.mod.now[2].load());
        const bool moving = std::abs (std::log (liveFc / fc)) > 0.01f || std::abs (liveRes - res) > 0.005f;

        auto curveRes = [&] (float cutoff, float q)
        {
            juce::Path p;
            for (int px = 0; px <= (int) w; px += 2)
            {
                const float f = freqForX ((float) px);
                const float db = juce::Decibels::gainToDecibels (magnitude (type, f / cutoff, q, drive) + 1.0e-5f);
                const float y = yForDb (db);
                if (px == 0) p.startNewSubPath (0.f, y); else p.lineTo ((float) px, y);
            }
            return p;
        };

        auto main = moving ? curveRes (liveFc, liveRes) : curve (fc);
        {
            juce::Path fill (main); fill.lineTo (w, h); fill.lineTo (0.f, h); fill.closeSubPath();
            juce::ColourGradient grad (t.accent.withAlpha (0.28f), 0.f, 0.f, t.accent.withAlpha (0.02f), 0.f, h, false);
            g.setGradientFill (grad); g.fillPath (fill);
        }
        if (moving)
        {
            // static knob position stays as a thin reference line, the live curve glows in the modulation colour
            g.setColour (t.accent.withAlpha (0.45f)); g.strokePath (curve (fc), juce::PathStrokeType (1.f));
            CyberLookAndFeel::glowPath (g, main, t.accent3, 1.8f);
            const float lx = xForFreq (liveFc);
            g.setColour (t.accent3.withAlpha (0.5f)); g.drawVerticalLine ((int) lx, h - 18.f, h);
            g.fillEllipse (lx - 3.f, h - 20.f, 6.f, 6.f);
        }
        else CyberLookAndFeel::glowPath (g, main, t.accent, 1.8f);

        // cutoff handle
        const float hx = xForFreq (fc);
        const float hy = yForDb (juce::Decibels::gainToDecibels (magnitude (type, 1.f, res, drive) + 1.0e-5f));
        g.setColour (t.accent.withAlpha (0.35f)); g.drawVerticalLine ((int) hx, 0.f, h);
        g.setColour (t.accent2.withAlpha (hover || dragging ? 0.5f : 0.25f)); g.fillEllipse (hx - 9.f, hy - 9.f, 18.f, 18.f);
        g.setColour (t.accent2); g.fillEllipse (hx - 4.5f, hy - 4.5f, 9.f, 9.f);
        g.setColour (t.bg); g.fillEllipse (hx - 2.f, hy - 2.f, 4.f, 4.f);

        // readout
        g.setFont (Theme::mono (9.f, true));
        g.setColour (t.accent2);
        const juce::String txt = (fc >= 1000.f ? juce::String (fc / 1000.f, 2) + " kHz" : juce::String ((int) fc) + " Hz") + "   Q " + juce::String (res, 2);
        g.drawText (txt, 6, 3, 200, 12, juce::Justification::left);
        g.setColour (t.dim); g.drawText (P::filterTypes[juce::jlimit (0, P::filterTypes.size() - 1, type)], getWidth() - 110, 3, 104, 12, juce::Justification::right);

        // frame + scanlines
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0.f, w);
        g.setColour (t.accent.withAlpha (hover || dragging ? 0.9f : 0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.f, 1.f);
    }

    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        dragging = true; cutoffP->beginChangeGesture(); resP->beginChangeGesture(); apply (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { apply (e); }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; cutoffP->endChangeGesture(); resP->endChangeGesture(); repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        cutoffP->setValueNotifyingHost (cutoffP->getDefaultValue()); resP->setValueNotifyingHost (resP->getDefaultValue());
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wd) override
    {
        cutoffP->setValueNotifyingHost (juce::jlimit (0.f, 1.f, cutoffP->getValue() + wd.deltaY * 0.15f));
    }

private:
    void apply (const juce::MouseEvent& e)
    {
        const float f = freqForX ((float) e.x);
        cutoffP->setValueNotifyingHost (cutoffP->convertTo0to1 (juce::jlimit (fMin, fMax, f)));
        if (! e.mods.isShiftDown())
        {
            const float res = juce::jlimit (0.f, 1.f, 1.f - (float) e.y / (float) getHeight());
            resP->setValueNotifyingHost (res);
        }
    }

    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf;
    juce::RangedAudioParameter *cutoffP = nullptr, *resP = nullptr;
    juce::dsp::FFT fft; juce::dsp::WindowingFunction<float> window;
    std::vector<float> samples, fftData, spectrum;
    bool hover = false, dragging = false;
};

// ---------------------------------------------------------------------------------------------
// LFO waveform with a live playhead (Serum-style). Periodic waves show one cycle + a moving dot,
// S&H / DRIFT show a scrolling history of the actual output.
// ---------------------------------------------------------------------------------------------
class LfoDisplay : public juce::Component, private juce::Timer
{
public:
    LfoDisplay (CyberpsychosisProcessor& p, CyberLookAndFeel& l, int lfoIndex)
        : proc (p), lnf (l), idx (lfoIndex)
    {
        waveId = idx == 0 ? P::lfo1Wave : P::lfo2Wave; destId = idx == 0 ? P::lfo1Dest : P::lfo2Dest; amtId = idx == 0 ? P::lfo1Amt : P::lfo2Amt;
        history.assign (96, 0.f);
        setInterceptsMouseClicks (false, false);
        startTimerHz (30);
    }

    void timerCallback() override
    {
        const float v = proc.mod.lfo[(size_t) idx].load();
        history.erase (history.begin()); history.push_back (v);
        repaint();
    }

    static float shape (int wave, float ph)
    {
        switch (wave)
        {
            case 0: return std::sin (ph * juce::MathConstants<float>::twoPi);
            case 1: return 4.f * std::abs (ph - 0.5f) - 1.f;
            case 2: return 1.f - 2.f * ph;
            case 3: return ph < 0.5f ? 1.f : -1.f;
            default: return 0.f;
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        const float w = (float) getWidth(), h = (float) getHeight();
        auto r = getLocalBounds().toFloat();
        g.setColour (t.bg); g.fillRoundedRectangle (r, 3.f);
        g.setColour (t.grid.brighter (0.15f));
        for (int x = 0; x < getWidth(); x += 16) g.drawVerticalLine (x, 0.f, h);
        g.setColour (t.grid.brighter (0.3f)); g.drawHorizontalLine ((int) (h * 0.5f), 0.f, w);

        const int wave = (int) std::lround (proc.apvts.getRawParameterValue (waveId)->load());
        const int dest = (int) std::lround (proc.apvts.getRawParameterValue (destId)->load());
        const float amt = proc.apvts.getRawParameterValue (amtId)->load();
        const float pad = 4.f, mid = h * 0.5f, amp = (h * 0.5f - pad);
        const bool active = dest != 0 && std::abs (amt) > 0.001f;
        const auto col = active ? t.accent3 : t.dim;
        const float sign = amt < 0.f ? -1.f : 1.f; // wave is drawn full-height, AMOUNT only flips it (depth lives on the mod rings)
        auto yFor = [&] (float v) { return mid - juce::jlimit (-1.f, 1.f, v) * amp; };

        if (wave <= 3)
        {
            juce::Path p;
            const int steps = (int) w;
            for (int i = 0; i <= steps; ++i)
            {
                const float ph = (float) i / (float) steps;
                const float y = yFor (shape (wave, ph) * sign);
                if (i == 0) p.startNewSubPath (0.f, y); else p.lineTo ((float) i, y);
            }
            CyberLookAndFeel::glowPath (g, p, col, 1.4f);

            const float ph = proc.mod.lfoPhase[(size_t) idx].load();
            const float px = juce::jlimit (0.f, 1.f, ph) * w, py = yFor (shape (wave, ph) * sign);
            g.setColour (col.withAlpha (0.35f)); g.drawVerticalLine ((int) px, 0.f, h);
            g.setColour (col.withAlpha (0.35f)); g.fillEllipse (px - 5.f, py - 5.f, 10.f, 10.f);
            g.setColour (col); g.fillEllipse (px - 2.5f, py - 2.5f, 5.f, 5.f);
        }
        else
        {
            juce::Path p;
            const int n = (int) history.size();
            for (int i = 0; i < n; ++i)
            {
                const float x = (float) i / (float) (n - 1) * w, y = yFor (std::abs (amt) > 0.001f ? history[(size_t) i] / amt * sign : 0.f);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            CyberLookAndFeel::glowPath (g, p, col, 1.4f);
            const float py = yFor (std::abs (amt) > 0.001f ? history.back() / amt * sign : 0.f);
            g.setColour (col.withAlpha (0.35f)); g.fillEllipse (w - 6.f, py - 5.f, 10.f, 10.f);
            g.setColour (col); g.fillEllipse (w - 3.5f, py - 2.5f, 5.f, 5.f);
        }

        g.setFont (Theme::mono (8.f, true));
        g.setColour (active ? t.accent3 : t.dim);
        g.drawText (dest == 0 ? "NO TARGET" : "> " + P::lfoDests[juce::jlimit (0, P::lfoDests.size() - 1, dest)], 4, 2, 100, 10, juce::Justification::left);
        g.setColour (active ? t.accent2 : t.dim);
        g.drawText (juce::String (amt < 0.f ? "-" : "+") + juce::String ((int) std::round (std::abs (amt) * 100.f)) + "%", getWidth() - 44, 2, 40, 10, juce::Justification::right);

        g.setColour (juce::Colours::black.withAlpha (0.12f));
        for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0.f, w);
        g.setColour (col.withAlpha (0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 3.f, 1.f);
    }

private:
    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf; int idx;
    const char* waveId; const char* destId; const char* amtId;
    std::vector<float> history;
};

// ---------------------------------------------------------------------------------------------
// Draggable ADSR curve with three handles (attack / decay+sustain / release).
// ---------------------------------------------------------------------------------------------
class EnvDisplay : public juce::Component, private juce::Timer
{
public:
    EnvDisplay (CyberpsychosisProcessor& p, CyberLookAndFeel& l, const char* a, const char* d, const char* s, const char* r, bool alt = false)
        : proc (p), lnf (l), accent2 (alt)
    {
        prm[0] = p.apvts.getParameter (a); prm[1] = p.apvts.getParameter (d); prm[2] = p.apvts.getParameter (s); prm[3] = p.apvts.getParameter (r);
        startTimerHz (20);
    }

    void timerCallback() override
    {
        float v[4]; for (int i = 0; i < 4; ++i) v[i] = prm[i]->getValue();
        if (std::memcmp (v, last, sizeof (v)) != 0) { std::memcpy (last, v, sizeof (v)); repaint(); }
    }

    struct Geo { float pad, segW, holdW, xA, xD, xH, xR, top, bottom; };
    Geo geo() const
    {
        Geo gm;
        const float w = (float) getWidth(), h = (float) getHeight();
        gm.pad = 6.f; gm.holdW = w * 0.14f; gm.segW = (w - 2.f * gm.pad - gm.holdW) / 3.f - 4.f;
        gm.top = 10.f; gm.bottom = h - 6.f;
        gm.xA = gm.pad + 4.f + prm[0]->getValue() * gm.segW;
        gm.xD = gm.xA + 4.f + prm[1]->getValue() * gm.segW;
        gm.xH = gm.xD + gm.holdW;
        gm.xR = gm.xH + 4.f + prm[3]->getValue() * gm.segW;
        return gm;
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        const auto accent = accent2 ? t.accent2 : t.accent;
        auto r = getLocalBounds().toFloat();
        g.setColour (t.bg); g.fillRoundedRectangle (r, 4.f);
        g.setColour (t.grid.brighter (0.15f));
        for (int x = 0; x < getWidth(); x += 16) g.drawVerticalLine (x, 0.f, (float) getHeight());
        for (int y = 0; y < getHeight(); y += 16) g.drawHorizontalLine (y, 0.f, (float) getWidth());

        const auto gm = geo();
        const float sus = prm[2]->getValue();
        const float yS = gm.bottom - sus * (gm.bottom - gm.top);
        auto expo = [] (float u, float k) { return (1.f - std::exp (-k * u)) / (1.f - std::exp (-k)); };

        juce::Path p; p.startNewSubPath (gm.pad, gm.bottom);
        const int steps = 24;
        for (int i = 1; i <= steps; ++i) { const float u = (float) i / steps; p.lineTo (gm.pad + (gm.xA - gm.pad) * u, gm.bottom - (gm.bottom - gm.top) * expo (u, 4.f)); }
        for (int i = 1; i <= steps; ++i) { const float u = (float) i / steps; p.lineTo (gm.xA + (gm.xD - gm.xA) * u, gm.top + (yS - gm.top) * expo (u, 5.f)); }
        p.lineTo (gm.xH, yS);
        for (int i = 1; i <= steps; ++i) { const float u = (float) i / steps; p.lineTo (gm.xH + (gm.xR - gm.xH) * u, yS + (gm.bottom - yS) * expo (u, 5.f)); }

        juce::Path fill (p); fill.lineTo (gm.xR, gm.bottom); fill.lineTo (gm.pad, gm.bottom); fill.closeSubPath();
        juce::ColourGradient grad (accent.withAlpha (0.30f), 0.f, gm.top, accent.withAlpha (0.02f), 0.f, gm.bottom, false);
        g.setGradientFill (grad); g.fillPath (fill);
        CyberLookAndFeel::glowPath (g, p, accent, 1.6f);

        // sustain hold marker
        g.setColour (accent.withAlpha (0.25f)); g.drawLine (gm.xD, yS, gm.xH, yS, 1.f);

        // handles
        const juce::Point<float> hp[3] { { gm.xA, gm.top }, { gm.xD, yS }, { gm.xR, gm.bottom } };
        for (int i = 0; i < 3; ++i)
        {
            const bool hot = i == activeHandle;
            g.setColour (accent.withAlpha (hot ? 0.5f : 0.2f)); g.fillEllipse (hp[i].x - 8.f, hp[i].y - 8.f, 16.f, 16.f);
            g.setColour (hot ? t.text : accent); g.fillEllipse (hp[i].x - 4.f, hp[i].y - 4.f, 8.f, 8.f);
        }
        // labels
        g.setFont (Theme::mono (8.f, true)); g.setColour (t.dim);
        auto fmt = [] (juce::RangedAudioParameter* pr)
        {
            const float v = pr->convertFrom0to1 (pr->getValue());
            return v < 1.f ? juce::String ((int) std::lround (v * 1000.f)) + "ms" : juce::String (v, 2) + "s";
        };
        g.drawText ("A " + fmt (prm[0]), 4, 1, 70, 10, juce::Justification::left);
        g.drawText ("D " + fmt (prm[1]), 74, 1, 70, 10, juce::Justification::left);
        g.drawText ("S " + juce::String ((int) (sus * 100)) + "%", 144, 1, 60, 10, juce::Justification::left);
        g.drawText ("R " + fmt (prm[3]), getWidth() - 70, 1, 66, 10, juce::Justification::right);
        g.setColour (accent.withAlpha (activeHandle >= 0 || isMouseOver() ? 0.9f : 0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.f, 1.f);
    }

    int nearestHandle (juce::Point<float> pt) const
    {
        const auto gm = geo();
        const float yS = gm.bottom - prm[2]->getValue() * (gm.bottom - gm.top);
        const juce::Point<float> hp[3] { { gm.xA, gm.top }, { gm.xD, yS }, { gm.xR, gm.bottom } };
        int best = 0; float bd = 1.0e9f;
        for (int i = 0; i < 3; ++i) { const float d = hp[i].getDistanceFrom (pt); if (d < bd) { bd = d; best = i; } }
        if (bd > 40.f) { best = pt.x < gm.xA + 4.f ? 0 : (pt.x < gm.xH ? 1 : 2); } // far away: pick by region
        return best;
    }

    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        activeHandle = nearestHandle (e.position);
        dragStart = e.position;
        for (int i = 0; i < 4; ++i) { startVal[i] = prm[i]->getValue(); prm[i]->beginChangeGesture(); }
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (activeHandle < 0) return;
        const auto gm = geo();
        const float dx = (e.position.x - dragStart.x) / gm.segW, dy = (dragStart.y - e.position.y) / (gm.bottom - gm.top);
        auto setN = [&] (int i, float v) { prm[i]->setValueNotifyingHost (juce::jlimit (0.f, 1.f, v)); };
        if (activeHandle == 0) setN (0, startVal[0] + dx);
        else if (activeHandle == 1) { setN (1, startVal[1] + dx); setN (2, startVal[2] + dy); }
        else setN (3, startVal[3] + dx);
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        for (auto* p : prm) p->endChangeGesture();
        activeHandle = -1; setMouseCursor (juce::MouseCursor::NormalCursor); repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int h = nearestHandle (e.position);
        auto rst = [&] (int i) { prm[i]->setValueNotifyingHost (prm[i]->getDefaultValue()); };
        if (h == 0) rst (0); else if (h == 1) { rst (1); rst (2); } else rst (3);
    }

private:
    [[maybe_unused]] CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf; bool accent2;
    juce::RangedAudioParameter* prm[4] {};
    float last[4] { -1, -1, -1, -1 }, startVal[4] {};
    int activeHandle = -1; juce::Point<float> dragStart;
};

// ---------------------------------------------------------------------------------------------
// Mini piano roll for the built-in MIDI clips. Shows the running playhead; drag it out to drop a
// .mid file on a DAW track (Ableton / Logic / FL / etc.).
// ---------------------------------------------------------------------------------------------
class ClipView : public juce::Component, private juce::Timer
{
public:
    ClipView (CyberpsychosisProcessor& p, CyberLookAndFeel& l) : proc (p), lnf (l) { startTimerHz (30); setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void timerCallback() override
    {
        const int sel = (int) std::lround (proc.apvts.getRawParameterValue (P::clipSel)->load());
        const bool play = proc.apvts.getRawParameterValue (P::clipPlay)->load() > 0.5f;
        const float beat = play ? proc.clipBeat.load() : -1.f;
        const int tr = (int) std::lround (proc.apvts.getRawParameterValue (P::clipTrans)->load());
        if (sel != clipIdx || play != playing || std::abs (beat - playBeat) > 1.0e-6f || tr != transpose) { clipIdx = sel; playing = play; playBeat = beat; transpose = tr; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        auto r = getLocalBounds().toFloat();
        g.setColour (t.bg); g.fillRoundedRectangle (r, 4.f);
        const auto& bank = cp::getClipBank();
        if (! juce::isPositiveAndBelow (clipIdx, (int) bank.size())) return;
        const auto& clip = bank[(size_t) clipIdx];
        const float w = (float) getWidth(), h = (float) getHeight();
        const double len = juce::jmax (1.0, clip.lengthBeats);

        // beat / bar grid
        for (int b = 0; b <= (int) len; ++b)
        {
            const float x = (float) (b / len) * w;
            g.setColour (t.grid.brighter (b % 4 == 0 ? 0.5f : 0.12f)); g.drawVerticalLine ((int) x, 0.f, h);
        }
        if (clip.notes.empty())
        {
            g.setFont (Theme::mono (10.f, true)); g.setColour (t.dim);
            g.drawText ("NO CLIP  //  PICK A RIFF, MELODY OR PAD ABOVE", getLocalBounds(), juce::Justification::centred);
        }
        else
        {
            const int lo = clip.lowest() + transpose - 1, hi = clip.highest() + transpose + 1;
            const float rowH = h / (float) juce::jmax (4, hi - lo + 1);
            // black-key shading
            for (int n = lo; n <= hi; ++n)
            {
                const int pc = ((n % 12) + 12) % 12;
                if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) { g.setColour (juce::Colours::white.withAlpha (0.025f)); g.fillRect (0.f, h - (float) (n - lo + 1) * rowH, w, rowH); }
            }
            for (const auto& n : clip.notes)
            {
                const int note = n.note + transpose;
                const float x = (float) (n.start / len) * w, nw = juce::jmax (2.f, (float) (n.length / len) * w - 1.f);
                const float y = h - (float) (note - lo + 1) * rowH;
                const bool active = playBeat >= 0.f && playBeat >= n.start && playBeat < n.start + n.length;
                const float velA = 0.45f + 0.55f * (float) n.vel / 127.f;
                g.setColour ((active ? t.accent2 : t.accent).withAlpha (velA));
                g.fillRoundedRectangle (x + 0.5f, y + 0.5f, nw, juce::jmax (1.f, rowH - 1.f), 1.5f);
                if (active) { g.setColour (t.accent2.withAlpha (0.35f)); g.fillRoundedRectangle (x - 1.f, y - 1.f, nw + 3.f, rowH + 2.f, 2.f); }
            }
        }
        // playhead
        if (playBeat >= 0.f)
        {
            const float x = (float) (playBeat / len) * w;
            g.setColour (t.accent2.withAlpha (0.25f)); g.fillRect (x - 3.f, 0.f, 6.f, h);
            g.setColour (t.accent2); g.drawVerticalLine ((int) x, 0.f, h);
        }
        // header strip
        g.setFont (Theme::mono (8.5f, true));
        g.setColour (t.accent2.withAlpha (0.9f));
        g.drawText (clip.category == "NONE" ? juce::String ("MIDI") : clip.category + " // " + juce::String ((int) len / 4) + " BAR" + (len >= 8 ? "S" : ""), 5, 2, 200, 10, juce::Justification::left);
        g.setColour (t.dim); g.drawText (dragArmed ? "DROPPING .MID ..." : "DRAG ME INTO YOUR DAW  >>", getWidth() - 170, 2, 166, 10, juce::Justification::right);
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0.f, w);
        g.setColour ((isMouseOver() ? t.accent2 : t.accent).withAlpha (isMouseOver() ? 0.9f : 0.45f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.f, 1.f);
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent&) override { dragArmed = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragArmed || e.getDistanceFromDragStart() < 8) return;
        const auto& bank = cp::getClipBank();
        if (! juce::isPositiveAndBelow (clipIdx, (int) bank.size()) || bank[(size_t) clipIdx].notes.empty()) return;
        dragArmed = true; repaint();
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Cyberpsychosis");
        const auto f = cp::exportClipToMidiFile (bank[(size_t) clipIdx], transpose, proc.currentBpm(), dir);
        if (f.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragArmed = false; repaint(); });
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (auto* p = proc.apvts.getParameter (P::clipPlay)) p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.f : 1.f);
    }

private:
    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf;
    int clipIdx = -1, transpose = 0; bool playing = false, dragArmed = false; float playBeat = -1.f;
};
