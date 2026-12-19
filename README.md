# MetaphorAudioFix

**[Download MetaphorAudioFix.zip](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/latest/download/MetaphorAudioFix.zip)** · [Release notes and checksum](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/latest)

Fix quiet, hollow dialogue in *Metaphor: ReFantazio* on Wine and CrossOver. With the optional NotProton plugin, you can also switch between headphones and speakers in macOS Control Center without opening the game’s audio menu.

## Install

Download and unzip the release. No compiler or installer app is required.

1. Quit Metaphor. In Steam, open **Metaphor → Properties → Installed Files → Browse**.
2. Copy the following four files next to `METAPHOR.exe`. Back up any existing copies first. If another mod already uses `winmm.dll`, check its loader instructions before replacing it.
   - `MetaphorAudioFix.asi`
   - `MetaphorAudioFix.ini`
   - `winmm.dll`
   - `libwinpthread-1.dll`
3. Choose the setup below that matches how you launch the game.

**Upgrading from an earlier version?** Replace `MetaphorAudioFix.asi`. You can keep your existing INI and working loader. For live output switching, install both NotProton files below.

### Mac Steam with NotProton

Tested with NotProton 1.3.1, CrossOver 26.3 Rosetta, AirPods Pro and MacBook Pro speakers. The companion requires macOS 15 or later. Other output devices are untested. The companion is for Rosetta only.

1. Quit Steam completely. In Finder, press **Shift-Command-G** and open `~/Library/Application Support/notproton/`.
2. From the download’s `NotProton` folder, copy **metaphor-audio** into that directory. Copy **metaphor-audio.conf** into its **plugins** subfolder. Create `plugins` if needed. The result should look like this.

   ```text
   ~/Library/Application Support/notproton/
   ├── metaphor-audio/FollowOutput.dylib
   └── plugins/metaphor-audio.conf
   ```

3. Reopen Steam. In **Metaphor → Properties → Compatibility**, select **NotProton 26.3 (Rosetta)** and enable **Follow macOS audio output**. Launch the game.
4. Change outputs in macOS Control Center. Music may pause briefly while the new device connects. The game may still display a saved label such as “Settings.”

The checkbox enables the loader override and both audio fixes. Leave `FollowDefaultOutput = false` in the supplied INI. The checkbox takes precedence while enabled. No changes to system volume, microphone or Steam launch options are needed.

To restore manual output selection, disable the checkbox and restart the game. If you want to keep the dialogue fix, retain a separate `winmm` override as described below. If you previously set `FollowDefaultOutput = true` manually, switch it back to `false` too.

### Wine, CrossOver or dialogue fix only

Ensure Wine loads `winmm` as `native,builtin`. For Steam launchers that support environment variables, open **Properties → General → Launch Options** and use the following line. Preserve any other options and use a single `%command%` placeholder.

```text
WINEDLLOVERRIDES="winmm=n,b" %command%
```

To ignore saved playback devices when the game opens an audio stream, set `FollowDefaultOutput = true` under `[WASAPI]` in `MetaphorAudioFix.ini`. This also handles temporary buffer saturation. Moving an already playing stream to another Mac output requires the NotProton companion.

### Bottle Registry Override

You can also set the override in the CrossOver bottle registry.

1. Open CrossOver.
2. Select the bottle that contains Steam and `Metaphor: ReFantazio`.
3. Choose `Run Command...` for that bottle.
4. Run `regedit`.
5. In Registry Editor, open the following key.

```text
HKEY_CURRENT_USER\Software\Wine\DllOverrides
```

6. Create the `DllOverrides` key if needed.
   - Right-click `Wine`
   - `New` -> `Key`
   - Name it `DllOverrides`
7. With `DllOverrides` selected, create a new string value.
   - Right-click in the right pane
   - `New` -> `String Value`
   - Name it `winmm`
8. Double-click the new `winmm` value and enter the following data.

```text
native,builtin
```

9. Close Registry Editor.
10. Fully quit Steam inside the bottle, then start Steam again before launching the game.

The equivalent command inside the bottle is shown below.

```text
reg add "HKEY_CURRENT_USER\Software\Wine\DllOverrides" /v winmm /t REG_SZ /d native,builtin /f
```

Do not set both a conflicting registry override and a conflicting Steam launch option. If both exist with the same `native,builtin` value, that is fine.

## How it works

The game sends a 12-channel spatial mix to stereo devices. The ASI mixes the dialogue and other spatial objects into stereo. See [the Wine spatial audio notes](docs/WINE_SPATIAL_AUDIO_NOTES.md).

When output following is enabled, the ASI redirects saved playback IDs to the default device. The NotProton library listens for changes to the Mac’s output and moves the game’s active Wine playback streams. During a switch, Wine may request more audio while its buffer is full. The ASI skips that update and resumes when space is available.

## Development

Build the Windows plugin with CMake and MinGW-w64. Building the companion and packaging a full release also requires a Mac with Apple’s Command Line Tools.

```sh
./build-windows.sh
./macos/build.sh
./scripts/package-release.sh dev
```

To test the handoff, copy `build/windows/smoke_handoff.exe` into `build/windows/package/` and run it there in Wine. The test fills the buffer before starting playback, then resumes. On CrossOver 26.3 the default configuration reproduces `AUDCLNT_E_BUFFER_TOO_LARGE`. With `FollowDefaultOutput = true` or `METAPHOR_FOLLOW_OUTPUT=1` the test should exit successfully.

Run [Release](.github/workflows/release.yml) manually to build a test artifact. Pushing a version tag builds and publishes `MetaphorAudioFix.zip` and its SHA-256 checksum. Tags with a hyphen produce prereleases.

## License

[MIT](LICENSE). The download includes licenses for [MinHook](external-minhook/LICENSE.txt) and [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
