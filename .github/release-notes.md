A loud synthesizer for industrial metal, cyberpunk and horror sounds. Free and open source.

**New in 1.3.1:** the maker name is now Asynced Labs, so your DAW may list the plugin under a new maker. The sound has not changed and the plugin IDs are the same, so your DAW treats it as the same plugin as 1.3.0.

| System | File | Contains |
| --- | --- | --- |
| macOS 11 or newer, Apple Silicon and Intel | `Cyberpsychosis-{{VERSION}}-macOS-universal.zip` | VST3, Audio Unit, standalone app |
| Windows, 64-bit | `Cyberpsychosis-{{VERSION}}-Windows-x64.zip` | VST3, standalone app |
| Linux, 64-bit | `Cyberpsychosis-{{VERSION}}-Linux-x64.tar.gz` | VST3, standalone app |

**Install.** Unpack the file, follow the `INSTALL.txt` inside, then rescan plugins in your DAW. If you are updating, replace the old files. The [README](https://github.com/vahaponur/Cyberpsychosis#install) has the same steps.

**Not signed.** The files are not signed with a paid Apple or Microsoft certificate. macOS blocks them until you run the commands in `INSTALL.txt`, and Windows may show a SmartScreen warning.

**Tested.** Every download passed the automatic test on its own system: all 20 presets, their clips, the sequencer and MIDI export. The macOS version also passed Apple's Audio Unit validation. The Windows and Linux versions have not been tried by hand in a DAW, and the macOS version has not been tried on an Intel Mac.

**Verify.** To confirm that a file was built here and has not been changed since, use the [GitHub CLI](https://cli.github.com):

```bash
gh attestation verify <downloaded-file> --repo vahaponur/Cyberpsychosis
```

`SHA256SUMS.txt` lists the checksums.
