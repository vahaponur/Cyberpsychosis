#include "Presets.h"
#include "DSP/Params.h"

using V = std::vector<std::pair<juce::String, float>>;

static std::vector<Preset> buildPresets()
{
    using namespace P;
    std::vector<Preset> list;
    auto add = [&] (const char* name, const char* cat, const char* clipName, V v) { list.push_back ({ name, cat, clipName, std::move (v) }); };

    add ("INIT", "CYBER", "CORPO LEAD", {});

    add ("BFG DIVISION", "DOOM", "BFG CHUG", {
        { oscAWave, 0 }, { oscAOct, -1 }, { oscALevel, 0.9f }, { oscAUnison, 1 },
        { oscBWave, 1 }, { oscBOct, -1 }, { oscBShape, 0.3f }, { oscBLevel, 0.6f },
        { subWave, 1 }, { subOct, 0 }, { subLevel, 0.8f }, { fold, 0.3f },
        { filtType, 0 }, { filtCutoff, 900.f }, { filtRes, 0.3f }, { filtDrive, 0.7f }, { filtEnv, 0.6f }, { filtKey, 0.2f },
        { fenvD, 0.25f }, { fenvS, 0.1f }, { aenvA, 0.001f }, { aenvD, 0.3f }, { aenvS, 0.9f }, { aenvR, 0.15f },
        { distMode, 5 }, { distDrive, 0.75f }, { distTone, 0.45f }, { distGate, 0.6f }, { revMix, 0.05f },
        { voiceMode, 1 }, { glide, 0.02f } });

    add ("RIP & TEAR", "DOOM", "RIP & TEAR LEAD", {
        { oscAWave, 4 }, { oscAUnison, 3 }, { oscADetune, 0.3f }, { oscAShape, 0.5f },
        { oscBWave, 0 }, { oscBSemi, 7 }, { oscBLevel, 0.5f },
        { filtType, 6 }, { filtCutoff, 2500.f }, { filtRes, 0.5f }, { filtDrive, 0.6f }, { filtEnv, 0.3f },
        { aenvS, 1.f }, { aenvR, 0.3f },
        { distMode, 3 }, { distDrive, 0.6f }, { distTone, 0.6f },
        { delayDiv, 3 }, { delayMix, 0.25f }, { delayFb, 0.35f }, { revMix, 0.2f },
        { voiceMode, 2 }, { glide, 0.05f },
        { lfo1Wave, 0 }, { lfo1Rate, 5.5f }, { lfo1Dest, 1 }, { lfo1Amt, 0.03f },
        { lfo2Wave, 5 }, { lfo2Rate, 0.4f }, { lfo2Dest, 2 }, { lfo2Amt, 0.2f } });

    add ("ARGENT ENERGY", "DOOM", "ARGENT PAD", {
        { oscAWave, 0 }, { oscAUnison, 7 }, { oscADetune, 0.5f }, { oscASpread, 1.f },
        { oscBWave, 2 }, { oscBOct, -1 }, { oscBLevel, 0.5f }, { noiseLevel, 0.08f }, { noiseColor, 1 },
        { filtType, 2 }, { filtCutoff, 1800.f }, { filtRes, 0.3f }, { filtEnv, 0.2f },
        { fenvA, 1.5f }, { fenvD, 2.f }, { fenvS, 0.5f }, { aenvA, 0.8f }, { aenvS, 1.f }, { aenvR, 1.5f },
        { lfo1Wave, 1 }, { lfo1Rate, 0.15f }, { lfo1Dest, 2 }, { lfo1Amt, 0.4f },
        { distMode, 2 }, { distDrive, 0.4f }, { chorusMix, 0.4f }, { revMix, 0.6f }, { revSize, 0.9f } });

    add ("HELL KNIGHT STOMP", "DOOM", "HELL STOMP", {
        { oscAWave, 3 }, { oscAShape, 0.8f }, { oscAOct, -1 }, { subWave, 0 }, { subLevel, 0.9f }, { fold, 0.5f },
        { filtType, 0 }, { filtCutoff, 400.f }, { filtRes, 0.1f }, { filtDrive, 0.9f }, { filtEnv, 0.9f },
        { fenvD, 0.12f }, { fenvS, 0.f }, { aenvD, 0.4f }, { aenvS, 0.3f }, { aenvR, 0.1f },
        { distMode, 1 }, { distDrive, 0.7f }, { distGate, 0.4f },
        { crushBits, 8.f }, { crushRate, 3.f }, { crushMix, 0.3f }, { voiceMode, 1 } });

    add ("CACODEMON DRONE", "DOOM", "CACODEMON DRONE", {
        { oscAWave, 1 }, { oscAShape, 0.2f }, { oscAUnison, 5 }, { oscADetune, 0.15f }, { oscAOct, -2 },
        { oscBWave, 3 }, { oscBOct, -1 }, { fmAmount, 0.45f }, { ringMod, 0.3f }, { oscBLevel, 0.3f },
        { filtType, 1 }, { filtCutoff, 600.f }, { filtRes, 0.6f }, { filtDrive, 0.5f },
        { lfo1Wave, 4 }, { lfo1Sync, 1 }, { lfo1Div, 3 }, { lfo1Dest, 2 }, { lfo1Amt, 0.5f },
        { lfo2Wave, 5 }, { lfo2Rate, 0.3f }, { lfo2Dest, 1 }, { lfo2Amt, 0.05f },
        { aenvA, 0.3f }, { aenvS, 1.f }, { aenvR, 2.f },
        { distMode, 0 }, { distDrive, 0.5f }, { delayDiv, 6 }, { delayFb, 0.4f }, { delayMix, 0.3f }, { revMix, 0.4f } });

    add ("ICON OF SIN", "DOOM", "ICON OF SIN RIFF", {
        { oscAWave, 0 }, { oscAUnison, 7 }, { oscADetune, 0.4f }, { oscASpread, 0.8f }, { oscAOct, -1 },
        { oscBWave, 4 }, { oscBUnison, 3 }, { oscBShape, 0.7f }, { oscBLevel, 0.7f },
        { subWave, 1 }, { subLevel, 0.5f },
        { filtType, 0 }, { filtCutoff, 1500.f }, { filtRes, 0.25f }, { filtDrive, 0.8f }, { filtEnv, 0.4f },
        { aenvS, 1.f }, { aenvR, 0.2f },
        { distMode, 5 }, { distDrive, 0.85f }, { distTone, 0.5f }, { distGate, 0.7f },
        { pumpAmt, 0.5f }, { pumpDiv, 2 }, { crushMix, 0.2f }, { crushBits, 6.f }, { revMix, 0.15f },
        { voiceMode, 1 }, { glide, 0.03f } });

    add ("NIGHT CITY ARP", "CYBER", "NIGHT CITY CHORDS", {
        { arpOn, 1 }, { arpMode, 0 }, { arpDiv, 4 }, { arpOct, 2 }, { arpGate, 0.5f },
        { arpStep (2), 0 }, { arpStep (5), 0 }, { arpStep (10), 0 }, { arpStep (13), 0 },
        { oscAWave, 1 }, { oscAShape, 0.35f }, { oscAUnison, 2 }, { oscADetune, 0.1f },
        { oscBWave, 0 }, { oscBOct, 1 }, { oscBLevel, 0.4f },
        { filtType, 2 }, { filtCutoff, 1200.f }, { filtRes, 0.4f }, { filtEnv, 0.7f }, { filtKey, 0.5f },
        { fenvD, 0.2f }, { fenvS, 0.05f }, { aenvD, 0.25f }, { aenvS, 0.4f }, { aenvR, 0.3f },
        { delayDiv, 9 }, { delayFb, 0.45f }, { delayMix, 0.35f }, { revMix, 0.3f }, { revSize, 0.8f },
        { chorusMix, 0.25f }, { pumpAmt, 0.3f }, { lfo1Sync, 1 }, { lfo1Div, 0 }, { lfo1Wave, 1 }, { lfo1Dest, 2 }, { lfo1Amt, 0.3f } });

    add ("NETRUNNER PLUCK", "CYBER", "NETRUNNER PLUCK", {
        { oscAWave, 2 }, { oscAUnison, 3 }, { oscADetune, 0.2f },
        { oscBWave, 1 }, { oscBOct, 1 }, { oscBLevel, 0.5f },
        { filtType, 0 }, { filtCutoff, 700.f }, { filtRes, 0.35f }, { filtEnv, 0.9f }, { filtKey, 0.6f },
        { fenvA, 0.001f }, { fenvD, 0.12f }, { fenvS, 0.f }, { fenvR, 0.2f },
        { aenvD, 0.3f }, { aenvS, 0.2f }, { aenvR, 0.4f },
        { delayDiv, 4 }, { delayFb, 0.5f }, { delayMix, 0.4f }, { delayTone, 0.4f }, { revMix, 0.35f },
        { crushBits, 10.f }, { crushMix, 0.3f }, { crushRate, 2.f } });

    add ("CHROME PAD", "CYBER", "CHROME PAD", {
        { oscAWave, 0 }, { oscAUnison, 7 }, { oscADetune, 0.35f }, { oscASpread, 1.f },
        { oscBWave, 2 }, { oscBFine, 8.f }, { oscBLevel, 0.6f }, { oscBUnison, 3 },
        { filtType, 2 }, { filtCutoff, 2500.f }, { filtRes, 0.2f }, { filtEnv, 0.2f },
        { fenvA, 1.5f }, { fenvD, 2.f }, { fenvS, 0.5f }, { aenvA, 1.2f }, { aenvD, 1.f }, { aenvS, 1.f }, { aenvR, 2.5f },
        { lfo1Wave, 0 }, { lfo1Rate, 0.2f }, { lfo1Dest, 2 }, { lfo1Amt, 0.25f },
        { lfo2Wave, 0 }, { lfo2Rate, 0.3f }, { lfo2Dest, 8 }, { lfo2Amt, 0.6f },
        { chorusMix, 0.5f }, { chorusDepth, 0.4f }, { revMix, 0.6f }, { revSize, 0.95f },
        { delayDiv, 2 }, { delayMix, 0.2f }, { delayFb, 0.5f }, { distMode, 2 }, { distDrive, 0.25f } });

    add ("CYBERPSYCHO SCREAM", "CYBER", "CYBERPSYCHO SCREAM", {
        { oscAWave, 4 }, { oscAShape, 0.9f }, { oscAUnison, 5 }, { oscADetune, 0.6f },
        { oscBWave, 3 }, { oscBOct, 1 }, { oscBSemi, 5 }, { fmAmount, 0.8f }, { oscBSync, 1 }, { ringMod, 0.4f },
        { filtType, 6 }, { filtCutoff, 3000.f }, { filtRes, 0.85f }, { filtDrive, 0.9f },
        { lfo1Wave, 2 }, { lfo1Rate, 8.f }, { lfo1Dest, 2 }, { lfo1Amt, -0.5f },
        { lfo2Wave, 4 }, { lfo2Rate, 12.f }, { lfo2Dest, 1 }, { lfo2Amt, 0.3f },
        { aenvS, 1.f }, { distMode, 3 }, { distDrive, 0.9f }, { distTone, 0.7f },
        { crushBits, 5.f }, { crushRate, 8.f }, { crushMix, 0.5f },
        { delayDiv, 8 }, { delayMix, 0.3f }, { delayFb, 0.6f }, { revMix, 0.4f }, { chaos, 0.4f }, { voiceMode, 1 } });

    add ("SAMURAI LEAD", "CYBER", "SAMURAI RIFF", {
        { oscAWave, 0 }, { oscAUnison, 2 }, { oscADetune, 0.12f },
        { oscBWave, 1 }, { oscBShape, 0.5f }, { oscBSemi, 12 }, { oscBLevel, 0.3f },
        { filtType, 0 }, { filtCutoff, 3500.f }, { filtRes, 0.3f }, { filtDrive, 0.6f }, { filtEnv, 0.2f },
        { aenvA, 0.01f }, { aenvS, 1.f }, { aenvR, 0.3f },
        { distMode, 0 }, { distDrive, 0.7f }, { distTone, 0.55f },
        { lfo1Wave, 0 }, { lfo1Rate, 5.f }, { lfo1Dest, 1 }, { lfo1Amt, 0.025f },
        { delayDiv, 3 }, { delayMix, 0.3f }, { delayFb, 0.3f }, { revMix, 0.25f }, { chorusMix, 0.2f },
        { voiceMode, 2 }, { glide, 0.06f } });

    add ("MANCUBUS SUB", "DOOM", "MANCUBUS 808", {
        { oscAWave, 3 }, { oscAOct, -1 }, { subWave, 0 }, { subOct, 1 }, { subLevel, 1.f },
        { oscBWave, 2 }, { oscBOct, -1 }, { oscBLevel, 0.3f },
        { filtType, 0 }, { filtCutoff, 300.f }, { filtRes, 0.f }, { filtDrive, 0.4f }, { filtEnv, 0.3f },
        { fenvD, 0.3f }, { fenvS, 0.3f }, { aenvD, 0.5f }, { aenvS, 1.f }, { aenvR, 0.2f },
        { distMode, 2 }, { distDrive, 0.5f }, { distTone, 0.3f }, { distMix, 0.8f }, { voiceMode, 1 }, { glide, 0.01f } });

    add ("MILITECH STAB", "CYBER", "MILITECH STABS", {
        { oscAWave, 1 }, { oscAShape, 0.3f }, { oscAUnison, 4 }, { oscADetune, 0.3f },
        { oscBWave, 0 }, { oscBSemi, -12 }, { oscBLevel, 0.6f }, { oscBUnison, 2 }, { noiseLevel, 0.1f },
        { filtType, 4 }, { filtCutoff, 1200.f }, { filtRes, 0.5f }, { filtEnv, 0.8f },
        { fenvD, 0.15f }, { fenvS, 0.f }, { aenvD, 0.2f }, { aenvS, 0.f }, { aenvR, 0.3f },
        { distMode, 1 }, { distDrive, 0.5f }, { distTone, 0.6f },
        { delayDiv, 3 }, { delayMix, 0.3f }, { delayFb, 0.4f }, { revMix, 0.3f }, { pumpAmt, 0.4f } });

    add ("GLITCH DAEMON", "CYBER", "GLITCH DAEMON", {
        { oscAWave, 1 }, { oscAShape, 0.5f }, { oscBWave, 5 }, { oscBLevel, 0.2f },
        { lfo1Wave, 4 }, { lfo1Sync, 1 }, { lfo1Div, 4 }, { lfo1Dest, 4 }, { lfo1Amt, 1.f },
        { lfo2Wave, 4 }, { lfo2Sync, 1 }, { lfo2Div, 5 }, { lfo2Dest, 1 }, { lfo2Amt, 0.5f },
        { filtType, 2 }, { filtCutoff, 2000.f }, { filtRes, 0.5f },
        { crushBits, 6.f }, { crushRate, 10.f }, { crushMix, 0.7f }, { distMode, 4 }, { distDrive, 0.6f },
        { delayDiv, 4 }, { delayFb, 0.7f }, { delayMix, 0.4f }, { delayTone, 0.7f },
        { arpOn, 1 }, { arpMode, 3 }, { arpDiv, 4 }, { arpOct, 3 }, { arpGate, 0.3f } });

    add ("AFTERLIFE PAD", "CYBER", "AFTERLIFE PAD", {
        { oscAWave, 2 }, { oscAUnison, 5 }, { oscADetune, 0.3f }, { oscAOct, -1 },
        { oscBWave, 0 }, { oscBLevel, 0.35f }, { oscBFine, -7.f }, { oscBUnison, 3 }, { noiseLevel, 0.1f }, { noiseColor, 1 },
        { filtType, 1 }, { filtCutoff, 900.f }, { filtRes, 0.4f },
        { lfo1Wave, 5 }, { lfo1Rate, 0.1f }, { lfo1Dest, 2 }, { lfo1Amt, 0.6f },
        { lfo2Wave, 0 }, { lfo2Rate, 0.08f }, { lfo2Dest, 8 }, { lfo2Amt, 0.8f },
        { aenvA, 2.f }, { aenvS, 1.f }, { aenvR, 4.f }, { fenvA, 3.f }, { fenvS, 1.f },
        { chorusMix, 0.6f }, { chorusDepth, 0.5f }, { chorusRate, 0.2f },
        { revMix, 0.75f }, { revSize, 1.f }, { revDamp, 0.3f }, { delayDiv, 1 }, { delayFb, 0.6f }, { delayMix, 0.3f },
        { distMode, 2 }, { distDrive, 0.3f } });

    add ("DOOMSLAYER RIFF", "DOOM", "DOOMSLAYER GALLOP", {
        { arpOn, 1 }, { arpMode, 4 }, { arpDiv, 4 }, { arpOct, 1 }, { arpGate, 0.45f },
        { arpStep (1), 0 }, { arpStep (4), 0 }, { arpStep (6), 0 }, { arpStep (9), 0 }, { arpStep (12), 0 }, { arpStep (15), 0 },
        { oscAWave, 0 }, { oscAOct, -1 }, { oscAUnison, 2 }, { oscADetune, 0.15f },
        { oscBWave, 1 }, { oscBOct, -1 }, { oscBShape, 0.25f }, { oscBLevel, 0.7f }, { oscBSync, 1 }, { oscBSemi, 7 },
        { subWave, 1 }, { subLevel, 0.7f },
        { filtType, 0 }, { filtCutoff, 1000.f }, { filtRes, 0.35f }, { filtDrive, 0.9f }, { filtEnv, 0.8f },
        { fenvD, 0.1f }, { fenvS, 0.1f }, { aenvD, 0.15f }, { aenvS, 0.6f }, { aenvR, 0.08f },
        { distMode, 5 }, { distDrive, 0.8f }, { distGate, 0.5f }, { distTone, 0.45f },
        { pumpAmt, 0.6f }, { pumpDiv, 3 }, { crushMix, 0.15f }, { crushBits, 7.f }, { voiceMode, 1 } });

    add ("VOODOO BOYS WOBBLE", "CYBER", "VOODOO WOBBLE", {
        { oscAWave, 0 }, { oscAOct, -1 }, { oscAUnison, 3 }, { oscADetune, 0.25f },
        { oscBWave, 1 }, { oscBOct, -2 }, { oscBLevel, 0.6f },
        { filtType, 0 }, { filtCutoff, 500.f }, { filtRes, 0.7f }, { filtDrive, 0.5f },
        { lfo1Wave, 1 }, { lfo1Sync, 1 }, { lfo1Div, 2 }, { lfo1Dest, 2 }, { lfo1Amt, 0.8f },
        { aenvS, 1.f }, { distMode, 0 }, { distDrive, 0.4f }, { voiceMode, 1 } });

    add ("ARASAKA CHOIR", "CYBER", "ARASAKA CHOIR", {
        { oscAWave, 3 }, { oscAShape, 0.4f }, { oscAUnison, 3 }, { oscADetune, 0.1f },
        { oscBWave, 3 }, { oscBOct, 1 }, { oscBSemi, 7 }, { fmAmount, 0.5f }, { oscBLevel, 0.f },
        { filtType, 2 }, { filtCutoff, 6000.f }, { filtRes, 0.1f },
        { aenvA, 0.4f }, { aenvD, 1.f }, { aenvS, 0.7f }, { aenvR, 2.f },
        { lfo1Wave, 0 }, { lfo1Rate, 0.5f }, { lfo1Dest, 5 }, { lfo1Amt, 0.3f },
        { chorusMix, 0.4f }, { revMix, 0.6f }, { revSize, 0.9f }, { delayDiv, 6 }, { delayMix, 0.3f } });

    add ("GORE NEST PERC", "DOOM", "GORE NEST HITS", {
        { oscAWave, 5 }, { oscALevel, 1.f }, { oscBWave, 1 }, { oscBOct, -2 }, { oscBShape, 0.1f }, { oscBLevel, 0.5f },
        { filtType, 4 }, { filtCutoff, 900.f }, { filtRes, 0.8f }, { filtEnv, 1.f }, { filtKey, 1.f },
        { fenvD, 0.08f }, { fenvS, 0.f }, { aenvD, 0.12f }, { aenvS, 0.f }, { aenvR, 0.1f },
        { distMode, 1 }, { distDrive, 0.9f }, { distTone, 0.6f },
        { crushBits, 4.f }, { crushRate, 6.f }, { crushMix, 0.6f },
        { delayDiv, 4 }, { delayFb, 0.5f }, { delayMix, 0.3f }, { revMix, 0.2f } });

    return list;
}

const std::vector<Preset>& getFactoryPresets()
{
    static const std::vector<Preset> presets = buildPresets();
    return presets;
}
