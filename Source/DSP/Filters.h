#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace cp
{
    // Zavalishin-style TPT 4-pole ladder with tanh saturation. k: 0..4 (self-osc near 4).
    struct Ladder
    {
        float s[4] {};
        void reset() { for (auto& v : s) v = 0.f; }

        inline float process (float x, float g, float k, float drive, bool twoPole) noexcept
        {
            const float G = g / (1.f + g);
            const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            const float S = (1.f - G) * (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]);
            float u = (x - k * S) / (1.f + k * G4);
            const float d = 1.f + drive * 6.f;
            u = std::tanh (u * d) / d;
            float y = u, y2 = 0.f;
            for (int i = 0; i < 4; ++i)
            {
                const float v = (y - s[i]) * G;
                const float o = v + s[i];
                s[i] = o + v;
                y = o;
                if (i == 1) y2 = o;
            }
            const float out = twoPole ? y2 : y;
            return out * (1.f + k * 0.3f); // compensate bass loss with resonance
        }
    };

    // Cytomic / Andy Simper state variable filter (TPT).
    struct SVF
    {
        float ic1 = 0.f, ic2 = 0.f;
        void reset() { ic1 = ic2 = 0.f; }

        enum Mode { LP, HP, BP, Notch };

        inline float process (float x, float g, float res, Mode mode, float drive) noexcept
        {
            const float k = 2.f - 1.98f * juce::jlimit (0.f, 1.f, res);
            const float a1 = 1.f / (1.f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;
            const float d = 1.f + drive * 5.f;
            x = std::tanh (x * d) / d;
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1;
            ic2 = 2.f * v2 - ic2;
            switch (mode)
            {
                case LP: return v2;
                case HP: return x - k * v1 - v2;
                case BP: return v1;
                case Notch: default: return x - k * v1;
            }
        }
    };

    // Polivoks-flavoured: SVF LP with hard nonlinearity in the feedback path -> screaming, unstable-feeling.
    struct Polivoks
    {
        SVF svf;
        float fb = 0.f;
        void reset() { svf.reset(); fb = 0.f; }
        inline float process (float x, float g, float res, float drive) noexcept
        {
            const float in = x - fb * res * 1.2f;
            float y = svf.process (in, g, res * 0.8f, SVF::LP, drive + 0.3f);
            y = std::tanh (y * (1.5f + drive * 4.f));
            fb = y;
            return y;
        }
    };

    struct VoiceFilter
    {
        Ladder ladder; SVF svf; Polivoks poli;
        float sr = 48000.f;
        void prepare (float sampleRate) { sr = sampleRate; reset(); }
        void reset() { ladder.reset(); svf.reset(); poli.reset(); }

        inline float process (float x, int type, float cutoffHz, float res, float drive) noexcept
        {
            cutoffHz = juce::jlimit (20.f, juce::jmin (20000.f, sr * 0.45f), cutoffHz);
            const float g = std::tan (juce::MathConstants<float>::pi * cutoffHz / sr);
            switch (type)
            {
                case 0: return ladder.process (x, g, res * 4.1f, drive, false);
                case 1: return ladder.process (x, g, res * 4.1f, drive, true);
                case 2: return svf.process (x, g, res, SVF::LP, drive);
                case 3: return svf.process (x, g, res, SVF::HP, drive);
                case 4: return svf.process (x, g, res, SVF::BP, drive) * 2.f;
                case 5: return svf.process (x, g, res, SVF::Notch, drive);
                default: return poli.process (x, g, res, drive);
            }
        }
    };
}
