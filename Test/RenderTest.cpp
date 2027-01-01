// Offline smoke test: loads every preset, plays notes, checks for NaN/silence, writes WAVs.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    const double sr = 48000.0; const int block = 256;
    CyberpsychosisProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    int failures = 0;
    const int numPresets = proc.getNumPrograms();

    for (int pi = 0; pi < numPresets; ++pi)
    {
        proc.loadPreset (pi);
        const juce::String name = proc.getProgramName (pi);
        const int seconds = 3;
        juce::AudioBuffer<float> out (2, (int) sr * seconds);
        out.clear();
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        const int notes[] { 36, 43, 48, 55 };
        float peak = 0.f; double sumSq = 0.0; bool nan = false;
        for (int pos = 0; pos + block <= out.getNumSamples(); pos += block)
        {
            midi.clear();
            if (pos == 0) for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 110), 0);
            if (pos == (int) sr * 2 / block * block) for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            buf.clear();
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
            {
                out.copyFrom (ch, pos, buf, ch, 0, block);
                for (int i = 0; i < block; ++i)
                {
                    const float v = buf.getSample (ch, i);
                    if (! std::isfinite (v)) nan = true;
                    peak = juce::jmax (peak, std::abs (v)); sumSq += v * v;
                }
            }
        }
        const double rms = std::sqrt (sumSq / (out.getNumSamples() * 2.0));
        const bool ok = ! nan && rms > 0.001 && peak <= 1.05f;
        if (! ok) ++failures;
        std::printf ("%-22s peak %.3f  rms %.4f  %s\n", name.toRawUTF8(), peak, rms, nan ? "NAN!" : (ok ? "OK" : "FAIL"));

        juce::File f = outDir.getChildFile (juce::String (pi).paddedLeft ('0', 2) + "_" + name.replaceCharacters (" /&", "___") + ".wav");
        f.deleteFile();
        juce::WavAudioFormat wav;
        if (auto stream = std::unique_ptr<juce::FileOutputStream> (f.createOutputStream()))
            if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.release(), sr, 2, 16, {}, 0)))
                writer->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
        // all notes off + settle
        midi.clear(); midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        for (int k = 0; k < 400; ++k) { buf.clear(); proc.processBlock (buf, midi); midi.clear(); }
    }
    // MIDI clip player: every preset's suggested clip must produce sound (free-running, no host transport)
    {
        int clipFails = 0;
        for (int pi = 0; pi < numPresets; ++pi)
        {
            proc.loadPreset (pi);
            const int clipIdx = (int) std::lround (proc.apvts.getRawParameterValue (P::clipSel)->load());
            if (clipIdx <= 0) continue;
            proc.apvts.getParameter (P::clipPlay)->setValueNotifyingHost (1.f);
            juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
            double sumSq = 0.0; bool nan = false; const int blocks = (int) (sr * 4.0) / block;
            for (int k = 0; k < blocks; ++k)
            {
                buf.clear(); midi.clear(); proc.processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i) { const float v = buf.getSample (ch, i); if (! std::isfinite (v)) nan = true; sumSq += v * v; }
            }
            proc.apvts.getParameter (P::clipPlay)->setValueNotifyingHost (0.f);
            for (int k = 0; k < 400; ++k) { buf.clear(); midi.clear(); proc.processBlock (buf, midi); }
            const double rms = std::sqrt (sumSq / (blocks * block * 2.0));
            const bool ok = ! nan && rms > 0.001;
            if (! ok) ++clipFails;
            std::printf ("clip %-22s -> %-22s rms %.4f %s\n", proc.getProgramName (pi).toRawUTF8(), cp::getClipBank()[(size_t) clipIdx].name.toRawUTF8(), rms, ok ? "OK" : "FAIL");
        }
        // .mid export round-trip
        auto& bank = cp::getClipBank();
        auto f = cp::exportClipToMidiFile (bank[1], 0, 120.0, outDir);
        juce::MidiFile mf; juce::FileInputStream is (f);
        const bool midiOk = is.openedOk() && mf.readFrom (is) && mf.getNumTracks() == 1 && mf.getTrack (0)->getNumEvents() > 4;
        std::printf ("midi export %s -> %s\n", f.getFileName().toRawUTF8(), midiOk ? "OK" : "FAIL");
        if (! midiOk) ++clipFails;
        failures += clipFails;
    }

    // ---- step sequencer engine: key following, grid lock, balanced note on/off
    {
        int seqFails = 0;
        auto check = [&] (bool ok, const char* what) { std::printf ("seq %-46s -> %s\n", what, ok ? "OK" : "FAIL"); if (! ok) ++seqFails; };
        cp::SeqParams sp; sp.on = true; sp.beats = 0.25; sp.len = 16; sp.gate = 0.5f; sp.scale = 0; // chromatic
        for (int i = 0; i < 16; ++i) { sp.note[i] = i % 4 == 2 ? 7 : 0; sp.stepOn[i] = i != 3; sp.acc[i] = i % 4 == 0; sp.tie[i] = false; }

        struct Ev { long long sample; bool on; int note, vel; };
        auto run = [&] (cp::Sequencer& sq, const cp::SeqParams& prm, int blocks, bool playing, double ppqStart,
                        const std::vector<std::pair<int, juce::MidiMessage>>& input)
        {
            std::vector<Ev> evs;
            const double beatsPerBlock = 120.0 / 60.0 / sr * block;
            for (int b = 0; b < blocks; ++b)
            {
                juce::MidiBuffer in, out;
                for (auto& [blk, msg] : input) if (blk == b) in.addEvent (msg, 0);
                sq.process (in, out, block, sr, 120.0, playing, ppqStart + b * beatsPerBlock, prm);
                for (const auto meta : out)
                {
                    const auto m = meta.getMessage();
                    if (m.isNoteOn() || m.isNoteOff()) evs.push_back ({ (long long) b * block + meta.samplePosition, m.isNoteOn(), m.getNoteNumber(), (int) m.getVelocity() });
                }
            }
            return evs;
        };
        auto balanced = [] (const std::vector<Ev>& evs)
        {
            int open[128] {}; for (auto& e : evs) { open[e.note] += e.on ? 1 : -1; if (open[e.note] < 0 || open[e.note] > 1) return false; }
            for (int v : open) if (v != 0) return false;
            return true;
        };
        const int blocksPerBar = (int) std::ceil (sr * 2.0 / block); // one 4/4 bar at 120 bpm = 2 s

        // 1) free-run: hold E1 for one bar, then release
        {
            cp::Sequencer sq; sq.reset();
            auto evs = run (sq, sp, blocksPerBar + 8, false, 0.0, { { 0, juce::MidiMessage::noteOn (1, 28, (juce::uint8) 100) }, { blocksPerBar, juce::MidiMessage::noteOff (1, 28) } });
            int ons = 0; for (auto& e : evs) if (e.on) ++ons;
            check (! evs.empty() && evs[0].on && evs[0].sample == 0 && evs[0].note == 28 && evs[0].vel == 127, "free-run starts on the key press at root");
            check (ons >= 14 && ons <= 16, "one bar plays the 15 active steps");
            bool fifth = false; for (auto& e : evs) if (e.on && e.note == 35) fifth = true;
            check (fifth, "pattern offsets are relative to the key");
            check (balanced (evs), "every note-on has a note-off, key release stops it");
        }
        // 2) key change transposes, latch keeps running after release
        {
            cp::Sequencer sq; sq.reset();
            auto lp = sp; lp.latch = true;
            auto evs = run (sq, lp, blocksPerBar * 2, false, 0.0, { { 0, juce::MidiMessage::noteOn (1, 28, (juce::uint8) 100) }, { 4, juce::MidiMessage::noteOff (1, 28) },
                                                                      { blocksPerBar, juce::MidiMessage::noteOn (1, 33, (juce::uint8) 100) }, { blocksPerBar + 2, juce::MidiMessage::noteOff (1, 33) } });
            bool lateOld = false, lateNew = false; int lateOns = 0;
            for (auto& e : evs) if (e.on && e.sample > (long long) (blocksPerBar + 4) * block) { ++lateOns; if (e.note == 28 || e.note == 35) lateOld = true; if (e.note == 33 || e.note == 40) lateNew = true; }
            check (lateOns > 8 && lateNew && ! lateOld, "latch keeps running and follows the new key");
            juce::MidiBuffer in, out; lp.latch = false; sq.process (in, out, block, sr, 120.0, false, 0.0, lp);
            check (! sq.isRunning(), "switching latch off stops it");
        }
        // 3) host-synced: steps land on the 1/16 grid, loop jump does not hang notes
        {
            cp::Sequencer sq; sq.reset();
            auto evs = run (sq, sp, blocksPerBar, true, 8.0, { { 0, juce::MidiMessage::noteOn (1, 40, (juce::uint8) 100) } });
            const double samplesPerStep = sr * 0.125; bool onGrid = ! evs.empty();
            for (auto& e : evs) if (e.on) { const double q = (double) e.sample / samplesPerStep; if (std::abs (q - std::round (q)) * samplesPerStep > 2.0) onGrid = false; }
            check (onGrid, "host sync: every step is on the 1/16 grid");
            auto more = run (sq, sp, 20, true, 8.0, { { 19, juce::MidiMessage::noteOff (1, 40) } }); // transport jumps back to bar start
            evs.insert (evs.end(), more.begin(), more.end());
            int open = 0; for (auto& e : evs) open += e.on ? 1 : -1;
            check (open == 0, "loop jump + release leaves no hanging notes");
        }
        // 4) tie: same pitch is held, different pitch overlaps (on before off)
        {
            cp::Sequencer sq; sq.reset();
            auto tp = sp; for (int i = 0; i < 16; ++i) { tp.note[i] = i == 1 ? 3 : 0; tp.stepOn[i] = true; tp.tie[i] = i == 0 || i == 4; }
            auto evs = run (sq, tp, blocksPerBar / 2, false, 0.0, { { 0, juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100) } });
            bool legato = false; int onsFirst8 = 0;
            for (size_t i = 0; i + 1 < evs.size(); ++i) if (evs[i].on && evs[i].note == 39 && ! evs[i + 1].on && evs[i + 1].note == 36 && evs[i + 1].sample == evs[i].sample) legato = true;
            for (auto& e : evs) if (e.on && e.sample < (long long) (sr * 0.125 * 7.5)) ++onsFirst8;
            check (legato, "tie into another pitch = legato hand-over");
            check (onsFirst8 == 7, "tie into the same pitch holds instead of retriggering");
        }
        // 4b) switching the sequencer on while a key is already down picks that key up
        {
            cp::Sequencer sq; sq.reset();
            auto offP = sp; offP.on = false;
            juce::MidiBuffer in, out; in.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 100), 0);
            sq.process (in, out, block, sr, 120.0, false, 0.0, offP);
            auto evs = run (sq, sp, 8, false, 0.0, {});
            bool released = false, started = false;
            for (auto& e : evs) { if (! e.on && e.note == 45 && e.sample == 0) released = true; if (e.on && e.note == 45) started = true; }
            check (released && started && sq.rootNote() == 45 && sq.isRunning(), "SEQ ON while a key is held takes that key");
        }
        // 5) through the whole plugin: SEQ ON + held note makes sound, incoming note is not played raw
        {
            proc.loadPreset (0);
            auto setP = [&] (const juce::String& id, float v) { auto* rp = proc.apvts.getParameter (id); rp->setValueNotifyingHost (rp->convertTo0to1 (v)); };
            setP (P::seqOn, 1.f);
            juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi; double sumSq = 0.0; bool nan = false; int n = 0;
            midi.addEvent (juce::MidiMessage::noteOn (1, 40, (juce::uint8) 100), 0);
            for (int b = 0; b < blocksPerBar; ++b)
            {
                buf.clear(); proc.processBlock (buf, midi); midi.clear();
                for (int i = 0; i < block; ++i) { const float v = buf.getSample (0, i); if (! std::isfinite (v)) nan = true; sumSq += v * v; ++n; }
            }
            check (! nan && std::sqrt (sumSq / n) > 0.001 && proc.seqRoot.load() == 40 && proc.seqStep.load() >= 0, "plugin: SEQ ON + held note plays the pattern");
            midi.addEvent (juce::MidiMessage::noteOff (1, 40), 0);
            for (int b = 0; b < 4; ++b) { buf.clear(); proc.processBlock (buf, midi); midi.clear(); }
            check (proc.seqStep.load() < 0, "plugin: releasing the key stops the sequencer");
            setP (P::seqOn, 0.f);
            for (int b = 0; b < 200; ++b) { buf.clear(); proc.processBlock (buf, midi); }
        }
        failures += seqFails;
    }

    // editor snapshots for both themes: RIP & TEAR (LFO1 -> CUTOFF) with a chord held so the
    // live spectrum, modulation rings and LFO playheads are visible in the PNG
    proc.loadPreset (2);
    {
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        for (int n : { 40, 47, 52 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 110), 0);
        for (int i = 0; i < 60; ++i) { buf.clear(); proc.processBlock (buf, midi); midi.clear(); }
        const bool modOk = proc.mod.live.load() && proc.mod.span[1].load() > 0.1f;
        std::printf ("mod snapshot live=%d cutoffHz=%.0f lfo1=%.2f -> %s\n", (int) proc.mod.live.load(), proc.mod.cutoffHz.load(), proc.mod.lfo[0].load(), modOk ? "OK" : "FAIL");
        if (! modOk) ++failures;
        // arm the sequencer for the screenshot: the held chord becomes the key, playhead + note names show up
        if (auto* rp = proc.apvts.getParameter (P::seqOn)) rp->setValueNotifyingHost (1.f);
        for (int i = 0; i < 40; ++i) { buf.clear(); proc.processBlock (buf, midi); }
    }
    for (int th = 0; th < 2; ++th)
    {
        proc.apvts.getParameter (P::theme)->setValueNotifyingHost ((float) th);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (CyberpsychosisEditor::baseW, CyberpsychosisEditor::baseH);
        if (auto* ce = dynamic_cast<CyberpsychosisEditor*> (ed.get())) juce::ignoreUnused (ce);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        auto save = [&] (const char* fileName, juce::Rectangle<int> area)
        {
            auto img = ed->createComponentSnapshot (area, false, 2.f);
            juce::File png = outDir.getChildFile (fileName);
            png.deleteFile();
            juce::PNGImageFormat fmt; juce::FileOutputStream os (png); fmt.writeImageToStream (img, os);
            std::printf ("wrote %s\n", png.getFullPathName().toRawUTF8());
        };
        save (th == 0 ? "ui_neon.png" : "ui_hell.png", ed->getLocalBounds());
        if (th == 0) // close-ups for the README
        {
            save ("ui_filter.png", { 722, 70, 454, 423 });
            save ("ui_sequencer.png", { 4, 652, 1172, 352 });
        }
    }
    std::printf ("%d presets, %d failures\n", numPresets, failures);
    return failures == 0 ? 0 : 1;
}
