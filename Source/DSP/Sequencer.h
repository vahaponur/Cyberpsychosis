#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <limits>
#include <vector>

// ---------------------------------------------------------------------------------------------
// Key-following step sequencer.
// The notes you hold (keyboard, DAW MIDI clip, the built-in MIDI clips) are NOT played directly:
// the most recent one becomes the ROOT, and the 16-step pattern is played relative to it, snapped
// to a scale. Timing is computed in the beat domain so it locks to the host grid (or free-runs).
// ---------------------------------------------------------------------------------------------
namespace cp
{
    struct SeqScale { const char* name; int size; int semis[12]; };
    inline const SeqScale seqScales[] = {
        { "CHROMATIC",  12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
        { "MINOR",       7, { 0, 2, 3, 5, 7, 8, 10 } },
        { "PHRYGIAN",    7, { 0, 1, 3, 5, 7, 8, 10 } },
        { "HARM MINOR",  7, { 0, 2, 3, 5, 7, 8, 11 } },
        { "PHRYG DOM",   7, { 0, 1, 4, 5, 7, 8, 10 } },
        { "DORIAN",      7, { 0, 2, 3, 5, 7, 9, 10 } },
        { "LOCRIAN",     7, { 0, 1, 3, 5, 6, 8, 10 } },
        { "MIN PENTA",   5, { 0, 3, 5, 7, 10 } },
        { "BLUES",       6, { 0, 3, 5, 6, 7, 10 } },
        { "MAJOR",       7, { 0, 2, 4, 5, 7, 9, 11 } },
    };
    inline constexpr int numSeqScales = (int) (sizeof (seqScales) / sizeof (seqScales[0]));

    inline juce::StringArray seqScaleNames() { juce::StringArray a; for (auto& s : seqScales) a.add (s.name); return a; }

    // scale degree (can be negative / above one octave) -> semitones from the root
    inline int seqDegreeToSemis (int scale, int deg) noexcept
    {
        const auto& sc = seqScales[juce::jlimit (0, numSeqScales - 1, scale)];
        int oct = deg / sc.size, idx = deg % sc.size;
        if (idx < 0) { idx += sc.size; --oct; }
        return oct * 12 + sc.semis[idx];
    }

    // Factory patterns. Rows are 16 chars: 'x' = set, anything else = clear.
    struct SeqPattern { const char* name; int len; int notes[16]; const char* on; const char* acc; const char* tie; };
    inline const SeqPattern seqPatterns[] = {
        { "DOOM GALLOP",  16, { 0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 0, 0,  2, 0, 1, 0 },  "x.xxx.xxx.xxx.x.", "x...x...x...x.x.", "................" },
        { "PEDAL RIFF",   16, { 0, 0, 4, 0,  0, 2, 0, 0,  5, 0, 0, 4,  0, 1, 2, 1 },  "xxxxxxxxxxxxxxxx", "..x..x..x..x.xxx", "................" },
        { "ACID LINE",    16, { 0, 0, 7, 0,  2, 0,-1, 0,  0, 7, 0, 4,  0, 2, 7,-3 },  "xxx.xxxxx.xxxxxx", "..x...x..x....x.", "....x......x.x.." },
        { "OCTAVE BASS",  16, { 0, 7, 0, 7,  0, 7, 0, 7,  0, 7, 0, 7,  0, 7, 6, 7 },  "xxxxxxxxxxxxxxxx", "x...x...x...x...", "................" },
        { "NETRUN ARP",   16, { 0, 2, 4, 7,  4, 2, 0, 2,  4, 7, 9, 7,  4, 2, 0,-3 },  "xxxxxxxxxxxxxxxx", "x.......x.......", "................" },
        { "DARK PULSE",   16, { 0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 1, 0 },  "x.x.x.x.x.x.x.x.", "x...x...x...x.x.", "................" },
        { "SYNCOPATED",   16, { 0, 0, 0, 7,  0, 0, 6, 0,  0, 4, 0, 0,  6, 0, 7, 0 },  "x..x..x..x..x.x.", "x.....x.....x...", "................" },
        { "OFFBEAT STAB", 16, { 0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 0, 0,  0, 0, 0, 2 },  "..x...x...x...xx", "..x...x...x...x.", "................" },
        { "SLOW CRAWL",    8, { 0, 0, 1, 0,  0,-1, 0, 2,  0, 0, 0, 0,  0, 0, 0, 0 },  "x.xx.xxx........", "x...x...........", "..x..x.........." },
    };
    inline constexpr int numSeqPatterns = (int) (sizeof (seqPatterns) / sizeof (seqPatterns[0]));

    struct SeqParams
    {
        bool on = false, latch = false;
        double beats = 0.25; int len = 16; float gate = 0.55f, swing = 0.f; int scale = 2, oct = 0;
        int note[16] {}; bool stepOn[16] {}, acc[16] {}, tie[16] {};
    };

    class Sequencer
    {
    public:
        Sequencer() { held.reserve (maxHeld); }

        int currentStep() const noexcept { return running ? step : -1; }
        int rootNote() const noexcept { return root; }
        bool isRunning() const noexcept { return running; }

        void reset()
        {
            held.clear(); numSounding = 0; running = false; wasOn = false; wasPlaying = false;
            step = -1; root = -1; freeBeat = 0.0; expected = 0.0; lastK = kNone; lastD = 0.0;
        }

        void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples, double sr, double bpm,
                      bool playing, double ppq, const SeqParams& p)
        {
            if (! p.on)
            {
                if (wasOn) { allOff (out, 0); running = false; step = -1; }
                wasOn = false;
                // keep tracking held keys so switching the sequencer on mid-hold picks up the key
                for (const auto meta : in)
                {
                    const auto m = meta.getMessage();
                    if (m.isNoteOn()) pressKey (m.getNoteNumber()); else if (m.isNoteOff()) releaseKey (m.getNoteNumber());
                    else if (m.isAllNotesOff() || m.isAllSoundOff()) held.clear();
                }
                out.addEvents (in, 0, numSamples, 0);
                return;
            }

            const double bps = juce::jmax (20.0, bpm) / (60.0 * sr);   // beats per sample
            const double d = juce::jmax (1.0 / 64.0, p.beats);           // step length in beats
            auto startOf = [&] (long long k) { return (double) k * d + ((k & 1) ? (double) p.swing * d * 0.5 : 0.0); };

            bool startNow = false;
            if (! wasOn)
            {
                // notes that went straight to the synth before the sequencer took over must be released
                for (int h : held) out.addEvent (juce::MidiMessage::noteOff (1, h), 0);
                wasOn = true; wasPlaying = playing; lastK = kNone; expected = ppq; freeBeat = 0.0;
                if (! held.empty()) { root = held.back(); startNow = true; } // switched on while a key is down: take it as the key
            }

            double b0;
            if (playing)
            {
                if (! wasPlaying || ppq < expected - 0.005 || ppq > expected + 0.5) { allOff (out, 0); lastK = kNone; } // start / loop / locate
                b0 = ppq;
            }
            else
            {
                if (wasPlaying) { allOff (out, 0); freeBeat = 0.0; lastK = kNone; }
                b0 = freeBeat;
            }
            wasPlaying = playing;
            if (std::abs (d - lastD) > 1.0e-9) { lastD = d; lastK = kNone; } // rate changed: step indices live on a new grid

            int pos = 0;

            auto startRun = [&] (int s)
            {
                running = true;
                if (! playing) { b0 = -(double) s * bps; lastK = -1; }   // free-run: step 1 fires exactly on the key press
                else
                {
                    // host grid: wait for the next step boundary (a key landing within ~10 ms after a boundary still catches it)
                    const double now = b0 + (double) s * bps;
                    long long k = (long long) std::floor (now / d) + 1;
                    while (startOf (k) >= now - 0.02) --k;
                    lastK = k;
                }
            };
            auto stopRun = [&] (int s) { allOff (out, s); running = false; step = -1; };

            auto flushOffs = [&] (double limit, bool inclusive, int end)
            {
                for (int i = 0; i < numSounding;)
                {
                    auto& sn = snd[i];
                    if (! sn.pending && (sn.off < limit || (inclusive && sn.off <= limit)))
                    {
                        const int s = juce::jlimit (pos, juce::jmax (pos, end - 1), (int) std::llround ((sn.off - b0) / bps));
                        out.addEvent (juce::MidiMessage::noteOff (1, sn.note), s);
                        snd[i] = snd[--numSounding];
                    }
                    else ++i;
                }
            };

            auto fire = [&] (long long k, double st, double nextSt, int s)
            {
                const int len = juce::jlimit (1, 16, p.len);
                int idx = (int) (k % len); if (idx < 0) idx += len;
                step = idx;
                const bool on = p.stepOn[idx];
                const int note = juce::jlimit (0, 127, root + 12 * p.oct + seqDegreeToSemis (p.scale, p.note[idx]));
                const double off = juce::jmin (st + juce::jmax (0.01, (nextSt - st) * (double) p.gate), nextSt - 0.004);
                const bool tie = p.tie[idx];

                // a note tied in from the previous step: same pitch = hold it, otherwise legato hand-over
                bool carried = false;
                int handOver[maxSounding], numHandOver = 0;
                for (int i = 0; i < numSounding;)
                {
                    if (snd[i].pending && on && snd[i].note == note && ! carried) { snd[i].pending = tie; snd[i].off = off; carried = true; ++i; }
                    else if (snd[i].pending) { handOver[numHandOver++] = snd[i].note; snd[i] = snd[--numSounding]; }
                    else ++i;
                }
                if (on && ! carried)
                {
                    out.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (p.acc[idx] ? 127 : 92)), s);
                    if (numSounding == maxSounding) { out.addEvent (juce::MidiMessage::noteOff (1, snd[0].note), s); snd[0] = snd[--numSounding]; }
                    snd[numSounding++] = { note, off, tie };
                }
                // note-offs of the handed-over notes come AFTER the new note-on (legato / glide in MONO + LEGATO modes)
                for (int i = 0; i < numHandOver; ++i) out.addEvent (juce::MidiMessage::noteOff (1, handOver[i]), s);
            };

            auto runTo = [&] (int end)
            {
                if (end <= pos) return;
                const double w0 = b0 + (double) pos * bps, w1 = b0 + (double) end * bps;
                if (running)
                {
                    const double look = juce::jmax ((double) numSamples * bps, 0.02);
                    for (long long k = (long long) std::floor ((w0 - look) / d) - 1; ; ++k)
                    {
                        const double st = startOf (k);
                        if (st >= w1) break;
                        if (k <= lastK || st < w0 - look) continue;
                        const int s = juce::jlimit (pos, end - 1, (int) std::llround ((st - b0) / bps));
                        flushOffs (st, true, end);
                        fire (k, st, startOf (k + 1), s);
                        lastK = k;
                    }
                }
                flushOffs (w1, false, end);
                pos = end;
            };

            if (startNow && ! running) startRun (0);
            if (running && held.empty() && ! p.latch) stopRun (0); // latch switched off

            for (const auto meta : in)
            {
                const auto m = meta.getMessage();
                const int s = juce::jlimit (0, numSamples - 1, meta.samplePosition);
                if (m.isNoteOn())
                {
                    runTo (s);
                    pressKey (m.getNoteNumber());
                    root = m.getNoteNumber();
                    if (! running) startRun (s);
                }
                else if (m.isNoteOff())
                {
                    runTo (s);
                    releaseKey (m.getNoteNumber());
                    if (! held.empty()) root = held.back();
                    else if (! p.latch && running) stopRun (s);
                }
                else if (m.isAllNotesOff() || m.isAllSoundOff())
                {
                    runTo (s); held.clear(); stopRun (s); out.addEvent (m, s);
                }
                else out.addEvent (m, meta.samplePosition);
            }
            runTo (numSamples);

            if (playing) expected = b0 + (double) numSamples * bps;
            else freeBeat = b0 + (double) numSamples * bps;
        }

    private:
        static constexpr long long kNone = std::numeric_limits<long long>::min();
        static constexpr int maxSounding = 4, maxHeld = 32;
        struct Sounding { int note; double off; bool pending; };

        void pressKey (int n) { releaseKey (n); if ((int) held.size() < maxHeld) held.push_back (n); }
        void releaseKey (int n) { held.erase (std::remove (held.begin(), held.end(), n), held.end()); }
        void allOff (juce::MidiBuffer& out, int at)
        {
            for (int i = 0; i < numSounding; ++i) out.addEvent (juce::MidiMessage::noteOff (1, snd[i].note), at);
            numSounding = 0;
        }

        std::vector<int> held;          // keys currently down, most recent last
        Sounding snd[maxSounding] {};
        int numSounding = 0, step = -1, root = -1;
        bool running = false, wasOn = false, wasPlaying = false;
        double freeBeat = 0.0, expected = 0.0, lastD = 0.0;
        long long lastK = kNone;
    };
}
