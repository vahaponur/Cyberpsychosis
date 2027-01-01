#pragma once
#include <cmath>

namespace cp
{
    // Exponential ADSR (after Nigel Redmon).
    struct ADSR
    {
        enum Stage { Idle, Attack, Decay, Sustain, Release };
        Stage stage = Idle;
        float out = 0.f;
        float aCoef = 0.f, aBase = 0.f, dCoef = 0.f, dBase = 0.f, rCoef = 0.f, rBase = 0.f, sus = 1.f;
        float sr = 48000.f;

        void prepare (float sampleRate) { sr = sampleRate; }

        static float coef (float rate, float ratio) noexcept
        {
            return rate <= 0.f ? 0.f : std::exp (-std::log ((1.f + ratio) / ratio) / rate);
        }

        void set (float a, float d, float s, float r) noexcept
        {
            const float ar = 0.3f, dr = 0.0001f;
            const float as = a * sr, ds = d * sr, rs = r * sr;
            aCoef = coef (as, ar); aBase = (1.f + ar) * (1.f - aCoef);
            dCoef = coef (ds, dr); dBase = (s - dr) * (1.f - dCoef);
            rCoef = coef (rs, dr); rBase = -dr * (1.f - rCoef);
            sus = s;
        }

        void noteOn() noexcept { stage = Attack; }
        void noteOff() noexcept { if (stage != Idle) stage = Release; }
        void kill() noexcept { stage = Idle; out = 0.f; }
        bool active() const noexcept { return stage != Idle; }

        inline float process() noexcept
        {
            switch (stage)
            {
                case Attack:
                    out = aBase + out * aCoef;
                    if (out >= 1.f) { out = 1.f; stage = Decay; }
                    break;
                case Decay:
                    out = dBase + out * dCoef;
                    if (out <= sus) { out = sus; stage = Sustain; }
                    break;
                case Sustain:
                    out = sus;
                    break;
                case Release:
                    out = rBase + out * rCoef;
                    if (out <= 0.0001f) { out = 0.f; stage = Idle; }
                    break;
                case Idle: default: break;
            }
            return out;
        }
    };
}
