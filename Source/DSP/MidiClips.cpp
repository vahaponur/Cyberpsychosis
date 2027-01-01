#include "MidiClips.h"

namespace cp
{
    int MidiClip::lowest() const  { int m = 127; for (auto& n : notes) m = juce::jmin (m, n.note); return notes.empty() ? 48 : m; }
    int MidiClip::highest() const { int m = 0;   for (auto& n : notes) m = juce::jmax (m, n.note); return notes.empty() ? 72 : m; }

    // "E2" / "F#1" / "Bb3" -> midi number (C4 = 60)
    static int noteNumber (juce::String s)
    {
        s = s.trim();
        static const int base[7] { 9, 11, 0, 2, 4, 5, 7 }; // A B C D E F G
        const juce::juce_wchar l = (juce::juce_wchar) juce::CharacterFunctions::toUpperCase (s[0]);
        int n = base[juce::jlimit (0, 6, (int) (l - 'A'))];
        int i = 1;
        if (s[i] == '#') { ++n; ++i; } else if (s[i] == 'b') { --n; ++i; }
        const int oct = s.substring (i).getIntValue();
        return juce::jlimit (0, 127, (oct + 1) * 12 + n);
    }

    // Token grammar:  "<note[+note...]> <startBeat> <lengthBeats> [velocity]"  separated by ';'
    // e.g. "E1 0 0.5 120; E1+B1 0.5 0.25; ..."
    static MidiClip clip (const char* name, const char* cat, double len, const char* data)
    {
        MidiClip c; c.name = name; c.category = cat; c.lengthBeats = len;
        for (auto& tok : juce::StringArray::fromTokens (juce::String (data), ";", {}))
        {
            auto parts = juce::StringArray::fromTokens (tok.trim(), " ", {});
            parts.removeEmptyStrings();
            if (parts.size() < 3) continue;
            const double start = parts[1].getDoubleValue(), length = parts[2].getDoubleValue();
            const int vel = parts.size() > 3 ? parts[3].getIntValue() : 100;
            for (auto& nn : juce::StringArray::fromTokens (parts[0], "+", {}))
                c.notes.push_back ({ start, length, noteNumber (nn), juce::jlimit (1, 127, vel) });
        }
        return c;
    }

    static std::vector<MidiClip> buildBank()
    {
        std::vector<MidiClip> b;
        b.push_back (clip ("-- NONE --", "NONE", 4, ""));

        // ---------------- DOOM : riffs (E standard-ish, low, galloping, chromatic)
        b.push_back (clip ("BFG CHUG", "RIFF", 8,
            "E1 0 0.5 120; E1 0.5 0.25 90; E1 0.75 0.25 90; E1 1 0.5 120; G1 1.5 0.25 100; F#1 1.75 0.25 100;"
            "E1 2 0.5 120; E1 2.5 0.25 90; E1 2.75 0.25 90; Bb1 3 0.5 115; A1 3.5 0.5 105;"
            "E1 4 0.5 120; E1 4.5 0.25 90; E1 4.75 0.25 90; E1 5 0.5 120; G1 5.5 0.25 100; F#1 5.75 0.25 100;"
            "E1 6 0.25 120; E1 6.25 0.25 90; F1 6.5 0.5 118; E1 7 0.25 110; D1 7.25 0.25 100; E1 7.5 0.5 120"));

        b.push_back (clip ("RIP & TEAR LEAD", "MELODY", 8,
            "E3 0 0.5 110; G3 0.5 0.5 100; A3 1 0.5 105; Bb3 1.5 0.25 110; A3 1.75 0.25 100; G3 2 1 105;"
            "E3 3 0.5 100; D3 3.5 0.5 95; E3 4 0.5 110; G3 4.5 0.5 100; B3 5 0.5 110; D4 5.5 0.5 115;"
            "C4 6 0.5 110; Bb3 6.5 0.5 105; A3 7 0.5 100; G3 7.5 0.5 95"));

        b.push_back (clip ("ARGENT PAD", "PAD", 16,
            "E2+B2+E3+G3 0 4 90; C2+G2+C3+E3 4 4 88; D2+A2+D3+F#3 8 4 90; B1+F#2+B2+D3 12 4 92"));

        b.push_back (clip ("HELL STOMP", "BASS", 8,
            "E1 0 0.75 127; E1 1 0.25 100; E1 1.5 0.5 120; G1 2.5 0.5 115; E1 3 1 127;"
            "E1 4 0.75 127; E1 5 0.25 100; Bb1 5.5 0.5 120; A1 6 0.5 110; G1 6.5 0.5 110; E1 7 1 127"));

        b.push_back (clip ("CACODEMON DRONE", "PAD", 16,
            "E1+B1+E2 0 16 100; G2 4 4 70; F#2 8 4 70; G2 12 2 70; Bb2 14 2 75"));

        b.push_back (clip ("ICON OF SIN RIFF", "RIFF", 8,
            "D1 0 0.5 127; D1 0.5 0.25 95; D1 0.75 0.25 95; F1 1 0.5 115; D1 1.5 0.5 127; Ab1 2 0.5 120; G1 2.5 0.5 110; F1 3 1 115;"
            "D1 4 0.5 127; D1 4.5 0.25 95; D1 4.75 0.25 95; F1 5 0.5 115; D1 5.5 0.5 127; C2 6 0.25 120; Bb1 6.25 0.25 110; A1 6.5 0.5 115; F1 7 0.5 110; Eb1 7.5 0.5 118"));

        b.push_back (clip ("MANCUBUS 808", "BASS", 8,
            "E1 0 1.5 127; E1 1.75 0.25 100; E1 2 1 120; G1 3.5 0.5 110; E1 4 1.5 127; D1 5.75 0.25 100; C1 6 1 120; B0 7 1 115"));

        b.push_back (clip ("DOOMSLAYER GALLOP", "RIFF", 8,
            "E1 0 0.25 120; E1 0.25 0.125 90; E1 0.375 0.125 90; E1 0.5 0.25 120; E1 0.75 0.125 90; E1 0.875 0.125 90;"
            "G1 1 0.25 120; G1 1.25 0.125 90; G1 1.375 0.125 90; F#1 1.5 0.5 115;"
            "E1 2 0.25 120; E1 2.25 0.125 90; E1 2.375 0.125 90; E1 2.5 0.25 120; E1 2.75 0.125 90; E1 2.875 0.125 90;"
            "Bb1 3 0.5 125; A1 3.5 0.25 110; G1 3.75 0.25 110;"
            "E1 4 0.25 120; E1 4.25 0.125 90; E1 4.375 0.125 90; E1 4.5 0.25 120; E1 4.75 0.125 90; E1 4.875 0.125 90;"
            "G1 5 0.25 120; G1 5.25 0.125 90; G1 5.375 0.125 90; F#1 5.5 0.5 115;"
            "E1 6 0.5 125; D1 6.5 0.5 115; F1 7 0.5 120; E1 7.5 0.5 125"));

        b.push_back (clip ("GORE NEST HITS", "PERC", 4,
            "C3 0 0.25 127; C3 0.75 0.25 100; C3 1 0.25 120; C3 1.75 0.25 90; C3 2 0.25 127; C3 2.5 0.25 100; C3 3 0.25 120; C3 3.5 0.125 90; C3 3.75 0.125 110"));

        // ---------------- CYBER : Night City (minor keys, 16th arps, moody chords)
        b.push_back (clip ("NIGHT CITY CHORDS", "CHORDS", 16,
            "A2+C3+E3+G3 0 4 100; F2+A2+C3+E3 4 4 100; C3+E3+G3+B3 8 4 100; G2+B2+D3+F#3 12 4 100"));

        b.push_back (clip ("NETRUNNER PLUCK", "MELODY", 8,
            "A3 0 0.25 110; E4 0.25 0.25 95; C4 0.5 0.25 100; E4 0.75 0.25 95; A3 1 0.25 110; G4 1.25 0.25 100; E4 1.5 0.25 95; C4 1.75 0.25 100;"
            "F3 2 0.25 110; C4 2.25 0.25 95; A3 2.5 0.25 100; C4 2.75 0.25 95; F3 3 0.25 110; E4 3.25 0.25 100; C4 3.5 0.25 95; A3 3.75 0.25 100;"
            "C4 4 0.25 110; G4 4.25 0.25 95; E4 4.5 0.25 100; G4 4.75 0.25 95; C4 5 0.25 110; B4 5.25 0.25 100; G4 5.5 0.25 95; E4 5.75 0.25 100;"
            "G3 6 0.25 110; D4 6.25 0.25 95; B3 6.5 0.25 100; D4 6.75 0.25 95; G3 7 0.25 110; F#4 7.25 0.25 100; D4 7.5 0.25 95; B3 7.75 0.25 100"));

        b.push_back (clip ("CHROME PAD", "PAD", 16,
            "D2+A2+F3+C4 0 4 85; Bb1+F2+D3+A3 4 4 85; F2+C3+A3+E4 8 4 85; C2+G2+E3+Bb3 12 4 88"));

        b.push_back (clip ("CYBERPSYCHO SCREAM", "MELODY", 8,
            "E4 0 1.5 127; G4 1.5 0.5 120; A4 2 2 127; E4 4 0.5 120; D4 4.5 0.5 115; E4 5 1 125; Bb4 6 1 127; A4 7 1 125"));

        b.push_back (clip ("SAMURAI RIFF", "MELODY", 8,
            "E3 0 0.5 115; E3 0.5 0.25 100; G3 0.75 0.25 105; A3 1 0.5 115; B3 1.5 0.5 118; A3 2 0.25 105; G3 2.25 0.25 100; E3 2.5 0.5 110; D3 3 0.5 105; E3 3.5 0.5 112;"
            "E3 4 0.5 115; E3 4.5 0.25 100; G3 4.75 0.25 105; A3 5 0.5 115; B3 5.5 0.5 118; D4 6 0.5 122; B3 6.5 0.25 110; A3 6.75 0.25 105; G3 7 0.5 108; A3 7.5 0.5 112"));

        b.push_back (clip ("MILITECH STABS", "CHORDS", 8,
            "A2+E3+A3+C4 0 0.5 120; A2+E3+A3+C4 1.5 0.5 110; A2+E3+A3+C4 3 0.5 115; G2+D3+G3+B3 3.5 0.5 112;"
            "F2+C3+F3+A3 4 0.5 120; F2+C3+F3+A3 5.5 0.5 110; E2+B2+E3+G#3 7 0.5 118; E2+B2+E3+G#3 7.5 0.5 112"));

        b.push_back (clip ("GLITCH DAEMON", "MELODY", 4,
            "A4 0 0.125 120; A5 0.125 0.125 90; C5 0.25 0.125 110; E4 0.5 0.25 100; G5 0.75 0.125 120; A4 1 0.125 110; D5 1.25 0.125 95; C5 1.5 0.125 100;"
            "A3 1.75 0.25 120; E5 2 0.125 110; A4 2.25 0.125 90; G4 2.5 0.125 100; C6 2.75 0.125 120; A4 3 0.125 110; E4 3.25 0.125 95; G4 3.5 0.25 100; A5 3.875 0.125 120"));

        b.push_back (clip ("AFTERLIFE PAD", "PAD", 16,
            "E2+B2+G3+D4 0 8 80; C2+G2+E3+B3 8 4 80; D2+A2+F#3+C4 12 4 82"));

        b.push_back (clip ("VOODOO WOBBLE", "BASS", 8,
            "A1 0 1.5 120; A1 1.5 0.5 100; C2 2 1 115; G1 3 1 110; A1 4 1.5 120; A1 5.5 0.5 100; E1 6 1 115; G1 7 0.5 110; A1 7.5 0.5 118"));

        b.push_back (clip ("ARASAKA CHOIR", "CHORDS", 16,
            "E3+G3+B3+E4 0 4 90; C3+E3+G3+C4 4 4 90; A2+C3+E3+A3 8 4 90; B2+D#3+F#3+B3 12 4 95"));

        b.push_back (clip ("NIGHT CITY ARP BASS", "BASS", 8,
            "A1 0 0.5 115; A1 0.5 0.5 95; A1 1 0.5 115; A1 1.5 0.5 95; F1 2 0.5 115; F1 2.5 0.5 95; F1 3 0.5 115; F1 3.5 0.5 95;"
            "C2 4 0.5 115; C2 4.5 0.5 95; C2 5 0.5 115; C2 5.5 0.5 95; G1 6 0.5 115; G1 6.5 0.5 95; G1 7 0.5 115; G1 7.5 0.5 95"));

        b.push_back (clip ("CORPO LEAD", "MELODY", 8,
            "A4 0 0.75 110; C5 0.75 0.25 100; B4 1 0.5 105; A4 1.5 0.5 100; E4 2 1 105; G4 3 1 100;"
            "A4 4 0.75 110; C5 4.75 0.25 100; D5 5 0.5 112; C5 5.5 0.5 105; B4 6 1 108; G4 7 0.5 100; A4 7.5 0.5 110"));

        b.push_back (clip ("INDUSTRIAL PERC", "PERC", 4,
            "C3 0 0.125 127; C3 0.25 0.125 90; C3 0.5 0.125 110; C3 1 0.125 127; C3 1.5 0.125 100; C3 1.75 0.125 90; C3 2 0.125 127; C3 2.5 0.125 110; C3 3 0.125 127; C3 3.25 0.125 90; C3 3.5 0.125 100; C3 3.75 0.125 120"));

        return b;
    }

    const std::vector<MidiClip>& getClipBank() { static const std::vector<MidiClip> bank = buildBank(); return bank; }

    int findClip (const juce::String& name)
    {
        auto& b = getClipBank();
        for (int i = 0; i < (int) b.size(); ++i) if (b[(size_t) i].name.equalsIgnoreCase (name)) return i;
        return 0;
    }

    juce::StringArray clipNames()
    {
        juce::StringArray a;
        for (auto& c : getClipBank()) a.add (c.category == "NONE" ? c.name : "[" + c.category + "] " + c.name);
        return a;
    }

    juce::File exportClipToMidiFile (const MidiClip& clip, int transpose, double bpm, const juce::File& dir)
    {
        const int tpq = 960;
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpm))), 0.0);
        seq.addEvent (juce::MidiMessage::textMetaEvent (3, "Cyberpsychosis " + clip.name), 0.0);
        for (auto& n : clip.notes)
        {
            const int note = juce::jlimit (0, 127, n.note + transpose);
            seq.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) n.vel), n.start * tpq);
            seq.addEvent (juce::MidiMessage::noteOff (1, note), (n.start + n.length) * tpq - 1.0);
        }
        seq.addEvent (juce::MidiMessage::endOfTrack(), clip.lengthBeats * tpq);
        seq.updateMatchedPairs();
        juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
        dir.createDirectory();
        auto f = dir.getChildFile ("Cyberpsychosis - " + clip.name.replaceCharacters ("/\\:", "---") + (transpose != 0 ? " (" + juce::String (transpose) + ")" : juce::String()) + ".mid");
        f.deleteFile();
        if (auto os = f.createOutputStream()) { mf.writeTo (*os); os->flush(); }
        return f;
    }
}
