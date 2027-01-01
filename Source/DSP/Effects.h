#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace cp
{
    struct OnePole
    {
        float z = 0.f;
        inline float lp (float x, float c) noexcept { z += (x - z) * c; return z; }
    };

    inline float lpCoef (float hz, float sr) noexcept
    {
        return 1.f - std::exp (-juce::MathConstants<float>::twoPi * juce::jlimit (10.f, sr * 0.45f, hz) / sr);
    }

    // Multi-mode distortion with 2x oversampling, tone and signal-level gate ("chainsaw" behaviour).
    struct Distortion
    {
        std::unique_ptr<juce::dsp::Oversampling<float>> os;
        OnePole toneLP[2], toneHP[2], tapePre[2], tapePost[2];
        float env = 0.f, sr = 48000.f, osr = 96000.f;

        void prepare (double sampleRate, int maxBlock)
        {
            sr = (float) sampleRate; osr = sr * 2.f;
            os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
            os->initProcessing ((size_t) maxBlock);
            os->reset();
            env = 0.f;
        }

        static inline float shape (float x, int mode, float d) noexcept
        {
            const float g = 1.f + d * d * 40.f;
            switch (mode)
            {
                case 0: // TUBE: asymmetric tanh
                {
                    const float x2 = g * x + 0.15f * d;
                    return std::tanh (x2) - std::tanh (0.15f * d);
                }
                case 1: // STARVE: hard clip + dead zone (gated fizz)
                {
                    float y = juce::jlimit (-1.f, 1.f, g * x);
                    const float dz = 0.05f + d * 0.35f;
                    const float a = std::abs (y);
                    return a < dz ? 0.f : (y > 0 ? 1.f : -1.f) * (a - dz) / (1.f - dz);
                }
                case 2: // TAPE: soft saturation
                {
                    const float x2 = (1.f + d * 8.f) * x;
                    return x2 / (1.f + std::abs (x2)) * 1.3f;
                }
                case 3: // FUZZ
                {
                    const float x2 = g * 1.5f * x + 0.25f * d;
                    const float y = (x2 >= 0.f ? 1.f : -1.f) * (1.f - std::exp (-std::abs (x2)));
                    return y - (1.f - std::exp (-0.25f * d));
                }
                case 4: // FOLD
                {
                    const float x2 = (1.f + d * 6.f) * x;
                    return std::sin (x2 * juce::MathConstants<float>::halfPi);
                }
                default: // CHAINSAW: fold -> tube, brutal
                {
                    const float f = std::sin ((1.f + d * 4.f) * x * juce::MathConstants<float>::halfPi);
                    return std::tanh ((1.f + d * 12.f) * f);
                }
            }
        }

        void process (juce::AudioBuffer<float>& buf, int mode, float drive, float tone, float mix, float gate)
        {
            if (drive <= 0.0005f || mix <= 0.0005f) return;
            const int n = buf.getNumSamples();
            juce::dsp::AudioBlock<float> block (buf);
            auto up = os->processSamplesUp (block);
            const int un = (int) up.getNumSamples();

            // tone: <0.5 darkens (LP), >0.5 thins/brightens (HP)
            const float lpHz = tone < 0.5f ? juce::jmap (tone, 0.f, 0.5f, 600.f, 18000.f) : 18000.f;
            const float hpHz = tone > 0.5f ? juce::jmap (tone, 0.5f, 1.f, 20.f, 1500.f) : 20.f;
            const float lpc = lpCoef (lpHz, osr), hpc = lpCoef (hpHz, osr);
            const float tapeC = lpCoef (7000.f, osr);
            const float envA = 1.f - std::exp (-1.f / (0.002f * osr)), envR = 1.f - std::exp (-1.f / (0.12f * osr));

            for (int i = 0; i < un; ++i)
            {
                float in = 0.f;
                for (int ch = 0; ch < (int) up.getNumChannels(); ++ch) in = juce::jmax (in, std::abs (up.getSample (ch, i)));
                env += (in - env) * (in > env ? envA : envR);
                const float open = juce::jlimit (0.f, 1.f, env * 3.f); // louder input -> distortion opens
                const float wetAmt = mix * ((1.f - gate) + gate * open * open);

                for (int ch = 0; ch < (int) up.getNumChannels(); ++ch)
                {
                    float x = up.getSample (ch, i);
                    float y = x;
                    if (mode == 2) y = y + 0.6f * (y - tapePre[ch].lp (y, tapeC)); // pre-emphasis
                    y = shape (y, mode, drive);
                    if (mode == 2) y = tapePost[ch].lp (y, tapeC);
                    y = toneLP[ch].lp (y, lpc);
                    y = y - toneHP[ch].lp (y, hpc);
                    up.setSample (ch, i, x + (y * 0.7f - x) * wetAmt);
                }
            }
            os->processSamplesDown (block);
            juce::ignoreUnused (n);
        }
    };

    struct Bitcrusher
    {
        float hold[2] {}; float counter[2] {};
        void process (juce::AudioBuffer<float>& buf, float bits, float rate, float mix)
        {
            if (mix <= 0.0005f) return;
            const float steps = std::exp2 (bits - 1.f);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            {
                auto* d = buf.getWritePointer (ch);
                for (int i = 0; i < buf.getNumSamples(); ++i)
                {
                    counter[ch] += 1.f;
                    if (counter[ch] >= rate)
                    {
                        counter[ch] -= rate;
                        hold[ch] = std::round (d[i] * steps) / steps;
                    }
                    d[i] += (hold[ch] - d[i]) * mix;
                }
            }
        }
    };

    // Tempo-synced sidechain-style ducker.
    struct Pump
    {
        double phase = 0.0;
        void process (juce::AudioBuffer<float>& buf, float amount, double beats, double bpm, double sr, double ppq, bool playing)
        {
            if (amount <= 0.0005f) return;
            const double beatsPerSample = bpm / 60.0 / sr;
            if (playing) phase = std::fmod (ppq / beats, 1.0);
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float g = 1.f - amount * std::exp (-(float) phase * 7.f) * 0.97f;
                for (int ch = 0; ch < buf.getNumChannels(); ++ch) buf.getWritePointer (ch)[i] *= g;
                phase += beatsPerSample / beats;
                if (phase >= 1.0) phase -= 1.0;
            }
        }
    };

    struct StereoDelay
    {
        juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line { 192000 * 4 };
        OnePole tone[2];
        float sr = 48000.f;
        juce::SmoothedValue<float> timeSmooth;

        void prepare (double sampleRate, int maxBlock)
        {
            sr = (float) sampleRate;
            juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
            line.prepare (spec); line.reset();
            timeSmooth.reset (sampleRate, 0.08);
        }

        void process (juce::AudioBuffer<float>& buf, float timeSec, float fb, float mix, bool ping, float toneAmt)
        {
            if (mix <= 0.0005f) return;
            timeSmooth.setTargetValue (juce::jlimit (0.01f, 3.9f, timeSec) * sr);
            const float c = lpCoef (juce::jmap (toneAmt, 400.f, 16000.f), sr);
            auto* L = buf.getWritePointer (0);
            auto* R = buf.getWritePointer (buf.getNumChannels() > 1 ? 1 : 0);
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float t = timeSmooth.getNextValue();
                const float dl = line.popSample (0, t, true);
                const float dr = line.popSample (1, t, true);
                const float fl = tone[0].lp (std::tanh (dl * fb), c);
                const float fr = tone[1].lp (std::tanh (dr * fb), c);
                if (ping) { line.pushSample (0, L[i] * 0.5f + R[i] * 0.5f + fr); line.pushSample (1, fl); }
                else      { line.pushSample (0, L[i] + fl); line.pushSample (1, R[i] + fr); }
                L[i] += dl * mix; R[i] += dr * mix;
            }
        }
    };
}
