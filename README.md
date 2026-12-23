# DiscordAGC

Automatic voice gain for your microphone, as an **Equalizer APO** plugin (VST2, Windows x64).

Discord's **Studio** profile is great when you stream music through your mic (nothing gets cut),
but it also turns off Discord's automatic gain control, so your voice sounds far away.
DiscordAGC brings that automatic gain back, outside of Discord, so you keep Studio and still get
a steady voice level. Works in any app that uses the mic.

## How it works

Modelled on WebRTC AGC2 "adaptive digital" (the AGC family used by WebRTC based voice apps):

- 10 ms frames, noise floor tracker, level based speech detection
- speech level measured on speech frames only, gain = target (-18 dBFS) minus speech level
- gain range -10..+30 dB, +3 dB/s near the target (+8 dB/s when far), only while you speak, -6 dB/s down
- background noise is never pushed above -50 dBFS (no boosted breathing between sentences)
- -1 dBFS peak limiter
- remembers the last gain, so after a reboot it starts at the right level

Nothing to set. The "Open panel" button shows the live gain.

## Install

1. Copy `bin/DiscordAGC.dll` to `C:\Program Files\EqualizerAPO\config\`
2. In the Equalizer APO Editor, on your microphone, add a **VST plugin** line at the end of your chain
   (after your EQ / compressors, before anything that adds music to the mic) and pick `DiscordAGC.dll`.
   Or add this line to `config.txt`:
   ```
   VSTPlugin: Library ..\config\DiscordAGC.dll
   ```
3. In Discord, Voice & Video, choose the **Studio** input profile.

Turn it off with the power button of its line in the Editor.

Status every 2 s in `C:\ProgramData\DiscordAGC\agc.log`, last gain in `C:\ProgramData\DiscordAGC\state.txt`.

## Build

```
x86_64-w64-mingw32-g++ -O2 -std=c++17 -DUNICODE -D_UNICODE -shared -static -static-libgcc -static-libstdc++ \
  src/DiscordAGC.cpp -o bin/DiscordAGC.dll -luser32 -lgdi32 -ladvapi32
x86_64-w64-mingw32-strip bin/DiscordAGC.dll
```

`sh tests/run.sh` runs the gain code natively on Linux, with sanitizers, on synthetic signals.

Pairs well with [MicMix](https://github.com/ezbg/MicMix) (music into your mic).

## License

MIT
