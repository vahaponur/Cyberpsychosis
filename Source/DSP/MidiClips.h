#pragma once
#include <JuceHeader.h>
#include <vector>

namespace cp
{
    struct ClipNote { double start, length; int note, vel; };

    struct MidiClip
    {
        juce::String name, category; // RIFF / MELODY / PAD / BASS / CHORDS / PERC
        double lengthBeats = 8.0;
        std::vector<ClipNote> notes;
        int lowest() const; int highest() const;
    };

    // Built-in clip bank (see MidiClips.cpp).
    const std::vector<MidiClip>& getClipBank();
    int findClip (const juce::String& name);
    juce::StringArray clipNames();

    // Exports a clip as a standard MIDI file (type 0). Returns the written file.
    juce::File exportClipToMidiFile (const MidiClip& clip, int transpose, double bpm, const juce::File& dir);

    // Host-synced looping clip player. Feeds note events into a MidiBuffer.
    class ClipPlayer
    {
    public:
        void reset() { sounding.clear(); freeBeat = 0.0; lastPpq = -1.0; activeClip = -1; wasPlaying = false; }
        double positionBeats() const noexcept { return posBeats; }

        void process (juce::MidiBuffer& out, int numSamples, double sr, double bpm, bool hostPlaying, double ppq,
                      bool enabled, int clipIndex, int transpose)
        {
            const auto& bank = getClipBank();
            const bool valid = enabled && juce::isPositiveAndBelow (clipIndex, (int) bank.size());
            if (! valid || clipIndex != activeClip || transpose != lastTranspose)
            {
                allOff (out, 0);
                activeClip = valid ? clipIndex : -1; lastTranspose = transpose;
                if (! valid) { wasPlaying = false; posBeats = 0.0; return; }
                if (! hostPlaying) freeBeat = 0.0; // restart free-running position on (re)start
                lastPpq = -1.0;
            }
            const auto& clip = bank[(size_t) clipIndex];
            const double len = juce::jmax (0.25, clip.lengthBeats);
            const double bps = juce::jmax (20.0, bpm) / 60.0;
            const double beatsPerSample = bps / sr;

            double b0;
            if (hostPlaying)
            {
                b0 = ppq;
                if (lastPpq >= 0.0 && std::abs (ppq - lastPpq) > 0.05) allOff (out, 0); // transport jump
                lastPpq = ppq + numSamples * beatsPerSample;
            }
            else
            {
                if (wasPlaying) { allOff (out, 0); freeBeat = 0.0; }
                b0 = freeBeat;
                freeBeat += numSamples * beatsPerSample;
            }
            wasPlaying = hostPlaying;
            const double b1 = b0 + numSamples * beatsPerSample;
            posBeats = std::fmod (b0, len);

            // collect events in [b0, b1)
            struct Ev { int sample; bool on; int note; int vel; };
            std::vector<Ev> evs;
            auto schedule = [&] (double t, bool on, int note, int vel)
            {
                // occurrences of t + m*len inside [b0, b1)
                double m = std::ceil ((b0 - t) / len);
                for (double at = t + m * len; at < b1; at += len)
                {
                    if (at < b0) continue;
                    evs.push_back ({ juce::jlimit (0, numSamples - 1, (int) ((at - b0) / beatsPerSample)), on, note, vel });
                }
            };
            for (const auto& n : clip.notes)
            {
                const int note = juce::jlimit (0, 127, n.note + transpose);
                schedule (n.start, true, note, n.vel);
                schedule (n.start + juce::jmin (n.length, len) - 0.02, false, note, 0); // tiny gap before retrigger
            }
            std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.sample != b.sample ? a.sample < b.sample : (! a.on && b.on); });
            for (const auto& e : evs)
            {
                if (e.on)
                {
                    if (std::find (sounding.begin(), sounding.end(), e.note) != sounding.end()) out.addEvent (juce::MidiMessage::noteOff (1, e.note), e.sample);
                    else sounding.push_back (e.note);
                    out.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) e.vel), e.sample);
                }
                else
                {
                    auto it = std::find (sounding.begin(), sounding.end(), e.note);
                    if (it != sounding.end()) { sounding.erase (it); out.addEvent (juce::MidiMessage::noteOff (1, e.note), e.sample); }
                }
            }
        }

    private:
        void allOff (juce::MidiBuffer& out, int at) { for (int n : sounding) out.addEvent (juce::MidiMessage::noteOff (1, n), at); sounding.clear(); }
        std::vector<int> sounding;
        double freeBeat = 0.0, lastPpq = -1.0, posBeats = 0.0;
        int activeClip = -1, lastTranspose = 0;
        bool wasPlaying = false;
    };
}
