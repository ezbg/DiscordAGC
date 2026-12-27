<div align="center">
  <picture><source media="(max-width: 600px)" srcset="assets/readme/banner-mobile.svg"><img src="assets/readme/banner.svg" alt="DiscordAGC: A steady voice level, even with Discord’s Studio profile" width="100%"></picture>
</div>

<br>

<p align="center">
  <picture><img src="assets/readme/step-1.svg" alt="1. Copy the DLL, Into EqualizerAPO\config" width="260"></picture>
  <picture><img src="assets/readme/step-2.svg" alt="2. Add it to your mic, At the end of your effects" width="260"></picture>
  <picture><img src="assets/readme/step-3.svg" alt="3. Choose Studio, In Discord, Voice &amp; Video" width="260"></picture>
</p>

<p align="center">
  <picture><img src="assets/readme/preview.svg" alt="Animated preview: DiscordAGC" width="440"></picture>
</p>

Discord’s **Studio** profile lets music through your mic, but it turns off the automatic gain, so your voice sounds far away. DiscordAGC brings that gain back. It is an [Equalizer APO](https://sourceforge.net/projects/equalizerapo/) plugin for Windows x64 and works in any app that uses the mic.

## Install

1. Download [`DiscordAGC.dll`](bin/DiscordAGC.dll) and copy it to `C:\Program Files\EqualizerAPO\config\`.
2. In the Equalizer APO **Editor**, on your microphone, add a **VST plugin** line after your EQ and compressors, but before anything that adds music. Pick `DiscordAGC.dll`.
3. In Discord, **Voice & Video**, choose the **Studio** input profile.

Prefer a text file? Add this line to `config.txt` instead of step 2:

```text
VSTPlugin: Library ..\config\DiscordAGC.dll
```

## Good to know

- **Nothing to set.** The **Open panel** button shows the live gain.
- **Breathing is not boosted**: background noise is never pushed above -50 dBFS.
- **It remembers your level** after a reboot.
- To turn it off, use the power button of its line in the Editor.

## More

<details>
<summary><b>How it works</b></summary>
<br>

Modelled on WebRTC AGC2 "adaptive digital" (the AGC family used by WebRTC based voice apps):

- 10 ms frames, noise floor tracker, level based speech detection
- speech level measured on speech frames only, gain = target (-18 dBFS) minus speech level
- gain range -10..+30 dB, +3 dB/s near the target (+8 dB/s when far), only while you speak, -6 dB/s down
- background noise is never pushed above -50 dBFS (no boosted breathing between sentences)
- -1 dBFS peak limiter
- remembers the last gain, so after a reboot it starts at the right level

Status every 2 s in `C:\ProgramData\DiscordAGC\agc.log`, last gain in `C:\ProgramData\DiscordAGC\state.txt`.

</details>

<details>
<summary><b>Build from source</b></summary>
<br>

```
x86_64-w64-mingw32-g++ -O2 -std=c++17 -DUNICODE -D_UNICODE -shared -static -static-libgcc -static-libstdc++ \
  src/DiscordAGC.cpp -o bin/DiscordAGC.dll -luser32 -lgdi32 -ladvapi32
x86_64-w64-mingw32-strip bin/DiscordAGC.dll
```

`sh tests/run.sh` runs the gain code natively on Linux, with sanitizers, on synthetic signals.

</details>

---

<div align="center">
  <sub>Found a bug or have an idea? <a href="https://github.com/ezbg/DiscordAGC/issues">Open an issue</a> · Goes well with <a href="https://github.com/ezbg/MicMix">MicMix</a> · <a href="LICENSE">PolyForm Strict License</a></sub>
</div>
