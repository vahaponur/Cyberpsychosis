#pragma once
#include <JuceHeader.h>

struct Theme
{
    juce::Colour bg, panel, panelBorder, grid, accent, accent2, accent3, text, dim, danger;

    // NEON: Night City palette -> cyan + Cyberpunk-2077 yellow (#FCEE0A) + a hot-pink highlight.
    static Theme neon()
    {
        return { juce::Colour (0xff07080f), juce::Colour (0xff0c0f1c), juce::Colour (0xff1c2238), juce::Colour (0xff11152a),
                 juce::Colour (0xff00f0ff), juce::Colour (0xfffcee0a), juce::Colour (0xffff2bd6), juce::Colour (0xffe8f0ff),
                 juce::Colour (0xff6a7490), juce::Colour (0xffff3860) };
    }
    static Theme hell()
    {
        return { juce::Colour (0xff0a0404), juce::Colour (0xff150808), juce::Colour (0xff3a0f0f), juce::Colour (0xff1e0909),
                 juce::Colour (0xffff3b1f), juce::Colour (0xffffb000), juce::Colour (0xff9aff00), juce::Colour (0xffffe1d6),
                 juce::Colour (0xff7a4a40), juce::Colour (0xffff0040) };
    }

    static juce::Font mono (float size, bool bold = false)
    {
       #if JUCE_MAC
        const juce::String face ("Menlo");
       #elif JUCE_WINDOWS
        const juce::String face ("Consolas");
       #else
        const juce::String face (juce::Font::getDefaultMonospacedFontName());
       #endif
        return juce::Font (juce::FontOptions (face, size, bold ? juce::Font::bold : juce::Font::plain));
    }

    // Diagonal hazard stripes (Cyberpunk "caution tape" motif), clipped to `r`.
    static void hazardStripes (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float alpha = 0.35f, float pitch = 14.f)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (r.toNearestInt());
        g.setColour (c.withAlpha (alpha));
        for (float x = r.getX() - r.getHeight(); x < r.getRight() + r.getHeight(); x += pitch)
        {
            juce::Path p;
            p.addQuadrilateral (x, r.getBottom(), x + pitch * 0.5f, r.getBottom(), x + pitch * 0.5f + r.getHeight(), r.getY(), x + r.getHeight(), r.getY());
            g.fillPath (p);
        }
    }
};
