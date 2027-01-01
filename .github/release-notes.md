A loud synthesizer for industrial metal, cyberpunk and horror sounds. Free and open source.

**New in 1.3.2:** installers for macOS and Windows. Double-click, install, done. The plugin sounds and works the same as 1.3.1.

| System | File | Contains |
| --- | --- | --- |
| macOS 11 or newer, Apple Silicon and Intel | `Cyberpsychosis-{{VERSION}}-macOS-installer.pkg` | VST3, Audio Unit, standalone app |
| Windows, 64-bit | `Cyberpsychosis-{{VERSION}}-Windows-installer.exe` | VST3, standalone app |
| Linux, 64-bit | `Cyberpsychosis-{{VERSION}}-Linux-x64.tar.gz` | VST3, standalone app |

**Install.** On macOS and Windows, double-click the installer. It puts everything in the right place and replaces an older version. [The steps with every click](https://github.com/vahaponur/Cyberpsychosis#install).

**Not signed.** The first time, your system warns you, because the files have no paid Apple or Microsoft certificate. On macOS, click **Done** (not **Move to Trash**), then **Open Anyway** in **System Settings > Privacy & Security**. On Windows, click **More info**, then **Run anyway**.

The `.zip` files are for installing by hand.

**Tested.** Every download passed the automatic test on its own system: all 20 presets, their clips, the sequencer and MIDI export. The macOS version also passed Apple's Audio Unit validation. The Windows and Linux versions have not been tried by hand in a DAW, and the macOS version has not been tried on an Intel Mac.

**Verify.** To confirm that a file was built here and has not been changed since, use the [GitHub CLI](https://cli.github.com):

```bash
gh attestation verify <downloaded-file> --repo vahaponur/Cyberpsychosis
```

`SHA256SUMS.txt` lists the checksums.
