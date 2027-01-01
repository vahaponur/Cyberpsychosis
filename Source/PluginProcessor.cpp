#include "PluginProcessor.h"
#include "PluginEditor.h"

CyberpsychosisProcessor::CyberpsychosisProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", P::createLayout())
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            raw[rp->paramID.toStdString()] = apvts.getRawParameterValue (rp->paramID);
    scopeRing.assign (scopeSize * 2, 0.f);
    for (int i = 0; i < 16; ++i)
    {
        arpStepP[i] = apvts.getRawParameterValue (P::arpStep (i));
        seqNoteP[i] = apvts.getRawParameterValue (P::seqNote (i)); seqStepP[i] = apvts.getRawParameterValue (P::seqStepOn (i));
        seqAccP[i] = apvts.getRawParameterValue (P::seqAcc (i)); seqTieP[i] = apvts.getRawParameterValue (P::seqTie (i));
    }
}

void CyberpsychosisProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare ((float) sr);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) samplesPerBlock, 2 };
    dist.prepare (sr, samplesPerBlock);
    chorus.prepare (spec); chorus.reset();
    delay.prepare (sr, samplesPerBlock);
    reverb.prepare (spec); reverb.reset();
    limiter.prepare (spec); limiter.setThreshold (-1.0f); limiter.setRelease (60.f);
    masterGain.reset (sr, 0.02);
    arp.reset(); clipPlayer.reset(); seq.reset();
    setLatencySamples ((int) dist.os->getLatencyInSamples());
}

bool CyberpsychosisProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CyberpsychosisProcessor::updateParams()
{
    sp.waveA = pi (P::oscAWave); sp.octA = pi (P::oscAOct); sp.semiA = pi (P::oscASemi); sp.fineA = pv (P::oscAFine);
    sp.levelA = pv (P::oscALevel); sp.unisonA = pi (P::oscAUnison); sp.detuneA = pv (P::oscADetune); sp.spreadA = pv (P::oscASpread); sp.shapeA = pv (P::oscAShape);
    sp.waveB = pi (P::oscBWave); sp.octB = pi (P::oscBOct); sp.semiB = pi (P::oscBSemi); sp.fineB = pv (P::oscBFine);
    sp.levelB = pv (P::oscBLevel); sp.unisonB = pi (P::oscBUnison); sp.detuneB = pv (P::oscBDetune); sp.spreadB = pv (P::oscBSpread); sp.shapeB = pv (P::oscBShape);
    sp.sync = pb (P::oscBSync); sp.fm = pv (P::fmAmount); sp.ring = pv (P::ringMod);
    sp.subWave = pi (P::subWave); sp.subOct = pi (P::subOct); sp.subLevel = pv (P::subLevel);
    sp.noiseLevel = pv (P::noiseLevel); sp.noiseColor = pi (P::noiseColor); sp.fold = pv (P::fold);
    sp.filtType = pi (P::filtType); sp.cutoff = pv (P::filtCutoff); sp.res = pv (P::filtRes); sp.fdrive = pv (P::filtDrive);
    sp.fenvAmt = pv (P::filtEnv); sp.keyTrack = pv (P::filtKey);
    sp.fa = pv (P::fenvA); sp.fd = pv (P::fenvD); sp.fs = pv (P::fenvS); sp.fr = pv (P::fenvR);
    sp.aa = pv (P::aenvA); sp.ad = pv (P::aenvD); sp.as = pv (P::aenvS); sp.ar = pv (P::aenvR);
    const float beatHz = (float) (bpm / 60.0);
    sp.lfoWave[0] = pi (P::lfo1Wave); sp.lfoDest[0] = pi (P::lfo1Dest); sp.lfoAmt[0] = pv (P::lfo1Amt);
    sp.lfoRate[0] = pb (P::lfo1Sync) ? beatHz / P::divisionBeats[pi (P::lfo1Div)] : pv (P::lfo1Rate);
    sp.lfoWave[1] = pi (P::lfo2Wave); sp.lfoDest[1] = pi (P::lfo2Dest); sp.lfoAmt[1] = pv (P::lfo2Amt);
    sp.lfoRate[1] = pb (P::lfo2Sync) ? beatHz / P::divisionBeats[pi (P::lfo2Div)] : pv (P::lfo2Rate);
    sp.voiceMode = pi (P::voiceMode); sp.glide = pv (P::glide); sp.velSens = pv (P::velSens); sp.chaos = pv (P::chaos);

    ap.on = pb (P::arpOn); ap.mode = pi (P::arpMode); ap.beats = P::divisionBeats[pi (P::arpDiv)];
    ap.octaves = pi (P::arpOct); ap.gate = pv (P::arpGate); ap.swing = pv (P::arpSwing);
    for (int s = 0; s < 16; ++s) ap.steps[s] = arpStepP[s]->load() > 0.5f;

    sq.on = pb (P::seqOn); sq.latch = pb (P::seqLatch); sq.beats = P::divisionBeats[pi (P::seqDiv)]; sq.len = pi (P::seqLen);
    sq.gate = pv (P::seqGate); sq.swing = pv (P::seqSwing); sq.scale = pi (P::seqScale); sq.oct = pi (P::seqOct);
    for (int s = 0; s < 16; ++s)
    {
        sq.note[s] = (int) std::lround (seqNoteP[s]->load()); sq.stepOn[s] = seqStepP[s]->load() > 0.5f;
        sq.acc[s] = seqAccP[s]->load() > 0.5f; sq.tie[s] = seqTieP[s]->load() > 0.5f;
    }
    if (sq.on) ap.on = false; // the sequencer already turns held keys into a line; it wins over the arp
}

cp::Voice* CyberpsychosisProcessor::findFreeVoice()
{
    for (auto& v : voices) if (! v.isActive()) return &v;
    cp::Voice* best = nullptr;
    for (auto& v : voices) if (v.isReleasing() && (best == nullptr || v.startStamp < best->startStamp)) best = &v;
    if (best) return best;
    for (auto& v : voices) if (best == nullptr || v.startStamp < best->startStamp) best = &v;
    return best;
}

void CyberpsychosisProcessor::noteOn (int note, float vel)
{
    ++stamp;
    if (sp.voiceMode == 0)
    {
        auto* v = findFreeVoice();
        v->noteOn (note, vel, sp, false, -1.f, stamp);
    }
    else
    {
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);
        auto& v = voices[0];
        const bool legato = sp.voiceMode == 2 && v.isActive() && v.held;
        const float from = v.isActive() ? v.currentPitch : -1.f;
        v.noteOn (note, vel, sp, legato, from, stamp);
        for (int i = 1; i < numVoices; ++i) voices[(size_t) i].noteOff();
    }
}

void CyberpsychosisProcessor::noteOff (int note)
{
    if (sp.voiceMode == 0)
    {
        for (auto& v : voices) if (v.note == note && v.held) v.noteOff();
    }
    else
    {
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        auto& v = voices[0];
        if (v.note == note)
        {
            if (! monoStack.empty())
            {
                const int prev = monoStack.back();
                v.noteOn (prev, v.velocity, sp, true, v.currentPitch, stamp);
            }
            else v.noteOff();
        }
    }
}

void CyberpsychosisProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) { noteOn (m.getNoteNumber(), m.getFloatVelocity()); lastNote.store (m.getNoteNumber()); }
    else if (m.isNoteOff()) noteOff (m.getNoteNumber());
    else if (m.isPitchWheel()) sp.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.f * 2.f;
    else if (m.isController() && m.getControllerNumber() == 1) sp.modWheel = (float) m.getControllerValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& v : voices) v.kill(); monoStack.clear(); }
}

void CyberpsychosisProcessor::renderVoices (juce::AudioBuffer<float>& buf, int start, int num)
{
    if (num <= 0) return;
    auto* L = buf.getWritePointer (0) + start;
    auto* R = buf.getWritePointer (1) + start;
    for (auto& v : voices) v.render (sp, L, R, num);
}

void CyberpsychosisProcessor::publishModSnapshot (int numSamples)
{
    // reachable span per destination (sum of |amount| of every LFO routed there, plus the chaos push)
    cp::ModSums span;
    for (int k = 0; k < 2; ++k) span.add (sp.lfoDest[k], std::abs (sp.lfoAmt[k]));
    span.addChaos (sp.chaos, 1.f);
    for (int i = 0; i < cp::ModSums::count; ++i) mod.span[i].store (std::abs (span.v[i]));

    const cp::Voice* disp = nullptr;
    for (auto& v : voices)
        if (v.isActive() && (disp == nullptr || v.startStamp > disp->startStamp)) disp = &v;

    if (disp != nullptr)
    {
        for (int i = 0; i < cp::ModSums::count; ++i) mod.now[i].store (disp->uiMod.v[i]);
        for (int k = 0; k < 2; ++k) { mod.lfo[k].store (disp->uiLfo[k]); mod.lfoPhase[k].store (disp->uiLfoPhase[k]); }
        mod.cutoffHz.store (disp->uiCutoffHz);
        mod.live.store (true);
        return;
    }

    // idle: keep the UI breathing with free-running LFOs (one step per block)
    cp::ModSums m;
    for (int k = 0; k < 2; ++k)
    {
        ghostLfo[k].setRate (juce::jmin (sp.lfoRate[k] * (float) numSamples, (float) sr * 0.5f), (float) sr);
        const float v = ghostLfo[k].process (sp.lfoWave[k]) * sp.lfoAmt[k];
        m.add (sp.lfoDest[k], v);
        mod.lfo[k].store (v); mod.lfoPhase[k].store (ghostLfo[k].phase);
    }
    m.addChaos (sp.chaos, ghostRng.nextFloat() * 2.f - 1.f);
    for (int i = 0; i < cp::ModSums::count; ++i) mod.now[i].store (m.v[i]);
    mod.cutoffHz.store (sp.cutoff * std::exp2 (m.cut() + sp.modWheel * 2.f));
    mod.live.store (false);
}

void CyberpsychosisProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b > 0 ? *b : 120.0;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    }
    hostBpm.store ((float) bpm);

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    updateParams();

    clipPlayer.process (midi, n, sr, bpm, playing, ppq, pb (P::clipPlay), pi (P::clipSel), pi (P::clipTrans));
    clipBeat.store ((float) clipPlayer.positionBeats());

    // held keys / clip notes -> sequencer (key follower) -> arp -> voices
    seqBuffer.clear();
    seq.process (midi, seqBuffer, n, sr, bpm, playing, ppq, sq);
    seqStep.store (seq.currentStep()); seqRoot.store (seq.rootNote());

    arpBuffer.clear();
    arp.process (seqBuffer, arpBuffer, n, sr, bpm, playing, ppq, ap);
    arpStep.store (arp.isRunning() ? arp.currentStep() : -1);

    int pos = 0;
    for (const auto meta : arpBuffer)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        renderVoices (buffer, pos, at - pos);
        pos = at;
        handleMidi (meta.getMessage());
    }
    renderVoices (buffer, pos, n - pos);

    int act = 0; for (auto& v : voices) if (v.isActive()) ++act;
    activeVoices.store (act);
    publishModSnapshot (n);

    // --- FX chain
    const float chaos = pv (P::chaos);
    dist.process (buffer, pi (P::distMode), juce::jlimit (0.f, 1.f, pv (P::distDrive) + chaos * 0.5f), pv (P::distTone),
                  juce::jmax (pv (P::distMix), chaos > 0.f ? juce::jmin (1.f, chaos * 1.5f) : 0.f), pv (P::distGate));
    crusher.process (buffer, juce::jlimit (2.f, 16.f, pv (P::crushBits) - chaos * 6.f), pv (P::crushRate) + chaos * 6.f,
                     juce::jmax (pv (P::crushMix), chaos * 0.5f));

    {
        juce::dsp::AudioBlock<float> block (buffer);
        chorus.setRate (pv (P::chorusRate)); chorus.setDepth (pv (P::chorusDepth)); chorus.setMix (pv (P::chorusMix));
        chorus.setCentreDelay (12.f); chorus.setFeedback (0.1f);
        if (pv (P::chorusMix) > 0.001f) chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    delay.process (buffer, (float) (P::divisionBeats[pi (P::delayDiv)] * 60.0 / bpm), pv (P::delayFb), pv (P::delayMix),
                   pb (P::delayPing), pv (P::delayTone));

    if (pv (P::revMix) > 0.001f)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = pv (P::revSize); rp.damping = pv (P::revDamp); rp.wetLevel = pv (P::revMix) * 0.8f;
        rp.dryLevel = 1.f - pv (P::revMix) * 0.4f; rp.width = 1.f;
        reverb.setParameters (rp);
        juce::dsp::AudioBlock<float> block (buffer);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    pump.process (buffer, pv (P::pumpAmt), P::divisionBeats[pi (P::pumpDiv)], bpm, sr, ppq, playing);

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (pv (P::masterGain)));
    masterGain.applyGain (buffer, n);
    {
        juce::dsp::AudioBlock<float> block (buffer);
        limiter.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // --- scope + meters
    {
        const auto* L = buffer.getReadPointer (0);
        const auto* R = buffer.getReadPointer (1);
        int w = scopeWrite.load();
        const int ringSize = (int) scopeRing.size();
        for (int i = 0; i < n; ++i) { scopeRing[(size_t) w] = 0.5f * (L[i] + R[i]); w = (w + 1) % ringSize; }
        scopeWrite.store (w);
        const float pl = buffer.getMagnitude (0, 0, n), pr = buffer.getMagnitude (1, 0, n);
        levelL.store (juce::jmax (pl, levelL.load() * 0.8f));
        levelR.store (juce::jmax (pr, levelR.load() * 0.8f));
    }
}

void CyberpsychosisProcessor::pullScope (std::vector<float>& dest)
{
    dest.resize (scopeSize);
    const int ringSize = (int) scopeRing.size();
    int start = scopeWrite.load() - scopeSize; if (start < 0) start += ringSize;
    for (int i = 0; i < scopeSize; ++i) dest[(size_t) i] = scopeRing[(size_t) ((start + i) % ringSize)];
}

// --- presets / state
void CyberpsychosisProcessor::setCurrentProgram (int index) { loadPreset (index); }
const juce::String CyberpsychosisProcessor::getProgramName (int index)
{
    auto& list = getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) list.size()) ? list[(size_t) index].name : juce::String();
}
juce::String CyberpsychosisProcessor::getCurrentPresetName() const { return const_cast<CyberpsychosisProcessor*> (this)->getProgramName (currentPreset.load()); }

void CyberpsychosisProcessor::loadPreset (int index)
{
    auto& list = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    currentPreset.store (index);
    const auto& preset = list[(size_t) index];
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != P::theme && rp->paramID != P::masterGain && ! rp->paramID.startsWith ("seq_")) // your sequence survives preset browsing
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& [id, value] : preset.values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    if (auto* rp = apvts.getParameter (P::clipSel))
        rp->setValueNotifyingHost (rp->convertTo0to1 ((float) cp::findClip (preset.clip)));
    if (pb (P::seqOn)) // a running sequence keeps playing through preset changes, so the preset's arp stays off
        if (auto* rp = apvts.getParameter (P::arpOn)) rp->setValueNotifyingHost (0.f);
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

void CyberpsychosisProcessor::randomize()
{
    juce::Random r;
    auto set = [&] (const juce::String& id, float v) { if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (v)); };
    auto rf = [&] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    set (P::oscAWave, (float) r.nextInt (5)); set (P::oscBWave, (float) r.nextInt (5));
    set (P::oscAOct, (float) (r.nextInt (3) - 1)); set (P::oscBOct, (float) (r.nextInt (3) - 1));
    set (P::oscBSemi, r.nextBool() ? 0.f : (float) (r.nextInt (13) - 6));
    set (P::oscAUnison, (float) (1 + r.nextInt (7))); set (P::oscBUnison, (float) (1 + r.nextInt (5)));
    set (P::oscADetune, rf (0.f, 0.6f)); set (P::oscASpread, rf (0.2f, 1.f)); set (P::oscAShape, rf (0.1f, 0.9f)); set (P::oscBShape, rf (0.1f, 0.9f));
    set (P::oscALevel, rf (0.5f, 1.f)); set (P::oscBLevel, rf (0.f, 0.9f)); set (P::subLevel, r.nextBool() ? rf (0.2f, 0.9f) : 0.f);
    set (P::noiseLevel, r.nextInt (3) == 0 ? rf (0.05f, 0.3f) : 0.f);
    set (P::fmAmount, r.nextInt (3) == 0 ? rf (0.1f, 0.7f) : 0.f); set (P::oscBSync, r.nextInt (4) == 0 ? 1.f : 0.f);
    set (P::fold, r.nextBool() ? rf (0.f, 0.6f) : 0.f); set (P::ringMod, r.nextInt (5) == 0 ? rf (0.2f, 0.8f) : 0.f);
    set (P::filtType, (float) r.nextInt (7)); set (P::filtCutoff, rf (150.f, 9000.f)); set (P::filtRes, rf (0.05f, 0.8f));
    set (P::filtDrive, rf (0.f, 0.8f)); set (P::filtEnv, rf (-0.3f, 0.9f)); set (P::filtKey, rf (0.f, 0.8f));
    set (P::fenvA, rf (0.001f, 0.3f)); set (P::fenvD, rf (0.05f, 1.5f)); set (P::fenvS, rf (0.f, 0.8f)); set (P::fenvR, rf (0.05f, 1.f));
    set (P::aenvA, r.nextInt (3) == 0 ? rf (0.05f, 1.f) : rf (0.001f, 0.02f)); set (P::aenvD, rf (0.1f, 1.5f)); set (P::aenvS, rf (0.2f, 1.f)); set (P::aenvR, rf (0.05f, 1.2f));
    set (P::lfo1Wave, (float) r.nextInt (6)); set (P::lfo1Rate, rf (0.1f, 10.f)); set (P::lfo1Dest, (float) r.nextInt (9)); set (P::lfo1Amt, rf (-0.6f, 0.6f));
    set (P::lfo2Wave, (float) r.nextInt (6)); set (P::lfo2Rate, rf (0.1f, 12.f)); set (P::lfo2Dest, (float) r.nextInt (9)); set (P::lfo2Amt, rf (-0.5f, 0.5f));
    set (P::distMode, (float) r.nextInt (6)); set (P::distDrive, r.nextBool() ? rf (0.1f, 0.9f) : 0.f); set (P::distTone, rf (0.2f, 0.8f)); set (P::distGate, r.nextBool() ? rf (0.f, 0.8f) : 0.f);
    set (P::crushMix, r.nextInt (3) == 0 ? rf (0.2f, 0.8f) : 0.f); set (P::crushBits, rf (4.f, 12.f)); set (P::crushRate, rf (1.f, 12.f));
    set (P::chorusMix, r.nextBool() ? rf (0.1f, 0.6f) : 0.f); set (P::delayMix, r.nextBool() ? rf (0.1f, 0.5f) : 0.f); set (P::delayDiv, (float) (2 + r.nextInt (7)));
    set (P::revMix, rf (0.f, 0.5f)); set (P::revSize, rf (0.3f, 0.95f)); set (P::pumpAmt, r.nextInt (3) == 0 ? rf (0.3f, 0.9f) : 0.f);
}

void CyberpsychosisProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void CyberpsychosisProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset.store ((int) tree.getProperty ("preset", 0));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* CyberpsychosisProcessor::createEditor() { return new CyberpsychosisEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CyberpsychosisProcessor(); }
