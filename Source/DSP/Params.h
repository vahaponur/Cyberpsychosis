#pragma once
#include <JuceHeader.h>
#include "MidiClips.h"
#include "Sequencer.h"

// Central list of parameter IDs + layout factory.
namespace P
{
    // Oscillators
    inline constexpr auto oscAWave = "oscA_wave", oscAOct = "oscA_oct", oscASemi = "oscA_semi", oscAFine = "oscA_fine",
                          oscALevel = "oscA_level", oscAUnison = "oscA_unison", oscADetune = "oscA_detune",
                          oscASpread = "oscA_spread", oscAShape = "oscA_shape";
    inline constexpr auto oscBWave = "oscB_wave", oscBOct = "oscB_oct", oscBSemi = "oscB_semi", oscBFine = "oscB_fine",
                          oscBLevel = "oscB_level", oscBUnison = "oscB_unison", oscBDetune = "oscB_detune",
                          oscBSpread = "oscB_spread", oscBShape = "oscB_shape", oscBSync = "oscB_sync";
    inline constexpr auto fmAmount = "fm_amount";
    inline constexpr auto subWave = "sub_wave", subOct = "sub_oct", subLevel = "sub_level";
    inline constexpr auto noiseLevel = "noise_level", noiseColor = "noise_color";
    inline constexpr auto fold = "fold";
    inline constexpr auto ringMod = "ring_mod";

    // Filter
    inline constexpr auto filtType = "filt_type", filtCutoff = "filt_cutoff", filtRes = "filt_res",
                          filtDrive = "filt_drive", filtEnv = "filt_env", filtKey = "filt_key";
    inline constexpr auto fenvA = "fenv_a", fenvD = "fenv_d", fenvS = "fenv_s", fenvR = "fenv_r";
    inline constexpr auto aenvA = "aenv_a", aenvD = "aenv_d", aenvS = "aenv_s", aenvR = "aenv_r";

    // LFOs
    inline constexpr auto lfo1Wave = "lfo1_wave", lfo1Rate = "lfo1_rate", lfo1Sync = "lfo1_sync", lfo1Div = "lfo1_div",
                          lfo1Dest = "lfo1_dest", lfo1Amt = "lfo1_amt";
    inline constexpr auto lfo2Wave = "lfo2_wave", lfo2Rate = "lfo2_rate", lfo2Sync = "lfo2_sync", lfo2Div = "lfo2_div",
                          lfo2Dest = "lfo2_dest", lfo2Amt = "lfo2_amt";

    // Voice
    inline constexpr auto voiceMode = "voice_mode", glide = "glide", velSens = "vel_sens", chaos = "chaos";

    // FX
    inline constexpr auto distMode = "dist_mode", distDrive = "dist_drive", distTone = "dist_tone", distMix = "dist_mix",
                          distGate = "dist_gate";
    inline constexpr auto crushBits = "crush_bits", crushRate = "crush_rate", crushMix = "crush_mix";
    inline constexpr auto chorusRate = "chorus_rate", chorusDepth = "chorus_depth", chorusMix = "chorus_mix";
    inline constexpr auto delayDiv = "delay_div", delayFb = "delay_fb", delayMix = "delay_mix", delayPing = "delay_ping",
                          delayTone = "delay_tone";
    inline constexpr auto revSize = "rev_size", revDamp = "rev_damp", revMix = "rev_mix";
    inline constexpr auto pumpAmt = "pump_amt", pumpDiv = "pump_div";
    inline constexpr auto masterGain = "master_gain";

    // Arp
    inline constexpr auto arpOn = "arp_on", arpMode = "arp_mode", arpDiv = "arp_div", arpOct = "arp_oct",
                          arpGate = "arp_gate", arpSwing = "arp_swing";
    inline juce::String arpStep (int i) { return "arp_step" + juce::String (i); }

    // MIDI clips
    inline constexpr auto clipSel = "clip_sel", clipPlay = "clip_play", clipTrans = "clip_trans";

    // Step sequencer (key-following)
    inline constexpr auto seqOn = "seq_on", seqLatch = "seq_latch", seqDiv = "seq_div", seqLen = "seq_len",
                          seqGate = "seq_gate", seqSwing = "seq_swing", seqScale = "seq_scale", seqOct = "seq_oct";
    inline juce::String seqNote (int i)   { return "seq_note" + juce::String (i); }
    inline juce::String seqStepOn (int i) { return "seq_step" + juce::String (i); }
    inline juce::String seqAcc (int i)    { return "seq_acc" + juce::String (i); }
    inline juce::String seqTie (int i)    { return "seq_tie" + juce::String (i); }

    // UI
    inline constexpr auto theme = "ui_theme";

    inline const juce::StringArray waveNames   { "SAW", "PULSE", "TRI", "SINE", "RAZOR", "NOISE" };
    inline const juce::StringArray subWaves    { "SINE", "SQUARE" };
    inline const juce::StringArray subOcts     { "-1 OCT", "-2 OCT" };
    inline const juce::StringArray noiseColors { "WHT", "PNK" };
    inline const juce::StringArray filterTypes { "LADDER 24", "LADDER 12", "SVF LP", "SVF HP", "SVF BP", "NOTCH", "POLIVOKS" };
    inline const juce::StringArray lfoWaves    { "SINE", "TRI", "SAW", "SQUARE", "S&H", "DRIFT" };
    inline const juce::StringArray lfoDests    { "OFF", "PITCH", "CUTOFF", "RESO", "SHAPE", "FM", "FOLD", "AMP", "PAN" };
    inline const juce::StringArray divisions   { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T", "1/16T", "1/8D", "1/16D" };
    inline constexpr float divisionBeats[]     { 4.f, 2.f, 1.f, 0.5f, 0.25f, 0.125f, 2.f/3.f, 1.f/3.f, 1.f/6.f, 0.75f, 0.375f };
    inline const juce::StringArray voiceModes  { "POLY", "MONO", "LEGATO" };
    inline const juce::StringArray distModes   { "TUBE", "STARVE", "TAPE", "FUZZ", "FOLD", "CHAINSAW" };
    inline const juce::StringArray arpModes    { "UP", "DOWN", "UP/DOWN", "RANDOM", "PLAYED", "CHORD" };
    inline const juce::StringArray themes      { "NEON", "HELL" };

    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

    inline juce::NormalisableRange<float> timeRange (float lo, float hi)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (std::sqrt (lo * hi));
        return r;
    }

    inline Layout createLayout()
    {
        using namespace juce;
        std::vector<std::unique_ptr<RangedAudioParameter>> p;
        auto f = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, const String& suffix = {})
        {
            p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                AudioParameterFloatAttributes().withLabel (suffix)));
        };
        auto c = [&] (const char* id, const char* name, const StringArray& choices, int def)
        {
            p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
        };
        auto b = [&] (const String& id, const String& name, bool def)
        {
            p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
        };
        auto i = [&] (const char* id, const char* name, int lo, int hi, int def)
        {
            p.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def));
        };

        auto freqRange = NormalisableRange<float> (20.f, 20000.f, 0.f, 0.25f);

        // OSC A
        c (oscAWave, "Osc A Wave", waveNames, 0);
        i (oscAOct, "Osc A Octave", -2, 2, 0);
        i (oscASemi, "Osc A Semi", -12, 12, 0);
        f (oscAFine, "Osc A Fine", { -100.f, 100.f }, 0.f, "ct");
        f (oscALevel, "Osc A Level", { 0.f, 1.f }, 0.8f);
        i (oscAUnison, "Osc A Unison", 1, 7, 1);
        f (oscADetune, "Osc A Detune", { 0.f, 1.f }, 0.25f);
        f (oscASpread, "Osc A Spread", { 0.f, 1.f }, 0.5f);
        f (oscAShape, "Osc A Shape", { 0.f, 1.f }, 0.5f);
        // OSC B
        c (oscBWave, "Osc B Wave", waveNames, 1);
        i (oscBOct, "Osc B Octave", -2, 2, 0);
        i (oscBSemi, "Osc B Semi", -12, 12, 0);
        f (oscBFine, "Osc B Fine", { -100.f, 100.f }, 0.f, "ct");
        f (oscBLevel, "Osc B Level", { 0.f, 1.f }, 0.0f);
        i (oscBUnison, "Osc B Unison", 1, 7, 1);
        f (oscBDetune, "Osc B Detune", { 0.f, 1.f }, 0.25f);
        f (oscBSpread, "Osc B Spread", { 0.f, 1.f }, 0.5f);
        f (oscBShape, "Osc B Shape", { 0.f, 1.f }, 0.5f);
        b (oscBSync, "Osc B Sync", false);
        f (fmAmount, "FM B>A", { 0.f, 1.f }, 0.f);
        f (ringMod, "Ring Mod", { 0.f, 1.f }, 0.f);
        // Sub / noise / fold
        c (subWave, "Sub Wave", subWaves, 0);
        c (subOct, "Sub Octave", subOcts, 0);
        f (subLevel, "Sub Level", { 0.f, 1.f }, 0.f);
        f (noiseLevel, "Noise Level", { 0.f, 1.f }, 0.f);
        c (noiseColor, "Noise Color", noiseColors, 0);
        f (fold, "Wavefold", { 0.f, 1.f }, 0.f);
        // Filter
        c (filtType, "Filter Type", filterTypes, 0);
        f (filtCutoff, "Cutoff", freqRange, 8000.f, "Hz");
        f (filtRes, "Resonance", { 0.f, 1.f }, 0.2f);
        f (filtDrive, "Filter Drive", { 0.f, 1.f }, 0.1f);
        f (filtEnv, "Filter Env", { -1.f, 1.f }, 0.3f);
        f (filtKey, "Key Track", { 0.f, 1.f }, 0.3f);
        f (fenvA, "F Attack", timeRange (0.001f, 5.f), 0.005f, "s");
        f (fenvD, "F Decay", timeRange (0.005f, 8.f), 0.4f, "s");
        f (fenvS, "F Sustain", { 0.f, 1.f }, 0.2f);
        f (fenvR, "F Release", timeRange (0.005f, 8.f), 0.3f, "s");
        f (aenvA, "A Attack", timeRange (0.001f, 5.f), 0.005f, "s");
        f (aenvD, "A Decay", timeRange (0.005f, 8.f), 0.5f, "s");
        f (aenvS, "A Sustain", { 0.f, 1.f }, 0.8f);
        f (aenvR, "A Release", timeRange (0.005f, 8.f), 0.25f, "s");
        // LFOs
        c (lfo1Wave, "LFO1 Wave", lfoWaves, 0);
        f (lfo1Rate, "LFO1 Rate", timeRange (0.02f, 40.f), 2.f, "Hz");
        b (lfo1Sync, "LFO1 Sync", false);
        c (lfo1Div, "LFO1 Div", divisions, 3);
        c (lfo1Dest, "LFO1 Dest", lfoDests, 2);
        f (lfo1Amt, "LFO1 Amount", { -1.f, 1.f }, 0.f);
        c (lfo2Wave, "LFO2 Wave", lfoWaves, 0);
        f (lfo2Rate, "LFO2 Rate", timeRange (0.02f, 40.f), 5.f, "Hz");
        b (lfo2Sync, "LFO2 Sync", false);
        c (lfo2Div, "LFO2 Div", divisions, 4);
        c (lfo2Dest, "LFO2 Dest", lfoDests, 0);
        f (lfo2Amt, "LFO2 Amount", { -1.f, 1.f }, 0.f);
        // Voice
        c (voiceMode, "Voice Mode", voiceModes, 0);
        f (glide, "Glide", timeRange (0.001f, 2.f), 0.001f, "s");
        f (velSens, "Velocity", { 0.f, 1.f }, 0.5f);
        f (chaos, "CHAOS", { 0.f, 1.f }, 0.f);
        // FX
        c (distMode, "Dist Mode", distModes, 0);
        f (distDrive, "Dist Drive", { 0.f, 1.f }, 0.f);
        f (distTone, "Dist Tone", { 0.f, 1.f }, 0.5f);
        f (distMix, "Dist Mix", { 0.f, 1.f }, 1.f);
        f (distGate, "Dist Gate", { 0.f, 1.f }, 0.f);
        f (crushBits, "Crush Bits", { 2.f, 16.f }, 16.f, "bit");
        f (crushRate, "Crush Rate", { 1.f, 40.f, 0.f, 0.5f }, 1.f, "x");
        f (crushMix, "Crush Mix", { 0.f, 1.f }, 0.f);
        f (chorusRate, "Chorus Rate", timeRange (0.05f, 10.f), 0.6f, "Hz");
        f (chorusDepth, "Chorus Depth", { 0.f, 1.f }, 0.3f);
        f (chorusMix, "Chorus Mix", { 0.f, 1.f }, 0.f);
        c (delayDiv, "Delay Time", divisions, 3);
        f (delayFb, "Delay Feedback", { 0.f, 0.95f }, 0.4f);
        f (delayMix, "Delay Mix", { 0.f, 1.f }, 0.f);
        b (delayPing, "Ping Pong", true);
        f (delayTone, "Delay Tone", { 0.f, 1.f }, 0.5f);
        f (revSize, "Reverb Size", { 0.f, 1.f }, 0.7f);
        f (revDamp, "Reverb Damp", { 0.f, 1.f }, 0.5f);
        f (revMix, "Reverb Mix", { 0.f, 1.f }, 0.1f);
        f (pumpAmt, "Pump", { 0.f, 1.f }, 0.f);
        c (pumpDiv, "Pump Rate", divisions, 2);
        f (masterGain, "Master", { -24.f, 12.f }, 0.f, "dB");
        // Arp
        b (arpOn, "Arp On", false);
        c (arpMode, "Arp Mode", arpModes, 0);
        c (arpDiv, "Arp Rate", divisions, 4);
        i (arpOct, "Arp Octaves", 1, 4, 1);
        f (arpGate, "Arp Gate", { 0.05f, 1.f }, 0.6f);
        f (arpSwing, "Arp Swing", { 0.f, 1.f }, 0.f);
        for (int s = 0; s < 16; ++s) b (arpStep (s), "Step " + String (s + 1), true);
        // MIDI clips
        c (clipSel, "MIDI Clip", cp::clipNames(), 0);
        b (clipPlay, "Clip Play", false);
        i (clipTrans, "Clip Transpose", -24, 24, 0);
        // UI
        c (theme, "Theme", themes, 0);
        // Step sequencer (appended last so older sessions keep their parameter order)
        b (seqOn, "Seq On", false);
        b (seqLatch, "Seq Latch", false);
        c (seqDiv, "Seq Rate", divisions, 4);
        i (seqLen, "Seq Length", 1, 16, 16);
        f (seqGate, "Seq Gate", { 0.05f, 1.f }, 0.55f);
        f (seqSwing, "Seq Swing", { 0.f, 1.f }, 0.f);
        c (seqScale, "Seq Scale", cp::seqScaleNames(), 2);
        i (seqOct, "Seq Octave", -2, 2, 0);
        {
            const auto& def = cp::seqPatterns[0];
            for (int s = 0; s < 16; ++s)
            {
                const String n (s + 1);
                p.push_back (std::make_unique<AudioParameterInt> (ParameterID { seqNote (s), 1 }, "Seq Note " + n, -12, 12, def.notes[s]));
                b (seqStepOn (s), "Seq Step " + n, def.on[s] == 'x');
                b (seqAcc (s), "Seq Accent " + n, def.acc[s] == 'x');
                b (seqTie (s), "Seq Tie " + n, def.tie[s] == 'x');
            }
        }

        return { p.begin(), p.end() };
    }
}
