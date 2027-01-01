#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace cp
{
    enum class Wave { Saw = 0, Pulse, Tri, Sine, Razor, Noise };

    // Single anti-aliased (PolyBLEP) oscillator with phase-modulation input and hard-sync output.
    struct Oscillator
    {
        float phase = 0.f;   // 0..1
        float inc   = 0.f;
        float triState = 0.f;
        uint32_t rng = 0x9E3779B9u;

        void setFrequency (float hz, float sr) noexcept { inc = juce::jlimit (0.f, 0.49f, hz / sr); }
        void resetPhase (float p) noexcept { phase = p; triState = 0.f; }

        static inline float polyBlep (float t, float dt) noexcept
        {
            if (t < dt)       { t /= dt; return t + t - t * t - 1.f; }
            if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
            return 0.f;
        }

        inline float noise() noexcept
        {
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            return (float) (rng & 0xFFFFFF) / 8388608.f - 1.f;
        }

        // pm: phase modulation offset (cycles). wrapped: set true when phase wraps this sample (for sync master).
        inline float process (Wave w, float shape, float pm, bool& wrapped) noexcept
        {
            wrapped = false;
            phase += inc;
            if (phase >= 1.f) { phase -= 1.f; wrapped = true; }

            float t = phase + pm;
            t -= std::floor (t);
            const float dt = juce::jmax (inc, 1.0e-5f);
            float out = 0.f;

            switch (w)
            {
                case Wave::Saw:
                {
                    out = 2.f * t - 1.f - polyBlep (t, dt);
                    // shape: tilt toward brighter "ramp fold"
                    if (shape > 0.5f) { const float k = (shape - 0.5f) * 2.f; out = out * (1.f - k) + k * std::tanh (out * 3.f) * 1.2f; }
                    break;
                }
                case Wave::Pulse:
                {
                    const float pw = juce::jlimit (0.05f, 0.95f, shape);
                    float t2 = t + pw; t2 -= std::floor (t2);
                    out = (t < pw ? 1.f : -1.f) - polyBlep (t, dt) + polyBlep (t2, dt);
                    out += (2.f * pw - 1.f) * -1.f; // dc compensation
                    break;
                }
                case Wave::Tri:
                {
                    // integrate a blep square -> triangle; shape skews the duty
                    const float pw = juce::jlimit (0.1f, 0.9f, shape);
                    float t2 = t + pw; t2 -= std::floor (t2);
                    const float sq = (t < pw ? 1.f : -1.f) - polyBlep (t, dt) + polyBlep (t2, dt);
                    triState = triState * 0.999f + sq * dt * 4.f;
                    out = juce::jlimit (-1.2f, 1.2f, triState);
                    break;
                }
                case Wave::Sine:
                {
                    const float fb = shape * 1.5f; // sine with self phase feedback -> growls
                    out = std::sin (juce::MathConstants<float>::twoPi * t + fb * std::sin (juce::MathConstants<float>::twoPi * t));
                    break;
                }
                case Wave::Razor:
                {
                    // folded saw: harsh, metallic, lots of upper harmonics
                    const float saw = 2.f * t - 1.f - polyBlep (t, dt);
                    const float k = 1.f + shape * 5.f;
                    out = std::sin (saw * k * juce::MathConstants<float>::halfPi);
                    break;
                }
                case Wave::Noise:
                default:
                    out = noise();
                    break;
            }
            return out;
        }
    };

    // Unison group: up to 7 detuned/spread oscillators of the same wave.
    struct UnisonOsc
    {
        static constexpr int maxVoices = 7;
        Oscillator osc[maxVoices];
        float panL[maxVoices] {}, panR[maxVoices] {};
        float detuneRatio[maxVoices] {};
        int count = 1;

        void reset (juce::Random& r)
        {
            for (auto& o : osc) { o.resetPhase (r.nextFloat()); o.rng = (uint32_t) r.nextInt() | 1u; }
        }

        void configure (int n, float detune, float spread)
        {
            count = juce::jlimit (1, maxVoices, n);
            for (int i = 0; i < count; ++i)
            {
                const float pos = count == 1 ? 0.f : (float) i / (float) (count - 1) * 2.f - 1.f; // -1..1
                const float cents = pos * detune * 60.f;
                detuneRatio[i] = std::pow (2.f, cents / 1200.f);
                const float pan = pos * spread; // -1..1
                panL[i] = std::cos ((pan + 1.f) * 0.25f * juce::MathConstants<float>::pi);
                panR[i] = std::sin ((pan + 1.f) * 0.25f * juce::MathConstants<float>::pi);
            }
        }

        void setFrequency (float hz, float sr)
        {
            for (int i = 0; i < count; ++i) osc[i].setFrequency (hz * detuneRatio[i], sr);
        }

        // Renders into L/R. Returns the centre voice output (for FM / sync). centerWrapped reports sync wrap.
        inline float process (Wave w, float shape, float pm, bool syncReset, float& outL, float& outR, bool& centerWrapped) noexcept
        {
            const float norm = 1.f / std::sqrt ((float) count);
            float l = 0.f, r = 0.f, centre = 0.f;
            const int centreIdx = count / 2;
            for (int i = 0; i < count; ++i)
            {
                if (syncReset) osc[i].resetPhase (0.f);
                bool wr = false;
                const float s = osc[i].process (w, shape, pm, wr);
                if (i == centreIdx) { centre = s; centerWrapped = wr; }
                l += s * panL[i];
                r += s * panR[i];
            }
            outL = l * norm; outR = r * norm;
            return centre;
        }
    };
}
