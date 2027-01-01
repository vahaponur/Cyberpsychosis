#pragma once
#include <JuceHeader.h>
#include "DSP/Params.h"
#include "DSP/Voice.h"
#include "DSP/Effects.h"
#include "DSP/Arp.h"
#include "DSP/MidiClips.h"
#include "DSP/Sequencer.h"
#include "Presets.h"

class CyberpsychosisProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numVoices = 8;
    static constexpr int scopeSize = 2048;

    CyberpsychosisProcessor();
    ~CyberpsychosisProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return (int) getFactoryPresets().size(); }
    int getCurrentProgram() override { return currentPreset.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- API for the editor
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    void loadPreset (int index);
    void randomize();
    juce::String getCurrentPresetName() const;

    // Scope data (lock-free single producer / single consumer)
    void pullScope (std::vector<float>& dest); // copies latest scopeSize samples (mono)
    std::atomic<float> levelL { 0.f }, levelR { 0.f };
    std::atomic<int> arpStep { -1 };
    std::atomic<int> activeVoices { 0 };
    std::atomic<float> hostBpm { 120.f };
    std::atomic<float> clipBeat { 0.f };   // clip player position in beats (for the piano-roll playhead)
    std::atomic<int> lastNote { -1 };      // most recent note-on (piano roll highlight)
    std::atomic<int> seqStep { -1 };       // sequencer step currently playing (-1 = stopped)
    std::atomic<int> seqRoot { -1 };       // key the sequencer is following (-1 = no key received yet)
    double currentBpm() const noexcept { return bpm; }

    // Live modulation snapshot for the UI (Serum-style mod rings / animated filter curve / LFO playheads).
    // now[] = current summed offset per destination (index = dest - 1, see cp::ModSums), span[] = max |offset| reachable.
    struct ModSnapshot
    {
        std::atomic<float> now[cp::ModSums::count] {}, span[cp::ModSums::count] {};
        std::atomic<float> lfo[2] {}, lfoPhase[2] {};
        std::atomic<float> cutoffHz { 8000.f };
        std::atomic<bool> live { false }; // true when the values come from a sounding voice
    };
    ModSnapshot mod;

private:
    void updateParams();
    void renderVoices (juce::AudioBuffer<float>& buf, int start, int num);
    void handleMidi (const juce::MidiMessage& m);
    void noteOn (int note, float vel);
    void noteOff (int note);
    cp::Voice* findFreeVoice();

    std::array<cp::Voice, numVoices> voices;
    cp::SynthParams sp;
    cp::Arp arp;
    cp::ArpParams ap;
    cp::ClipPlayer clipPlayer;
    cp::Sequencer seq;
    cp::SeqParams sq;
    juce::MidiBuffer seqBuffer;
    std::atomic<float>* arpStepP[16] {};
    std::atomic<float> *seqNoteP[16] {}, *seqStepP[16] {}, *seqAccP[16] {}, *seqTieP[16] {};
    cp::LFO ghostLfo[2];      // free-running UI LFOs used while no voice is sounding
    juce::Random ghostRng;
    void publishModSnapshot (int numSamples);
    juce::MidiBuffer arpBuffer;
    std::vector<int> monoStack;
    uint64_t stamp = 0;

    cp::Distortion dist;
    cp::Bitcrusher crusher;
    juce::dsp::Chorus<float> chorus;
    cp::StereoDelay delay;
    juce::dsp::Reverb reverb;
    cp::Pump pump;
    juce::dsp::Limiter<float> limiter;
    juce::SmoothedValue<float> masterGain;
    juce::AudioBuffer<float> wetBuf;

    double sr = 48000.0;
    double ppq = 0.0, bpm = 120.0; bool playing = false;

    std::vector<float> scopeRing;
    std::atomic<int> scopeWrite { 0 };
    std::atomic<int> currentPreset { 0 };

    std::unordered_map<std::string, std::atomic<float>*> raw;
    inline float pv (const char* id) const { return raw.at (id)->load(); }
    inline int pi (const char* id) const { return (int) std::lround (raw.at (id)->load()); }
    inline bool pb (const char* id) const { return raw.at (id)->load() > 0.5f; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CyberpsychosisProcessor)
};
