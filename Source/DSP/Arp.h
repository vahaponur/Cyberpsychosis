#pragma once
#include <JuceHeader.h>
#include <vector>
#include <algorithm>

namespace cp
{
    struct ArpParams
    {
        bool on = false; int mode = 0; double beats = 0.25; int octaves = 1; float gate = 0.6f, swing = 0.f;
        bool steps[16] { true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true };
    };

    class Arp
    {
    public:
        struct Held { int note, vel, order; };

        int currentStep() const noexcept { return lastStep; }
        bool isRunning() const noexcept { return running; }

        void reset()
        {
            held.clear(); sounding.clear(); counter = 0.0; stepIdx = 0; seqPos = 0; lastStep = -1; running = false;
        }

        void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples, double sr, double bpm,
                      bool playing, double ppq, const ArpParams& p)
        {
            if (! p.on)
            {
                if (wasOn) { for (auto n : sounding) out.addEvent (juce::MidiMessage::noteOff (1, n), 0); sounding.clear(); held.clear(); running = false; lastStep = -1; }
                wasOn = false;
                out.addEvents (in, 0, numSamples, 0);
                return;
            }
            wasOn = true;

            // collect note events; pass everything else
            std::vector<std::pair<int, juce::MidiMessage>> noteEvents;
            for (const auto meta : in)
            {
                const auto m = meta.getMessage();
                if (m.isNoteOnOrOff()) noteEvents.push_back ({ meta.samplePosition, m });
                else out.addEvent (m, meta.samplePosition);
            }
            std::sort (noteEvents.begin(), noteEvents.end(), [] (auto& a, auto& b) { return a.first < b.first; });

            const double stepLen = p.beats * 60.0 / juce::jmax (20.0, bpm) * sr;
            if (playing)
            {
                // resync to host grid
                const double stepsPos = ppq / p.beats;
                const double frac = stepsPos - std::floor (stepsPos);
                counter = (1.0 - frac) * stepLen;
                if (counter >= stepLen - 1.0) counter = 0.0;
                seqPos = (int) std::floor (stepsPos) % 16; if (seqPos < 0) seqPos += 16;
            }

            size_t ev = 0;
            for (int i = 0; i < numSamples; ++i)
            {
                while (ev < noteEvents.size() && noteEvents[ev].first <= i)
                {
                    const auto& m = noteEvents[ev].second;
                    if (m.isNoteOn())
                    {
                        const bool wasEmpty = held.empty();
                        held.erase (std::remove_if (held.begin(), held.end(), [&] (auto& h) { return h.note == m.getNoteNumber(); }), held.end());
                        held.push_back ({ m.getNoteNumber(), (int) m.getVelocity(), orderCounter++ });
                        if (wasEmpty && ! playing) { counter = 0.0; seqPos = 0; stepIdx = 0; dir = 1; }
                        if (wasEmpty) running = true;
                    }
                    else
                    {
                        held.erase (std::remove_if (held.begin(), held.end(), [&] (auto& h) { return h.note == m.getNoteNumber(); }), held.end());
                        if (held.empty()) { running = false; stepIdx = 0; lastStep = -1; }
                    }
                    ++ev;
                }

                // gate off
                if (! sounding.empty() && gateCounter > 0.0)
                {
                    gateCounter -= 1.0;
                    if (gateCounter <= 0.0) { for (auto n : sounding) out.addEvent (juce::MidiMessage::noteOff (1, n), i); sounding.clear(); }
                }

                if (counter <= 0.0)
                {
                    const bool odd = (seqPos & 1) != 0;
                    counter += stepLen * (odd ? (1.0 - p.swing * 0.5) : (1.0 + p.swing * 0.5));
                    if (! held.empty())
                    {
                        if (! sounding.empty()) { for (auto n : sounding) out.addEvent (juce::MidiMessage::noteOff (1, n), i); sounding.clear(); }
                        lastStep = seqPos;
                        if (p.steps[seqPos]) fireStep (out, i, p, stepLen);
                        else advance (p);
                    }
                    seqPos = (seqPos + 1) % 16;
                }
                counter -= 1.0;
            }
        }

    private:
        void advance (const ArpParams& p)
        {
            const int n = (int) held.size() * juce::jmax (1, p.octaves);
            if (p.mode == 2) // up/down
            {
                stepIdx += dir;
                if (stepIdx >= n) { stepIdx = juce::jmax (0, n - 2); dir = -1; }
                if (stepIdx < 0)  { stepIdx = juce::jmin (1, n - 1); dir = 1; }
            }
            else stepIdx = (stepIdx + 1) % juce::jmax (1, n);
        }

        void fireStep (juce::MidiBuffer& out, int pos, const ArpParams& p, double stepLen)
        {
            std::vector<Held> sorted = held;
            const int octs = juce::jmax (1, p.octaves);
            const int n = (int) sorted.size() * octs;
            if (p.mode == 5) // chord
            {
                for (auto& h : sorted)
                {
                    const int note = juce::jlimit (0, 127, h.note + 12 * (stepIdx / juce::jmax (1, (int) sorted.size())) % (12 * octs));
                    out.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) h.vel), pos); sounding.push_back (note);
                }
                stepIdx = (stepIdx + (int) sorted.size()) % juce::jmax (1, n);
            }
            else
            {
                switch (p.mode)
                {
                    case 0: case 2: std::sort (sorted.begin(), sorted.end(), [] (auto& a, auto& b) { return a.note < b.note; }); break;
                    case 1: std::sort (sorted.begin(), sorted.end(), [] (auto& a, auto& b) { return a.note > b.note; }); break;
                    case 4: std::sort (sorted.begin(), sorted.end(), [] (auto& a, auto& b) { return a.order < b.order; }); break;
                    default: break;
                }
                int idx = p.mode == 3 ? rng.nextInt (juce::jmax (1, n)) : juce::jlimit (0, juce::jmax (0, n - 1), stepIdx);
                const int oct = idx / (int) sorted.size();
                const auto& h = sorted[(size_t) (idx % (int) sorted.size())];
                const int note = juce::jlimit (0, 127, h.note + 12 * oct);
                out.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) h.vel), pos);
                sounding.push_back (note);
                advance (p);
            }
            gateCounter = juce::jmax (1.0, stepLen * p.gate);
        }

        std::vector<Held> held;
        std::vector<int> sounding;
        juce::Random rng;
        double counter = 0.0, gateCounter = 0.0;
        int stepIdx = 0, seqPos = 0, dir = 1, orderCounter = 0, lastStep = -1;
        bool wasOn = false, running = false;
    };
}
