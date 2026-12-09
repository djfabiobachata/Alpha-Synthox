# Alpha Synthox

**Alpha Synthox** is a genre-driven generative synthesizer for Windows and macOS.
Pick a genre, pick a sound type, press **GENERATE** – and get a ready-to-play patch with four
musical macros, an XY performance pad and a full synth engine underneath when you want to dig deeper.

It is built for bass lines first, and it includes dedicated generators for **Bachata** and **Salsa**.

Formats: **VST3**, **AU** (macOS) and **Standalone** · 64-bit · Apple Silicon + Intel · Windows 10/11

![Alpha Synthox](docs/screenshot.png)

---

## Highlights

- **One-click sound generation** across **34 genres × 10 sound types** (340 generators)
- **Bachata & Salsa engines**
  - Bachata: fingered electric bass with soft slides, requinto-style chorus guitar, warm electric piano
  - Salsa: baby-bass *tumbao* with woody thump, tres-style octave pluck, bright montuno piano, trumpet / trombone section
- **4 smart macros per sound** – every generation maps each macro to the parameters that matter for that sound (e.g. *THUMB*, *SLIDE*, *WOBBLE*, *KNOCK*)
- **XY performance pad** controlling macros 1 and 2
- **History**: step back and forward through everything you generated, or press **VARY** for a variation of the current sound
- **Automatic loudness matching** – each new sound is measured and levelled so you never get a sudden volume jump
- **Hybrid engine**: 2 oscillators (Analog morph, physical-model String, FM), up to 7-voice unison, sub, noise, pitch envelope, multimode filter with drive, 2 envelopes, tempo-synced LFO, mono / legato / glide
- **Effects**: drive (2× oversampled), EQ, chorus, tempo-synced ping-pong delay, reverb, glue compressor, stereo width
- **Presets**: save / load your own sounds
- **Scalable interface** (75 % – 200 %), drag the corner or use *PRESETS → Interface size*

## Genres

Trap · Drill · Hip Hop · Boom Bap · R&B · Pop · Future Bass · Dubstep · Riddim · Drum & Bass ·
Liquid DnB · House · Deep House · Tech House · Techno · Melodic Techno · Trance · Psytrance ·
Hardstyle · Synthwave · Lo-Fi · Afrobeats · Amapiano · Reggaeton · Dancehall · Moombahton · Phonk ·
UK Garage · Funk · Disco · Ambient · Cinematic · **Bachata** · **Salsa**

## Sound types

Bass · Sub Bass · 808 · Reese · Pluck · Lead · Pad · Keys · Brass · Bell

---

## Download & install

Get the latest version from the [Releases page](https://github.com/djfabiobachata/Alpha-Synthox/releases/latest).

### Windows

1. Download `Alpha-Synthox-x.y.z-Windows-Setup.exe` and run it.
2. The VST3 is installed to `C:\Program Files\Common Files\VST3\` and the standalone app to `C:\Program Files\Alpha Synthox\`.

Prefer a manual install? Use the `.zip` and copy `Alpha Synthox.vst3` into `C:\Program Files\Common Files\VST3\`.

### macOS

1. Download `Alpha-Synthox-x.y.z-macOS.pkg`.
2. The installer is not signed with an Apple Developer certificate, so macOS will block it the first time:
   open **System Settings → Privacy & Security**, scroll down and click **Open Anyway**, then confirm.
3. Follow the installer. Plug-ins go to `/Library/Audio/Plug-Ins/VST3` and `/Library/Audio/Plug-Ins/Components`, the app to `/Applications`.

If you use the `.zip` instead, copy the plug-ins to the folders above and remove the download quarantine flag in Terminal:

```bash
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Alpha Synthox.vst3"
sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/Alpha Synthox.component"
sudo xattr -dr com.apple.quarantine "/Applications/Alpha Synthox.app"
```

### FL Studio

1. **Options → Manage plugins → Find installed plugins** (make sure the VST3 folder is in the search paths).
2. Tick the star next to **Alpha Synthox** to add it to your favourites.
3. Load it as a generator in the Channel Rack. Interface size can be changed with the corner handle or *PRESETS → Interface size*.

Works the same way in Ableton Live, Cubase, Studio One, Reaper, Bitwig, Logic Pro (AU) and GarageBand (AU).

---

## Quick start

1. On the **PERFORM** page choose a **GENRE** and a **SOUND** (click the display for the full list or use the arrows).
2. Press **GENERATE**. Play some notes (MIDI keyboard, piano roll, or the on-screen keyboard).
3. Shape the sound with the four **MACROS** or the **XY** pad. Macro names change with every sound.
4. Use **<** / **>** to browse your generation history, **VARY** for a variation.
5. Like it? **PRESETS → Save preset...** (stored in `Documents/Alpha Synthox/Presets`).
6. For full control open **ENGINE** (oscillators, filter, envelopes, LFO, voice) and **FX**.

Tips

- Hover or drag any knob to read its exact value in the top display. Double-click a knob to reset it.
- Bass patches use **Legato** mode: overlapping notes slide into each other with the **GLIDE** time.
- The **FX → MACRO MAP** panel shows exactly what each macro controls.

## Engine reference

| Section | Controls |
|---|---|
| Oscillator A / B | Mode: **Analog** (WAVE morphs sine → triangle → saw → square, PW), **String** (physical model: BRIGHT, DECAY), **FM** (INDEX, RATIO). Level, octave, semi, fine, unison 1–7, detune, spread, pan |
| Sub / Noise | Sub oscillator −1 / −2 octaves with sine → square shape, noise with colour |
| Pitch Env | Amount (±24 st) and time – for 808 knock, log drums and thumpy basses |
| Filter | LP24, LP12, Band, High, Notch · cutoff, resonance, drive, envelope amount, key tracking, velocity |
| Envelopes | Filter and amp ADSR (analog-style curves), amp velocity |
| LFO | Sine, triangle, saw, square, S&H · free or tempo synced · retrigger · targets pitch, cutoff, amp, wave shape |
| Voice | Poly (12 voices), Mono, Legato · glide · pitch-bend range · sustain pedal and mod wheel (vibrato) |
| FX | Drive (soft, hard, fold, crush), EQ shelves, chorus, delay, reverb, glue compressor, stereo width, master |

## Performance

Alpha Synthox is designed to stay light in big projects:

- The audio engine processes modulation in small blocks, never allocates memory on the audio thread and skips silent voices and disabled effects.
- Typical sounds use **under 1 % of one CPU core**; a worst-case stress test (12 voices × 14 oscillators with every effect on) uses around 5–7 % on a modern CPU.
- The interface caches all static artwork (panels, knob bodies, displays) and only repaints the small parts that actually change. Turning a knob redraws only that knob; the scope and VU meter refresh at 30 fps and stop repainting when there is no audio.

---

## Building from source

Requirements: CMake 3.22+, a C++17 compiler (Xcode 14+ on macOS, Visual Studio 2022 on Windows).
JUCE is downloaded automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Artefacts are written to `build/AlphaSynthox_artefacts/Release/`.

To build the headless test and benchmark tool:

```bash
cmake -B build -DALPHA_BUILD_TESTS=ON
cmake --build build --target AlphaSynthoxTests
./build/Tests/AlphaSynthoxTests_artefacts/Release/AlphaSynthoxTests dsp        # renders all 340 generators
./build/Tests/AlphaSynthoxTests_artefacts/Release/AlphaSynthoxTests gui shots  # paint timings + screenshots
```

## Releases

Every push to `main` is built and validated on macOS and Windows (pluginval, plus auval for the Audio Unit).
To publish a new release, change the number in the `VERSION` file and push: the workflow creates the
`vX.Y.Z` tag and a GitHub release with the installers attached.

## License

Alpha Synthox is free and open source software released under the **GNU AGPLv3** (see `LICENSE`).
It is built with the [JUCE](https://juce.com) framework (AGPLv3).
Fonts: Orbitron and Barlow Semi Condensed, both under the SIL Open Font License (see `Resources/Fonts`).
