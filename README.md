# MetaphorAudioFix

**[Download for Mac (.dmg)](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/latest/download/MetaphorAudioFix.dmg)** · [ZIP](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/latest/download/MetaphorAudioFix.zip) · [Release notes and checksum](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/latest)

Fix quiet, hollow dialogue and recover from audio cutouts caused by a full playback buffer in *Metaphor: ReFantazio* on Wine and CrossOver. With the optional NotProton plugin, you can also switch between headphones and speakers in macOS Control Center without opening the game’s audio menu.

## Install

Open **MetaphorAudioFix.dmg** or extract the ZIP. No compiler or installer app is required.

**Use only one audio patch.** If you already use [Metaphor: ReFantazio Complete Audio Patch](https://github.com/blorp8813/Metaphor-ReFantazio-Complete-Audio-Patch), remove its ASI before installing this one. Both intercept the same audio calls.

1. Quit Metaphor. In Steam, open **Metaphor → Properties → Installed Files → Browse**.
2. Copy the following four files next to `METAPHOR.exe`. Back up any existing copies first. If another mod already uses `winmm.dll`, check its loader instructions before replacing it.
   - `MetaphorAudioFix.asi`
   - `MetaphorAudioFix.ini`
   - `winmm.dll`
   - `libwinpthread-1.dll`
3. Choose the setup below that matches how you launch the game.

**Upgrading from the [dedicated settings release](https://github.com/woahitsraj/MetaphorMacosAudioFix/releases/tag/v0.3.1)?** This update signs and notarizes the macOS companion. Quit Steam and replace only `metaphor-audio/FollowOutput.dylib` as shown below. The Windows plugin and loader do not need updating. Apple notarization applies to the Mac code.

**Coming from an older version?** Replace `MetaphorAudioFix.asi`. Keep your existing INI and working loader. Buffer recovery is automatic. For live switching, follow the steps below.

### Mac Steam with NotProton

**If you also use [NotProton Audio](https://github.com/woahitsraj/notproton-audio)**, leave its **Follow Mac sound output** option off for Metaphor. The dedicated companion handles output switching and enables the game’s audio fix. You can keep using the generic plugin for other games.

Tested with NotProton 1.3.1, CrossOver 26.3 Rosetta, AirPods Pro and MacBook Pro speakers. The companion requires macOS 15 or later. Other output devices are untested. The companion is for Rosetta only.

1. Quit Steam completely. In Finder, press **Shift-Command-G** and open `~/Library/Application Support/notproton/`.
2. From the download’s `NotProton` folder, copy **metaphor-audio** into that directory. Copy **metaphor-audio.conf** into its **plugins** subfolder. Create `plugins` if needed. The result should look like this.

   ```text
   ~/Library/Application Support/notproton/
   ├── metaphor-audio/FollowOutput.dylib
   └── plugins/metaphor-audio.conf
   ```

3. Reopen Steam. In **Metaphor → Properties → Compatibility**, select **NotProton 26.3 (Rosetta)** and enable **Metaphor Audio Fix → Follow macOS audio output**. Launch the game.
4. Change outputs in macOS Control Center. Music may pause briefly while the new device connects. The game may still display a saved label such as “Settings.”

The checkbox enables the loader override and both audio fixes. Leave `FollowDefaultOutput = false` in the supplied INI. The checkbox takes precedence while enabled. No changes to system volume, microphone or Steam launch options are needed.

To restore manual output selection, disable the checkbox and restart the game. If you want to keep the dialogue fix, retain a separate `winmm` override as described below. If you previously set `FollowDefaultOutput = true` manually, switch it back to `false` too.

### Wine, CrossOver or dialogue fix only

Ensure Wine loads `winmm` as `native,builtin`. For Steam launchers that support environment variables, open **Properties → General → Launch Options** and use the following line. Preserve any other options and use a single `%command%` placeholder.

```text
WINEDLLOVERRIDES="winmm=n,b" %command%
```

To ignore saved playback devices when the game opens an audio stream, set `FollowDefaultOutput = true` under `[WASAPI]` in `MetaphorAudioFix.ini`. Moving an already playing stream to another Mac output requires the NotProton companion.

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

When output following is enabled, the ASI redirects saved playback IDs to the default device. The NotProton library listens for changes to the Mac’s output and moves the game’s active Wine playback streams.

When Wine rejects an audio update because the buffer is too full, the ASI retries with the number of frames that fit. If there’s still no room, it can stop, reset and restart an active stream. With output following enabled, it gives the new output half a second to start draining first. Restarts are limited to one per second and three per 30 seconds. While waiting, the ASI skips updates it can’t submit.

## Credits

Thanks to [blorp8813](https://github.com/blorp8813) for the adaptive buffer retry and stream restart logic in [Metaphor: ReFantazio Complete Audio Patch](https://github.com/blorp8813/Metaphor-ReFantazio-Complete-Audio-Patch/blob/v1.0.1/src/buffer_recovery.hpp). This release adapts that work for the original stereo mixer and live macOS output switching.

## Development

Build the Windows plugin with CMake and MinGW-w64. Building the companion and packaging a full release also requires a Mac with Apple’s Command Line Tools.

```sh
./build-windows.sh
./macos/build.sh
./scripts/package-release.sh dev
```

Run `build/windows/buffer_recovery_tests.exe` under Wine to check partial buffers, restart limits and handoff timing. Copy `build/windows/smoke_handoff.exe` into `build/windows/package/` and run it there in Wine. It overfills the buffer before and after playback starts, then checks that audio events resume. It should pass both with the default configuration and with `METAPHOR_FOLLOW_OUTPUT=1`.

Run [Release](.github/workflows/release.yml) manually to build an ad hoc test artifact.

## License

[MIT](LICENSE). The download includes licenses for [MinHook](external-minhook/LICENSE.txt) and [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

## Publishing

On the signing Mac, set `SIGN_ID` to your Developer ID Application identity and `NOTARY_PROFILE` to a validated notarytool Keychain profile. From a clean, published main branch, run `./scripts/release.sh VERSION` with a version such as `0.2.0`. The script signs the Mac code, submits it to Apple, attaches the ticket to the disk image and stages a GitHub draft. The tag workflow verifies the signed downloads before publication. The signing key stays on the Mac.
