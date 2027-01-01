#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace cp
{
    struct LFO
    {
        float phase = 0.f, inc = 0.f;
        float held = 0.f, target = 0.f, smooth = 0.f;
        juce::Random rng;

        void setRate (float hz, float sr) noexcept { inc = hz / sr; }
        void reset() noexcept { phase = 0.f; held = rng.nextFloat() * 2.f - 1.f; target = held; }

        // wave: 0 sine 1 tri 2 saw 3 square 4 S&H 5 drift
        inline float process (int wave) noexcept
        {
            phase += inc;
            bool wrapped = false;
            if (phase >= 1.f) { phase -= 1.f; wrapped = true; }
            switch (wave)
            {
                case 0: return std::sin (phase * juce::MathConstants<float>::twoPi);
                case 1: return 4.f * std::abs (phase - 0.5f) - 1.f;
                case 2: return 1.f - 2.f * phase;
                case 3: return phase < 0.5f ? 1.f : -1.f;
                case 4: if (wrapped) held = rng.nextFloat() * 2.f - 1.f; return held;
                default:
                    if (wrapped) target = rng.nextFloat() * 2.f - 1.f;
                    smooth += (target - smooth) * juce::jmin (1.f, inc * 8.f);
                    return smooth;
            }
        }
    };
}
