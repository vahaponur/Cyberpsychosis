# CYBERPSYCHOSIS

**A loud, neon-lit software synthesizer for industrial metal, cyberpunk and horror sounds.**

[![Build](../../actions/workflows/build.yml/badge.svg)](../../actions/workflows/build.yml)

Cyberpsychosis is a polyphonic synth plugin, available as **VST3**, **Audio Unit** (macOS) and a **standalone app**. It pairs a dual-oscillator voice and a screaming filter with a six-stage effects chain, and it can write riffs for you: hold one note and the step sequencer plays a whole pattern in that key.

![Cyberpsychosis in NEON mode, with the step sequencer following a held E3](docs/ui_neon.png)

## Highlights

- **See what you are doing.** Drag the filter curve and the envelope shapes directly. When an LFO moves a parameter, its knob and the filter curve move with it.
- **One note, one riff.** The 16-step sequencer takes its key from the note you hold, so a few long notes in your DAW become a full bassline.
- **22 built-in MIDI clips.** Riffs, melodies, pads, basslines, chords and percussion. Play them in sync, or drag them onto a DAW track as `.mid` files.
- **20 factory presets**, each matched with a clip that suits it.
- **PSYCHOSIS.** One knob that pushes wavefolding, FM, resonance, distortion, bitcrushing and pitch drift all at once.
- **Two themes.** NEON (cyan, yellow, magenta) and HELL (red, amber, green).

<details>
<summary><b>Show HELL mode</b></summary>

![Cyberpsychosis in HELL mode](docs/ui_hell.png)

</details>

## Download

Get the latest version from the [Releases page](../../releases).

| System | File | Status |
| --- | --- | --- |
| macOS 11 or newer, Apple Silicon and Intel | `Cyberpsychosis-<version>-macOS-universal.zip` | Developed and tested on Apple Silicon. Not tested on an Intel Mac |
| Windows, 64-bit | `Cyberpsychosis-<version>-Windows-x64.zip` | Experimental, not yet tested in a DAW |
| Linux, 64-bit | `Cyberpsychosis-<version>-Linux-x64.tar.gz` | Experimental, not yet tested in a DAW |

Unpack the file and follow the `INSTALL.txt` inside. The downloads are not signed with a paid Apple or Microsoft certificate, so your system will warn you the first time. You can check where a file came from yourself, as described next.

## Where the downloads come from

Every download is compiled from the code in this repository by [GitHub Actions](../../actions/workflows/build.yml), not on someone's private computer.

- **The recipe is public.** [`build.yml`](.github/workflows/build.yml) lists every step, and [`package.sh`](scripts/package.sh) creates the archives.
- **The logs are public.** Open any run to see the exact commit, the full compiler output and the test results.
- **The ingredients are pinned.** JUCE and every GitHub action are locked to an exact commit.
- **Each archive explains itself.** `BUILD-INFO.txt` links to the source commit and the run that built it.

To confirm that a file was built here and has not been changed since, use the [GitHub CLI](https://cli.github.com):

```bash
gh attestation verify <downloaded-file> --repo vahaponur/Cyberpsychosis
```

Each release also lists SHA-256 checksums in `SHA256SUMS.txt`. For the newest development version, open a run on the [Actions page](../../actions/workflows/build.yml) and look under **Artifacts**. You need to be signed in to GitHub for that, and those files expire.

## Build from source

You need Git, CMake 3.22 or newer and a C++20 compiler: Xcode or its Command Line Tools on macOS, Visual Studio 2022 on Windows, or GCC on Linux. On Linux, also install the packages listed in [`build.yml`](.github/workflows/build.yml).

**1. Get the source,** then put [JUCE](https://github.com/juce-framework/JUCE) 8.0.15 in `libs/JUCE`:

```bash
git clone https://github.com/vahaponur/Cyberpsychosis.git
cd Cyberpsychosis
git clone --depth 1 --branch 8.0.15 https://github.com/juce-framework/JUCE.git libs/JUCE
```

**2. Build:**

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

On macOS and Linux this also installs the plugins for your user account. Add `-DCYBERPSYCHOSIS_INSTALL=OFF` to the first command if you do not want that. On Windows, copy the VST3 yourself. Everything you built is in `build/Cyberpsychosis_artefacts/Release`.

**3. Rescan plugins in your DAW** and load Cyberpsychosis on an instrument track.

## Quick start

1. Pick a preset from the menu at the top and play a few notes.
2. Press **PLAY** in the MIDI CLIPS panel to hear the clip that goes with the preset.
3. Stop the clip, turn on **SEQ ON** and hold a single note. The pattern plays in that key.
4. Turn up **PSYCHOSIS**.
5. Press **GLITCH** for a random patch. If a note hangs, press **PANIC**.

## Using it

### Filter and envelopes

| Action on the filter display | Result |
| --- | --- |
| Drag left or right | Cutoff |
| Drag up or down | Resonance |
| Shift + drag | Cutoff only |
| Mouse wheel | Cutoff |
| Double-click | Reset |

The dashed line shows how far the filter envelope will push the cutoff. Each envelope has three handles to drag: attack, decay with sustain, and release.

### Reading the modulation

In the NEON theme, cyan and yellow show where a knob is set and **magenta shows modulation**. In HELL, modulation is green. The faint band around a knob is the range the modulation can reach, and the bright dot is its value right now.

### Step sequencer

The note you hold is not played. It becomes the **key**, and the pattern plays relative to it in the selected scale. Hold a different note and the riff moves with you. To drive it from your DAW, draw a clip of long notes such as E, G, A.

- **NOTE:** draw the melody with the mouse. The wheel moves a step up or down, double-click returns it to the root, and right-click mutes it.
- **ON / ACC / TIE:** switch a step on, accent it, or tie it into the next one. With the voice mode set to LEGATO, tied notes glide according to the GLIDE knob.
- **LATCH:** keeps the pattern running after you let go.
- **PATTERNS / RND / CLR / < >:** load one of 9 patterns, randomize, clear, or shift the pattern sideways.

There are 10 scales: chromatic, minor, phrygian, harmonic minor, phrygian dominant, dorian, locrian, minor pentatonic, blues and major.

The sequencer locks to the DAW grid while the transport runs. Your pattern is saved with the project and survives preset changes. The sequencer and the arpeggiator cannot run together, so turning one on turns the other off.

### MIDI clips

**PLAY** loops the selected clip in time with your DAW, or at its own pace when the transport is stopped. **TRANS** transposes it by up to two octaves either way. Drag the piano roll out of the plugin to get a standard MIDI file.

## Sound engine

| Section | What is inside |
| --- | --- |
| Voices | 8-voice poly, mono and legato, with glide and velocity sensitivity |
| Oscillators | 2 oscillators: saw, pulse, triangle, sine, razor, noise. Up to 7 unison voices each, with detune, stereo spread and shape |
| Cross-modulation | FM from B to A, hard sync, ring modulation |
| Sub, noise, fold | Sine or square sub one or two octaves down, white or pink noise, wavefolder before the filter |
| Filter | 24 and 12 dB ladder, state-variable low-pass, high-pass, band-pass and notch, and a Polivoks-style filter |
| Modulation | 2 ADSR envelopes, and 2 LFOs with tempo sync that can target pitch, cutoff, resonance, shape, FM, fold, amp or pan |
| Distortion | Tube, starve, tape, fuzz, fold and chainsaw, 2x oversampled. GATE makes the distortion open up as you play louder |
| Other effects | Bitcrusher, chorus, tempo-synced ping-pong delay, reverb, and a sidechain-style pump |
| Output | Limiter with its threshold at -1 dB |
| Arpeggiator | Up, down, up/down, random, as played and chord, over 1 to 4 octaves, with a 16-step gate pattern |
| MIDI control | Pitch bend of 2 semitones either way. The mod wheel opens the cutoff by up to 2 octaves |

<details>
<summary><b>Factory presets</b></summary>

| DOOM | CYBER |
| --- | --- |
| BFG DIVISION | INIT |
| RIP & TEAR | NIGHT CITY ARP |
| ARGENT ENERGY | NETRUNNER PLUCK |
| HELL KNIGHT STOMP | CHROME PAD |
| CACODEMON DRONE | CYBERPSYCHO SCREAM |
| ICON OF SIN | SAMURAI LEAD |
| MANCUBUS SUB | MILITECH STAB |
| DOOMSLAYER RIFF | GLITCH DAEMON |
| GORE NEST PERC | AFTERLIFE PAD |
| | VOODOO BOYS WOBBLE |
| | ARASAKA CHOIR |

</details>

## Development

```
Source/
  PluginProcessor.*   audio engine, MIDI routing, state
  PluginEditor.*      interface layout
  Presets.*           factory presets
  DSP/                oscillators, filters, envelopes, LFOs, effects, arp, sequencer, clips
  UI/                 theme, knobs, interactive displays, sequencer grid
Test/RenderTest.cpp   offline test
scripts/package.sh    creates the download archives
.github/workflows/    automated builds
```

MIDI flows through the clip player, the step sequencer and the arpeggiator, in that order, before it reaches the voices.

**Run the offline test.** It renders every preset and clip, looks for silence and invalid samples, checks the sequencer and MIDI export, and saves audio files and interface screenshots to the folder you name:

```bash
./build/CyberTest_artefacts/Release/CyberTest ./test-output
```

**Validate the Audio Unit** on macOS, after installing it:

```bash
auval -v aumu Cypx Vhpl
```

**Add a MIDI clip.** Clips are plain text in `Source/DSP/MidiClips.cpp`. Each entry is a note or chord, its start beat, its length in beats and an optional velocity:

```
E1 0 0.5 120; E1+B1 0.5 0.25
```

## Contributing

Bug reports, presets, clips and sequencer patterns are all welcome. For a bug, please include your operating system, your DAW and the steps that trigger it. Please run the offline test before you send a code change.

## License

Copyright (C) 2026-2027 vahaponur

Cyberpsychosis is free software under the [GNU Affero General Public License, version 3](LICENSE). You may use, study, share and change it. If you share a modified version, or let people use one over a network, you must offer them its source code under the same license. It comes with no warranty.

Music you make with Cyberpsychosis is yours. The license covers the software, not your sound.

Cyberpsychosis is built with [JUCE](https://juce.com), used here under the AGPLv3. Each download includes the licenses of the bundled third-party components in its `licenses` folder.

## Disclaimer

This is an unofficial, fan-made project. It is not affiliated with or endorsed by id Software, Bethesda, CD PROJEKT RED or any other rights holder. Names that refer to DOOM and Cyberpunk 2077 belong to their respective owners. The plugin contains no audio or other material taken from those games.
