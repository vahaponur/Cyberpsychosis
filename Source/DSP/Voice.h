#pragma once
#include <JuceHeader.h>
#include "Oscillator.h"
#include "Filters.h"
#include "Envelope.h"
#include "LFO.h"

namespace cp
{
    // Per-block snapshot of every voice-relevant parameter.
    struct SynthParams
    {
        int waveA = 0, waveB = 1, octA = 0, octB = 0, semiA = 0, semiB = 0, unisonA = 1, unisonB = 1;
        float fineA = 0, fineB = 0, levelA = 0.8f, levelB = 0, shapeA = 0.5f, shapeB = 0.5f;
        float detuneA = 0.25f, detuneB = 0.25f, spreadA = 0.5f, spreadB = 0.5f;
        bool sync = false; float fm = 0, ring = 0;
        int subWave = 0, subOct = 0, noiseColor = 0; float subLevel = 0, noiseLevel = 0, fold = 0;
        int filtType = 0; float cutoff = 8000, res = 0.2f, fdrive = 0.1f, fenvAmt = 0.3f, keyTrack = 0.3f;
        float fa = 0.005f, fd = 0.4f, fs = 0.2f, fr = 0.3f, aa = 0.005f, ad = 0.5f, as = 0.8f, ar = 0.25f;
        int lfoWave[2] { 0, 0 }; float lfoRate[2] { 2.f, 5.f }; int lfoDest[2] { 0, 0 }; float lfoAmt[2] { 0, 0 };
        int voiceMode = 0; float glide = 0.001f, velSens = 0.5f, chaos = 0.f;
        float bend = 0.f, modWheel = 0.f; // runtime
    };

    // Summed modulation offsets per destination (PITCH semitones, CUTOFF octaves, RESO, SHAPE, FM, FOLD, AMP, PAN).
    struct ModSums
    {
        static constexpr int count = 8;
        float v[count] {};
        float& pitch() noexcept { return v[0]; } float& cut() noexcept { return v[1]; } float& res() noexcept { return v[2]; }
        float& shape() noexcept { return v[3]; } float& fm() noexcept { return v[4]; } float& fold() noexcept { return v[5]; }
        float& amp() noexcept { return v[6]; } float& pan() noexcept { return v[7]; }
        void clear() noexcept { for (auto& x : v) x = 0.f; }
        // dest: 0 off, 1 pitch, 2 cutoff, 3 reso, 4 shape, 5 fm, 6 fold, 7 amp, 8 pan
        inline void add (int dest, float x) noexcept
        {
            switch (dest)
            {
                case 1: v[0] += x * 12.f; break;
                case 2: v[1] += x * 4.f; break;
                case 3: v[2] += x; break;
                case 4: v[3] += x * 0.5f; break;
                case 5: v[4] += x; break;
                case 6: v[5] += x; break;
                case 7: v[6] += x; break;
                case 8: v[7] += x; break;
                default: break;
            }
        }
        inline void addChaos (float chaos, float jitter) noexcept
        {
            if (chaos <= 0.f) return;
            v[0] += jitter * chaos * chaos * 0.6f;
            v[5] += chaos * 0.6f; v[4] += chaos * 0.35f; v[2] += chaos * 0.25f;
        }
    };

    struct Voice
    {
        static constexpr int ctrlRate = 8;

        UnisonOsc oscA, oscB;
        Oscillator sub, noiseOsc;
        VoiceFilter filterL, filterR;
        ADSR ampEnv, filtEnv;
        LFO lfo[2];
        juce::Random rng;

        int note = -1;
        float velocity = 1.f;
        bool held = false;
        float currentPitch = 60.f, targetPitch = 60.f;
        float pink[3] {};
        bool lastAWrapped = false;
        uint64_t startStamp = 0;
        float sr = 48000.f;

        // UI snapshot (written at control rate, read by the processor after each block)
        ModSums uiMod;
        float uiLfo[2] {}, uiLfoPhase[2] {}, uiCutoffHz = 0.f;

        void prepare (float sampleRate)
        {
            sr = sampleRate;
            filterL.prepare (sr); filterR.prepare (sr);
            ampEnv.prepare (sr); filtEnv.prepare (sr);
            oscA.reset (rng); oscB.reset (rng);
            lfo[0].reset(); lfo[1].reset();
        }

        bool isActive() const noexcept { return ampEnv.active(); }
        bool isReleasing() const noexcept { return ampEnv.stage == ADSR::Release; }

        void noteOn (int midiNote, float vel, const SynthParams& p, bool legato, float fromPitch, uint64_t stamp)
        {
            note = midiNote; velocity = vel; held = true; startStamp = stamp;
            targetPitch = (float) midiNote;
            if (! legato)
            {
                currentPitch = (p.voiceMode == 0) ? targetPitch : fromPitch;
                if (p.voiceMode == 0 || fromPitch < 0.f) currentPitch = targetPitch;
                ampEnv.set (p.aa, p.ad, p.as, p.ar); filtEnv.set (p.fa, p.fd, p.fs, p.fr);
                ampEnv.noteOn(); filtEnv.noteOn();
                filterL.reset(); filterR.reset();
                oscA.reset (rng); oscB.reset (rng);
                lfo[0].reset(); lfo[1].reset();
            }
            else
            {
                currentPitch = fromPitch >= 0.f ? fromPitch : targetPitch;
            }
        }

        void noteOff() { held = false; ampEnv.noteOff(); filtEnv.noteOff(); }
        void kill() { ampEnv.kill(); filtEnv.kill(); held = false; }

        static inline float midiToHz (float m) noexcept { return 440.f * std::exp2 ((m - 69.f) / 12.f); }

        inline float pinkNoise (float white) noexcept
        {
            pink[0] = 0.99765f * pink[0] + white * 0.0990460f;
            pink[1] = 0.96300f * pink[1] + white * 0.2965164f;
            pink[2] = 0.57000f * pink[2] + white * 1.0526913f;
            return (pink[0] + pink[1] + pink[2] + white * 0.1848f) * 0.25f;
        }

        void render (const SynthParams& p, float* outL, float* outR, int numSamples)
        {
            if (! isActive()) return;

            ampEnv.set (p.aa, p.ad, p.as, p.ar);
            filtEnv.set (p.fa, p.fd, p.fs, p.fr);
            oscA.configure (p.unisonA, p.detuneA, p.spreadA);
            oscB.configure (p.unisonB, p.detuneB, p.spreadB);
            const float glideCoef = 1.f - std::exp (-1.f / (juce::jmax (0.0005f, p.glide) * sr / (float) ctrlRate));
            const float velAmp = 1.f - p.velSens + p.velSens * velocity * velocity;

            const float chaos = p.chaos;
            const Wave wA = (Wave) p.waveA, wB = (Wave) p.waveB;

            // control-rate state
            ModSums m;
            float cutoffHz = p.cutoff, res = p.res, fdrive = p.fdrive, fmAmt = p.fm, foldAmt = p.fold, shapeA = p.shapeA, shapeB = p.shapeB;
            float panL = 0.7071f, panR = 0.7071f;

            for (int i = 0; i < numSamples; ++i)
            {
                if ((i % ctrlRate) == 0)
                {
                    currentPitch += (targetPitch - currentPitch) * glideCoef;
                    m.clear();
                    for (int k = 0; k < 2; ++k)
                    {
                        lfo[k].setRate (p.lfoRate[k] * (float) ctrlRate, sr);
                        const float v = lfo[k].process (p.lfoWave[k]) * p.lfoAmt[k];
                        m.add (p.lfoDest[k], v);
                        uiLfo[k] = v; uiLfoPhase[k] = lfo[k].phase;
                    }
                    // chaos macro: drift pitch, open fold / fm / resonance
                    m.addChaos (chaos, chaos > 0.f ? rng.nextFloat() * 2.f - 1.f : 0.f);
                    const float fenv = filtEnv.out;
                    const float keyOct = (currentPitch - 60.f) / 12.f * p.keyTrack;
                    cutoffHz = p.cutoff * std::exp2 (p.fenvAmt * fenv * 6.f + keyOct + m.cut() + p.modWheel * 2.f);
                    res = juce::jlimit (0.f, 1.f, p.res + m.res());
                    fdrive = juce::jlimit (0.f, 1.f, p.fdrive + chaos * 0.5f);
                    fmAmt = juce::jlimit (0.f, 1.f, p.fm + m.fm());
                    foldAmt = juce::jlimit (0.f, 1.f, p.fold + m.fold());
                    shapeA = juce::jlimit (0.f, 1.f, p.shapeA + m.shape());
                    shapeB = juce::jlimit (0.f, 1.f, p.shapeB + m.shape());
                    const float pan = juce::jlimit (-1.f, 1.f, m.pan());
                    uiMod = m; uiCutoffHz = cutoffHz;
                    panL = std::cos ((pan + 1.f) * 0.25f * juce::MathConstants<float>::pi);
                    panR = std::sin ((pan + 1.f) * 0.25f * juce::MathConstants<float>::pi);

                    const float basePitch = currentPitch + p.bend + m.pitch();
                    oscA.setFrequency (midiToHz (basePitch + (float) (p.octA * 12 + p.semiA) + p.fineA * 0.01f), sr);
                    oscB.setFrequency (midiToHz (basePitch + (float) (p.octB * 12 + p.semiB) + p.fineB * 0.01f), sr);
                    sub.setFrequency (midiToHz (basePitch - (p.subOct == 0 ? 12.f : 24.f)), sr);
                }

                const float aEnv = ampEnv.process();
                filtEnv.process();
                if (! ampEnv.active()) break;

                // OSC B (possibly hard-synced to A's wrap from the previous sample)
                float bL = 0, bR = 0; bool bWrapped = false;
                const float bCentre = oscB.process (wB, shapeB, 0.f, p.sync && lastAWrapped, bL, bR, bWrapped);
                // OSC A with phase modulation from B
                float aL = 0, aR = 0; bool aWrapped = false;
                const float pm = fmAmt * fmAmt * 1.2f * bCentre;
                oscA.process (wA, shapeA, pm, false, aL, aR, aWrapped);
                lastAWrapped = aWrapped;

                if (p.ring > 0.f)
                {
                    aL = aL * (1.f - p.ring) + p.ring * aL * bCentre * 1.5f;
                    aR = aR * (1.f - p.ring) + p.ring * aR * bCentre * 1.5f;
                }

                bool w; float subS = 0.f;
                if (p.subLevel > 0.f)
                    subS = sub.process (p.subWave == 0 ? Wave::Sine : Wave::Pulse, 0.5f, 0.f, w) * p.subLevel;
                float nz = 0.f;
                if (p.noiseLevel > 0.f)
                {
                    nz = noiseOsc.noise();
                    if (p.noiseColor == 1) nz = pinkNoise (nz) * 2.f;
                    nz *= p.noiseLevel;
                }

                float l = aL * p.levelA + bL * p.levelB + subS + nz;
                float r = aR * p.levelA + bR * p.levelB + subS + nz;

                if (foldAmt > 0.001f)
                {
                    const float g = 1.f + foldAmt * 7.f;
                    const float mixF = juce::jmin (1.f, foldAmt * 3.f);
                    l = l * (1.f - mixF) + mixF * std::sin (l * g * juce::MathConstants<float>::halfPi);
                    r = r * (1.f - mixF) + mixF * std::sin (r * g * juce::MathConstants<float>::halfPi);
                }

                l = filterL.process (l, p.filtType, cutoffHz, res, fdrive);
                r = filterR.process (r, p.filtType, cutoffHz, res, fdrive);

                const float amp = aEnv * velAmp * juce::jlimit (0.f, 1.5f, 1.f + m.amp());
                outL[i] += l * amp * panL * 0.6f;
                outR[i] += r * amp * panR * 0.6f;
            }
        }
    };
}
