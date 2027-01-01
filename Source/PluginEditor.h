#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/Widgets.h"
#include "UI/Displays.h"
#include "UI/SeqView.h"

class CyberpsychosisEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int baseW = 1180, baseH = 1074;

    explicit CyberpsychosisEditor (CyberpsychosisProcessor&);
    ~CyberpsychosisEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Content : public juce::Component
    {
    public:
        explicit Content (CyberpsychosisEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintBackground (g); }
        void paintOverChildren (juce::Graphics& g) override { ed.paintOverlay (g); }
        CyberpsychosisEditor& ed;
    };

    void paintBackground (juce::Graphics&);
    void paintOverlay (juce::Graphics&);
    void timerCallback() override;
    void applyTheme();
    void triggerGlitch();
    void refreshPresetBox();

    CyberpsychosisProcessor& proc;
    CyberLookAndFeel lnf;
    Content content { *this };
    int currentThemeIdx = -1;
    bool prevSeqOn = false, prevArpOn = false;

    // header
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, glitchBtn { "GLITCH" }, themeBtn { "HELL MODE" }, panicBtn { "PANIC" };
    std::unique_ptr<Knob> masterKnob;
    juce::Label infoLabel;

    // panels
    std::unique_ptr<Panel> oscAPanel, oscBPanel, mixPanel, filterPanel, fenvPanel, aenvPanel, lfo1Panel, lfo2Panel, chaosPanel, voicePanel, fxPanel, seqPanel, arpPanel, midiPanel;
    juce::OwnedArray<juce::Component> widgets; // owns all knobs/choices/toggles/displays
    std::unique_ptr<StepSeq> stepSeq;
    std::unique_ptr<Scope> scope;
    std::unique_ptr<Meter> meter;
    juce::MidiKeyboardComponent keyboard;

    template <typename T, typename... Args> T* make (Panel& parent, Args&&... args)
    {
        auto* w = new T (std::forward<Args> (args)...);
        widgets.add (w);
        parent.addAndMakeVisible (w);
        return w;
    }

    // glitch animation
    int glitchFrames = 0;
    juce::Image snapshot;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CyberpsychosisEditor)
};
