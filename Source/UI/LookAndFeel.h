#pragma once
#include <JuceHeader.h>
#include "Theme.h"

class CyberLookAndFeel : public juce::LookAndFeel_V4
{
public:
    Theme t = Theme::neon();

    CyberLookAndFeel() { apply(); }

    void setTheme (const Theme& newTheme) { t = newTheme; apply(); }

    void apply()
    {
        setColour (juce::ResizableWindow::backgroundColourId, t.bg);
        setColour (juce::Slider::textBoxTextColourId, t.text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, t.dim);
        setColour (juce::ComboBox::backgroundColourId, t.panel.brighter (0.05f));
        setColour (juce::ComboBox::textColourId, t.accent);
        setColour (juce::ComboBox::outlineColourId, t.panelBorder);
        setColour (juce::ComboBox::arrowColourId, t.accent);
        setColour (juce::PopupMenu::backgroundColourId, t.panel);
        setColour (juce::PopupMenu::textColourId, t.text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.25f));
        setColour (juce::PopupMenu::highlightedTextColourId, t.accent);
        setColour (juce::TextButton::buttonColourId, t.panel);
        setColour (juce::TextButton::buttonOnColourId, t.accent.withAlpha (0.3f));
        setColour (juce::TextButton::textColourOffId, t.accent);
        setColour (juce::TextButton::textColourOnId, t.text);
        setColour (juce::ToggleButton::textColourId, t.text);
        setColour (juce::ToggleButton::tickColourId, t.accent);
        setColour (juce::MidiKeyboardComponent::whiteNoteColourId, t.panel.brighter (0.15f));
        setColour (juce::MidiKeyboardComponent::blackNoteColourId, t.bg);
        setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, t.panelBorder);
        setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.8f));
        setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.3f));
        setColour (juce::MidiKeyboardComponent::textLabelColourId, t.dim);
        setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
        setColour (juce::BubbleComponent::backgroundColourId, t.panel);
        setColour (juce::BubbleComponent::outlineColourId, t.accent);
        setColour (juce::TooltipWindow::backgroundColourId, t.panel);
        setColour (juce::TooltipWindow::textColourId, t.text);
        setColour (juce::TooltipWindow::outlineColourId, t.accent);
    }

    juce::Font getLabelFont (juce::Label&) override { return Theme::mono (10.5f, true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return Theme::mono (11.f, true); }
    juce::Font getPopupMenuFont() override { return Theme::mono (12.f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return Theme::mono (11.f, true); }
    juce::Font getSliderPopupFont (juce::Slider&) override { return Theme::mono (11.f, true); }

    static void glowPath (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width)
    {
        g.setColour (c.withAlpha (0.12f)); g.strokePath (p, juce::PathStrokeType (width * 4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (width * 2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c);                   g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider& s) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
        const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
        bounds = bounds.withSizeKeepingCentre (size, size);
        const float r = size * 0.5f, cx = bounds.getCentreX(), cy = bounds.getCentreY();
        const float arcR = r - 3.f;
        const auto accent = s.getProperties().contains ("accent2") ? t.accent2 : t.accent;
        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float angle = startAngle + pos * (endAngle - startAngle);

        // track
        juce::Path track; track.addCentredArc (cx, cy, arcR, arcR, 0.f, startAngle, endAngle, true);
        g.setColour (t.panelBorder.brighter (0.1f)); g.strokePath (track, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // modulation range (Serum-style ring): dim band over the reachable span
        const auto& props = s.getProperties();
        const bool modulated = props.contains ("modNow");
        auto angleFor = [&] (float norm) { return startAngle + juce::jlimit (0.f, 1.f, norm) * (endAngle - startAngle); };
        if (modulated)
        {
            const float lo = angleFor ((float) props["modLo"]), hi = angleFor ((float) props["modHi"]);
            if (hi - lo > 0.01f)
            {
                juce::Path span; span.addCentredArc (cx, cy, arcR, arcR, 0.f, lo, hi, true);
                g.setColour (t.accent3.withAlpha (0.30f));
                g.strokePath (span, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        // value arc
        juce::Path val;
        if (bipolar) { const float mid = (startAngle + endAngle) * 0.5f; val.addCentredArc (cx, cy, arcR, arcR, 0.f, juce::jmin (mid, angle), juce::jmax (mid, angle), true); }
        else val.addCentredArc (cx, cy, arcR, arcR, 0.f, startAngle, angle, true);
        if (! val.isEmpty()) glowPath (g, val, accent, 3.f);

        // live modulation: bright arc from the knob value to where the modulation has pushed it right now
        if (modulated)
        {
            const float now = angleFor ((float) props["modNow"]);
            if (std::abs (now - angle) > 0.005f)
            {
                juce::Path live; live.addCentredArc (cx, cy, arcR, arcR, 0.f, juce::jmin (angle, now), juce::jmax (angle, now), true);
                glowPath (g, live, t.accent3, 3.f);
            }
            const float dx = cx + std::sin (now) * arcR, dy = cy - std::cos (now) * arcR;
            g.setColour (t.accent3.withAlpha (0.35f)); g.fillEllipse (dx - 5.f, dy - 5.f, 10.f, 10.f);
            g.setColour (t.accent3); g.fillEllipse (dx - 2.5f, dy - 2.5f, 5.f, 5.f);
        }

        // body
        const float bodyR = r * 0.62f;
        juce::ColourGradient grad (t.panel.brighter (0.25f), cx - bodyR * 0.4f, cy - bodyR * 0.4f, t.bg, cx + bodyR, cy + bodyR, true);
        g.setGradientFill (grad); g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2, bodyR * 2);
        g.setColour (t.panelBorder.brighter (0.3f)); g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2, bodyR * 2, 1.f);

        // pointer
        juce::Path ptr; ptr.startNewSubPath (cx + std::sin (angle) * bodyR * 0.35f, cy - std::cos (angle) * bodyR * 0.35f);
        ptr.lineTo (cx + std::sin (angle) * bodyR * 0.9f, cy - std::cos (angle) * bodyR * 0.9f);
        glowPath (g, ptr, accent, 2.f);

        if (s.isMouseOverOrDragging()) { g.setColour (accent.withAlpha (0.08f)); g.fillEllipse (bounds); }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const bool horiz = s.isHorizontal();
        auto track = horiz ? area.withSizeKeepingCentre (area.getWidth(), 4.f) : area.withSizeKeepingCentre (4.f, area.getHeight());
        g.setColour (t.panelBorder); g.fillRoundedRectangle (track, 2.f);
        juce::Rectangle<float> fill = horiz ? track.withRight (sliderPos) : track.withTop (sliderPos);
        g.setColour (t.accent.withAlpha (0.3f)); g.fillRoundedRectangle (fill.expanded (horiz ? 0.f : 2.f, horiz ? 2.f : 0.f), 3.f);
        g.setColour (t.accent); g.fillRoundedRectangle (fill, 2.f);
        auto thumb = horiz ? juce::Rectangle<float> (sliderPos - 4.f, track.getCentreY() - 7.f, 8.f, 14.f)
                           : juce::Rectangle<float> (track.getCentreX() - 7.f, sliderPos - 4.f, 14.f, 8.f);
        g.setColour (t.accent); g.fillRoundedRectangle (thumb, 2.f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (t.bg.brighter (0.04f)); g.fillRoundedRectangle (r, 3.f);
        g.setColour (box.isMouseOver() || box.isPopupActive() ? t.accent : t.panelBorder.brighter (0.2f)); g.drawRoundedRectangle (r, 3.f, 1.f);
        juce::Path tri; const float ax = (float) w - 11.f, ay = (float) h * 0.5f;
        tri.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
        g.setColour (t.accent); g.fillPath (tri);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 22, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.f);
        const bool on = b.getToggleState();
        const auto accent = b.getProperties().contains ("accent2") ? t.accent2 : t.accent;
        g.setColour (on ? accent.withAlpha (0.18f) : t.bg.brighter (0.03f)); g.fillRoundedRectangle (r, 3.f);
        g.setColour (on ? accent : (hover ? t.dim.brighter (0.3f) : t.panelBorder.brighter (0.2f))); g.drawRoundedRectangle (r, 3.f, 1.f);
        if (on) { g.setColour (accent.withAlpha (0.35f)); g.drawRoundedRectangle (r.expanded (1.5f), 4.f, 1.5f); }
        // LED
        const float led = 6.f; auto ledR = juce::Rectangle<float> (r.getX() + 6.f, r.getCentreY() - led * 0.5f, led, led);
        g.setColour (on ? accent : t.panelBorder.brighter (0.3f)); g.fillEllipse (ledR);
        if (on) { g.setColour (accent.withAlpha (0.4f)); g.fillEllipse (ledR.expanded (2.5f)); }
        g.setColour (on ? t.text : t.dim); g.setFont (Theme::mono (10.f, true));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (16.f).toNearestInt(), juce::Justification::centredLeft);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.f);
        const bool danger = b.getProperties().contains ("danger");
        const auto accent = danger ? t.danger : (b.getProperties().contains ("accent2") ? t.accent2 : t.accent);
        const bool on = b.getToggleState();
        g.setColour (down || on ? accent.withAlpha (0.3f) : (hover ? accent.withAlpha (0.12f) : t.bg.brighter (0.04f)));
        g.fillRoundedRectangle (r, 3.f);
        g.setColour (hover || on ? accent : accent.withAlpha (0.6f)); g.drawRoundedRectangle (r, 3.f, 1.f);
        if (hover || on) { g.setColour (accent.withAlpha (0.25f)); g.drawRoundedRectangle (r.expanded (1.5f), 4.f, 1.5f); }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        const bool danger = b.getProperties().contains ("danger");
        g.setColour (danger ? t.danger : (b.getToggleState() ? t.text : t.accent));
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (t.panel);
        g.setColour (t.accent.withAlpha (0.6f)); g.drawRect (0, 0, w, h, 1);
    }

    void drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&, const juce::Rectangle<float>& body) override
    {
        g.setColour (t.panel); g.fillRoundedRectangle (body, 3.f);
        g.setColour (t.accent); g.drawRoundedRectangle (body, 3.f, 1.f);
    }
};
