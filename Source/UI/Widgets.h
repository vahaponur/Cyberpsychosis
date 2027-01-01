#pragma once
#include <JuceHeader.h>
#include "LookAndFeel.h"
#include "../PluginProcessor.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Rotary knob + caption + attachment. Optionally shows a live modulation ring (see setModulation).
class Knob : public juce::Component, private juce::Timer
{
public:
    enum class ModMode { Add, Octaves, Multiply };

    Knob (APVTS& s, const juce::String& id, const juce::String& caption, bool accent2 = false)
    {
        param = s.getParameter (id);
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setPopupDisplayEnabled (true, true, nullptr);
        if (accent2) slider.getProperties().set ("accent2", true);
        addAndMakeVisible (slider);
        label.setText (caption, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);
        att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
        if (auto* p = s.getParameter (id)) slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromBottom (14));
        slider.setBounds (r);
    }

    // Animate this knob with the processor's live modulation for destination `dest` (index into cp::ModSums).
    // Add: value + offset, Octaves: value * 2^offset, Multiply: value * (1 + offset).
    Knob& setModulation (CyberpsychosisProcessor& p, int dest, ModMode m)
    {
        proc = &p; modDest = dest; mode = m;
        startTimerHz (30);
        return *this;
    }

    void timerCallback() override
    {
        if (proc == nullptr || param == nullptr) return;
        const float base = (float) slider.getValue();
        const float now = proc->mod.now[(size_t) modDest].load(), span = proc->mod.span[(size_t) modDest].load();
        auto applied = [&] (float off)
        {
            switch (mode)
            {
                case ModMode::Octaves:  return base * std::exp2 (off);
                case ModMode::Multiply: return base * (1.f + off);
                case ModMode::Add:      return base + off;
            }
            return base + off;
        };
        auto norm = [&] (float v) { return param->convertTo0to1 (juce::jlimit ((float) slider.getMinimum(), (float) slider.getMaximum(), v)); };
        const float nLo = norm (applied (-span)), nHi = norm (applied (span)), nNow = norm (applied (now));
        auto& props = slider.getProperties();
        if (span < 1.0e-4f)
        {
            if (props.contains ("modNow")) { props.remove ("modNow"); props.remove ("modLo"); props.remove ("modHi"); slider.repaint(); }
            return;
        }
        if (std::abs (nNow - lastNow) > 0.002f || std::abs (nLo - lastLo) > 0.002f || std::abs (nHi - lastHi) > 0.002f || ! props.contains ("modNow"))
        {
            lastNow = nNow; lastLo = nLo; lastHi = nHi;
            props.set ("modLo", juce::jmin (nLo, nHi)); props.set ("modHi", juce::jmax (nLo, nHi)); props.set ("modNow", nNow);
            slider.repaint();
        }
    }

    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> att;

private:
    juce::RangedAudioParameter* param = nullptr;
    CyberpsychosisProcessor* proc = nullptr;
    int modDest = 0; ModMode mode = ModMode::Add;
    float lastNow = -1.f, lastLo = -1.f, lastHi = -1.f;
};

class Choice : public juce::Component
{
public:
    Choice (APVTS& s, const juce::String& id, const juce::String& caption = {})
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            box.addItemList (p->choices, 1);
        addAndMakeVisible (box);
        att = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
        if (caption.isNotEmpty())
        {
            label.setText (caption, juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            addAndMakeVisible (label);
            hasLabel = true;
        }
    }
    void resized() override
    {
        auto r = getLocalBounds();
        if (hasLabel) label.setBounds (r.removeFromBottom (14));
        box.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (24, r.getHeight())));
    }
    juce::ComboBox box; juce::Label label; bool hasLabel = false;
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

class Toggle : public juce::Component
{
public:
    Toggle (APVTS& s, const juce::String& id, const juce::String& text, bool accent2 = false)
    {
        button.setButtonText (text);
        if (accent2) button.getProperties().set ("accent2", true);
        addAndMakeVisible (button);
        att = std::make_unique<APVTS::ButtonAttachment> (s, id, button);
    }
    void resized() override { button.setBounds (getLocalBounds().withSizeKeepingCentre (getWidth(), juce::jmin (24, getHeight()))); }
    juce::ToggleButton button;
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

// Framed section with a neon title.
class Panel : public juce::Component
{
public:
    Panel (CyberLookAndFeel& l, juce::String titleText, bool alt = false) : lnf (l), title (std::move (titleText)), accent2 (alt) {}
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (8).withTrimmedTop (18); }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        auto r = getLocalBounds().toFloat().reduced (1.f);
        const auto accent = accent2 ? t.accent2 : t.accent;
        g.setColour (t.panel); g.fillRoundedRectangle (r, 5.f);
        g.setColour (t.panelBorder); g.drawRoundedRectangle (r, 5.f, 1.f);
        // corner brackets
        g.setColour (accent.withAlpha (0.9f));
        const float c = 10.f;
        for (int i = 0; i < 4; ++i)
        {
            const float x = (i & 1) ? r.getRight() : r.getX(), y = (i & 2) ? r.getBottom() : r.getY();
            const float dx = (i & 1) ? -c : c, dy = (i & 2) ? -c : c;
            g.drawLine (x, y, x + dx, y, 1.5f); g.drawLine (x, y, x, y + dy, 1.5f);
        }
        // title
        g.setFont (Theme::mono (11.f, true));
        g.setColour (accent.withAlpha (0.25f)); g.drawText (title, 11, 5, getWidth() - 20, 14, juce::Justification::centredLeft);
        g.setColour (accent); g.drawText (title, 10, 4, getWidth() - 20, 14, juce::Justification::centredLeft);
        const int tw = (int) juce::GlyphArrangement::getStringWidth (Theme::mono (11.f, true), title);
        g.setColour (accent.withAlpha (0.35f)); g.drawLine (16.f + (float) tw, 11.f, r.getRight() - 14.f, 11.f, 1.f);
    }
    CyberLookAndFeel& lnf; juce::String title; bool accent2;
};

// 16-step pattern buttons with running-step highlight.
class StepSeq : public juce::Component, private juce::Timer
{
public:
    StepSeq (CyberpsychosisProcessor& p, CyberLookAndFeel& l) : proc (p), lnf (l)
    {
        for (int i = 0; i < 16; ++i)
        {
            auto* b = buttons.add (new juce::TextButton (juce::String (i + 1)));
            b->setClickingTogglesState (true);
            if (i % 4 == 0) b->getProperties().set ("accent2", true);
            addAndMakeVisible (b);
            atts.add (new APVTS::ButtonAttachment (p.apvts, P::arpStep (i), *b));
        }
        startTimerHz (40);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        const int w = r.getWidth() / 16;
        for (int i = 0; i < 16; ++i) buttons[i]->setBounds (r.removeFromLeft (w).reduced (2, 0));
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (step >= 0 && step < 16)
        {
            auto b = buttons[step]->getBounds().toFloat().expanded (1.f);
            g.setColour (lnf.t.accent3.withAlpha (0.25f)); g.fillRoundedRectangle (b, 3.f);
            g.setColour (lnf.t.accent3); g.drawRoundedRectangle (b, 3.f, 1.5f);
        }
    }
    void timerCallback() override
    {
        const int s = proc.arpStep.load();
        if (s != step) { step = s; repaint(); }
    }
    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<APVTS::ButtonAttachment> atts;
    int step = -1;
};

// CRT oscilloscope + spectrum with phosphor persistence.
class Scope : public juce::Component, private juce::Timer
{
public:
    Scope (CyberpsychosisProcessor& p, CyberLookAndFeel& l) : proc (p), lnf (l), fft (11), window (2048, juce::dsp::WindowingFunction<float>::hann)
    {
        fftData.assign (4096, 0.f); spectrum.assign (256, 0.f);
        startTimerHz (50);
    }

    void timerCallback() override
    {
        proc.pullScope (samples);
        // spectrum
        std::fill (fftData.begin(), fftData.end(), 0.f);
        std::copy (samples.begin(), samples.end(), fftData.begin());
        window.multiplyWithWindowingTable (fftData.data(), 2048);
        fft.performFrequencyOnlyForwardTransform (fftData.data());
        const int bins = (int) spectrum.size();
        for (int i = 0; i < bins; ++i)
        {
            const float f0 = std::pow ((float) i / (float) bins, 2.5f), f1 = std::pow ((float) (i + 1) / (float) bins, 2.5f);
            int b0 = juce::jlimit (1, 1023, (int) (f0 * 1024)), b1 = juce::jlimit (b0 + 1, 1024, (int) (f1 * 1024));
            float mx = 0.f; for (int b = b0; b < b1; ++b) mx = juce::jmax (mx, fftData[(size_t) b]);
            const float db = juce::Decibels::gainToDecibels (mx / 256.f + 1.0e-6f);
            const float v = juce::jlimit (0.f, 1.f, (db + 72.f) / 72.f);
            spectrum[(size_t) i] = v > spectrum[(size_t) i] ? v : spectrum[(size_t) i] * 0.82f + v * 0.18f;
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        auto r = getLocalBounds().toFloat();
        if (canvas.isNull() || canvas.getWidth() != getWidth() || canvas.getHeight() != getHeight())
            canvas = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);

        {
            juce::Graphics c (canvas);
            c.setColour (t.bg.withAlpha (0.35f)); c.fillAll(); // phosphor fade
            const int w = getWidth(), h = getHeight();

            // spectrum bars
            const int bins = (int) spectrum.size();
            const float bw = (float) w / (float) bins;
            for (int i = 0; i < bins; ++i)
            {
                const float v = spectrum[(size_t) i];
                const float bh = v * (float) h * 0.9f;
                c.setColour (t.accent2.withAlpha (0.10f + v * 0.35f));
                c.fillRect ((float) i * bw, (float) h - bh, juce::jmax (1.f, bw - 1.f), bh);
            }

            // waveform (trigger at rising zero crossing)
            if (! samples.empty())
            {
                const int n = (int) samples.size();
                int start = 0;
                for (int i = 512; i < n - w - 1 && i < n - 1; ++i) if (samples[(size_t) i] <= 0.f && samples[(size_t) i + 1] > 0.f) { start = i; break; }
                const int len = juce::jmin (n - start, 1024);
                juce::Path p;
                for (int x = 0; x < w; ++x)
                {
                    const int idx = start + (int) ((float) x / (float) w * (float) len);
                    const float y = (float) h * 0.5f - juce::jlimit (-1.f, 1.f, samples[(size_t) juce::jmin (n - 1, idx)]) * (float) h * 0.42f;
                    if (x == 0) p.startNewSubPath (0.f, y); else p.lineTo ((float) x, y);
                }
                CyberLookAndFeel::glowPath (c, p, t.accent, 1.6f);
            }
        }
        g.setColour (t.bg); g.fillRoundedRectangle (r, 4.f);
        // grid
        g.setColour (t.grid.brighter (0.15f));
        for (int x = 0; x < getWidth(); x += 20) g.drawVerticalLine (x, 0.f, (float) getHeight());
        for (int y = 0; y < getHeight(); y += 20) g.drawHorizontalLine (y, 0.f, (float) getWidth());
        g.drawImageAt (canvas, 0, 0);
        // scanlines + vignette
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0.f, (float) getWidth());
        g.setColour (t.accent.withAlpha (0.5f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.f, 1.f);
        g.setFont (Theme::mono (9.f, true)); g.setColour (t.accent.withAlpha (0.7f));
        g.drawText ("SCOPE // SPECTRUM", 6, 3, 160, 12, juce::Justification::centredLeft);
    }

    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf;
    juce::dsp::FFT fft; juce::dsp::WindowingFunction<float> window;
    std::vector<float> samples, fftData, spectrum;
    juce::Image canvas;
};

class Meter : public juce::Component, private juce::Timer
{
public:
    Meter (CyberpsychosisProcessor& p, CyberLookAndFeel& laf) : proc (p), lnf (laf) { startTimerHz (30); }
    void timerCallback() override { l = proc.levelL.load(); r = proc.levelR.load(); voices = proc.activeVoices.load(); repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto& t = lnf.t;
        auto area = getLocalBounds().toFloat();
        auto bars = area.withTrimmedBottom (16.f);
        const float bw = bars.getWidth() / 2.f - 3.f;
        auto draw = [&] (float v, juce::Rectangle<float> b)
        {
            g.setColour (t.bg.brighter (0.03f)); g.fillRoundedRectangle (b, 2.f);
            const float db = juce::Decibels::gainToDecibels (v + 1.0e-5f);
            const float h = juce::jlimit (0.f, 1.f, (db + 48.f) / 48.f) * b.getHeight();
            auto f = b.withTop (b.getBottom() - h);
            juce::ColourGradient grad (t.accent, 0, b.getBottom(), t.danger, 0, b.getY(), false);
            grad.addColour (0.75, t.accent3);
            g.setGradientFill (grad); g.fillRoundedRectangle (f, 2.f);
            g.setColour (t.panelBorder); g.drawRoundedRectangle (b, 2.f, 1.f);
        };
        draw (l, bars.removeFromLeft (bw)); bars.removeFromLeft (6.f); draw (r, bars.removeFromLeft (bw));
        g.setColour (t.dim); g.setFont (Theme::mono (9.f, true));
        g.drawText ((getWidth() < 60 ? "V" : "VOICES ") + juce::String (voices), area.removeFromBottom (14.f).toNearestInt(), juce::Justification::centred);
    }
    CyberpsychosisProcessor& proc; CyberLookAndFeel& lnf; float l = 0, r = 0; int voices = 0;
};
