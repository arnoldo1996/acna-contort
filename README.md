# ACNA CONTORT

**Chaos-driven multiband distortion processor.**

Sixteen hand-tuned drive circuits, transient-reactive sculpting and eight chaotic
systems that move the circuit while you play. Built with JUCE 8 as a VST3 effect
and a standalone application for Windows x64.

![ACNA CONTORT](docs/images/contort_main.png)

---

## Why it exists

Most distortions give you one fixed curve. CONTORT treats the curve as a moving
target: the input's attack and sustain push the drive and bias, while a genuine
chaotic system (not an LFO approximation) wanders through the circuit's
parameters. The result ranges from valve-like touch sensitivity to unstable,
self-organising texture.

The headline features:

- **16 drive circuits** covering valve, bipolar transistor, FET, diode, op-amp,
  wavefolding, rectification, Chebyshev, bit-crushing, phase warping and Chua's
  diode.
- **First-order ADAA** on the smooth circuits, plus 1x to 8x oversampling, so
  harmonics stay clean instead of folding back into the audio band.
- **Three independent bands** with a transparent Linkwitz-Riley split. The mid
  band is the exact remainder, so drive at 0 dB and mix at 0% reconstructs the
  input.
- **Transient Sculpt** with separate Punch, Body, Speed and Character controls
  per band. Attacks can brighten, thicken or bias the circuit independently of
  the sustain.
- **Eight chaos systems**: Lorenz, Rossler, Chua, Duffing, Logistic, Henon,
  Ikeda and Tent. Two routes with independent destinations and depths, stereo
  spread and a chaos injection stage.
- **12 factory presets** across Foundation, Chaos, Texture and Destruction.
- **Four themes**: Molten, Volt, Vapour and Ember.

---

## Signal path

```
                 +----------------- SCULPT ----------------+
                 |  fast/slow envelopes -> punch / body    |
                 |                                         v
input -> split -> band drive (ADAA + morph + bias) -> x2 stage -> DC block
          |            ^                                            |
          |            +--------- feedback (damped) <--------------+
          |                                                         |
          |                                              tone low-pass
          |                                                         |
          +----------------------------> wet/dry -> output trim ----+
                                                                    |
                       chaos X/Y -> drive, bias, feedback, tone, mix, width
                                                                    |
                   sum bands -> width -> global mix -> limiter -> out
```

In **Single** mode the full signal runs through Band 1's chain. In **3-Band**
mode the spectrum is split at the two crossover handles with 4th-order
Linkwitz-Riley filters.

---

## Drive circuits

| # | Circuit | Character |
|---|---|---|
| 1 | Triode | Asymmetric valve softening; morph moves the operating point. |
| 2 | Pentode | Sharper knee, denser odd harmonics. |
| 3 | BJT Class A | Exponential transistor curve; warm and compressive. |
| 4 | Fuzz | Hard-clipping fuzz blended with a soft tanh core. |
| 5 | J201 FET | Rounded FET saturation, gentle at low levels. |
| 6 | MOSFET | Cubic soft clip with a wide sweet spot. |
| 7 | Diode | Exponential knee after a forward-voltage threshold. |
| 8 | LED | Higher threshold, harder clipping. |
| 9 | Op-Amp | Near-hard clip, morph blends from tanh to rails. |
| 10 | Fold | Sine wavefolder; morph increases the fold count. |
| 11 | Rectify | Asymmetric rectification and octave-up content. |
| 12 | Chebyshev | Polynomial harmonic generation on a clamped domain. |
| 13 | Crush | Bit-depth reduction, from 10 bits to 4. |
| 14 | Warp | Power-law phase/level warp; expands quiet detail. |
| 15 | Chua | Chua's piecewise-linear diode; N-shaped and expansive. |
| 16 | Arc | atan saturation with a morphable knee. |

`Morph` changes the circuit's shape; `Bias` shifts the operating point and is
the fastest way to add even harmonics. `X2` inserts a second stage after the
tone filter.

---

## Chaos systems

| System | Type | Typical motion |
|---|---|---|
| Lorenz | Continuous | Two-lobed convection attractor. |
| Rossler | Continuous | Single-scroll spiral with slow z drift. |
| Chua | Continuous | Double-scroll circuit attractor. |
| Duffing | Continuous | Forced nonlinear oscillator. |
| Logistic | Discrete | Period-doubling map at r = 3.995. |
| Henon | Discrete | Folded quadratic map. |
| Ikeda | Discrete | Optical-cavity spiral map. |
| Tent | Discrete | Piecewise-linear map. |

Continuous systems use RK4 at control rate with per-system step limits. Discrete
maps are interpolated between iterates so they can move slowly without stepping.
Two independent routes (`X` and `Y`) can target drive, bias, feedback, tone, mix
or width. Per-band **Chaos Depth** scales how much of the route reaches each
band, and **Spread** offsets the left and right trajectories.

**Inject** multiplies the band input by the chaos value before the drive stage,
producing amplitude movement that the distortion then amplifies.

---

## Controls

### Global

| Control | Range | Notes |
|---|---|---|
| Mode | Single / 3-Band | Single uses Band 1 as a full-range chain. |
| Mix | 0–100% | Linear dry/wet. |
| Output | −24 to +12 dB | Global trim. |
| Width | 0–200% | Mid/side width. |
| Oversampling | 1x / 2x / 4x / 8x | Adds latency; 4x is the default. |
| Limiter | on/off | Instant-attack safety limiter at −0.13 dBFS. |
| Auto Gain | on/off | Compensates drive level per band. |
| Low/Mid Xover | 40 Hz–1.2 kHz | Drag the purple handle in the spectrum. |
| Mid/High Xover | 800 Hz–18 kHz | Drag the orange handle. |
| Theme | Molten / Volt / Vapour / Ember | Also cycles from the header. |

### Per band

| Control | Range | Notes |
|---|---|---|
| Drive | 0–40 dB | Gain into the circuit. |
| Bias | −100 to +100% | Asymmetry / even harmonics. |
| Morph | 0–100% | Circuit-specific shape. |
| Feedback | 0–100% | Damped one-sample feedback around the drive. |
| Tone | 200 Hz–18 kHz | Post-drive low-pass. |
| Punch | 0–100% | How strongly attacks push drive and bias. |
| Body | 0–100% | How strongly sustain thickens the drive. |
| Speed | 0–100% | Transient follower speed. |
| Character | 0–100% | Attack emphasis: odd (0) to even (100). |
| Mix | 0–100% | Per-band dry/wet. |
| Output | −24 to +12 dB | Per-band trim. |
| Chaos Depth | 0–100% | How much chaos reaches this band. |
| X2 | on/off | Second drive stage. |

---

## Presets and user data

All user files live under:

```
<Documents>/ACNA Audio/CONTORT/
    Presets/      *.contort
```

The preset browser only scans CONTORT's own folder. Factory patches are built
in. Double-click a preset to load it; **SAVE AS** writes a new `.contort` file.

Factory categories: **Foundation**, **Chaos**, **Texture**, **Destruction**.

| Preset | Category | Starting point |
|---|---|---|
| Init | Foundation | Defaults. |
| Basalt | Foundation | Weighty low band, fuzz mid, diode top. |
| Iron Filament | Destruction | High feedback, both drive stages. |
| Chua Choir | Chaos | All three bands on Chua's diode. |
| Slow Collapse | Chaos | Lorenz at 0.06 Hz driving drive and bias. |
| Rust Bloom | Texture | Fold, rectify and Chebyshev. |
| Terminal Bloom | Destruction | Crush and LED with chaos injection. |
| Black Glass | Texture | Op-amp clipping and dark tone filters. |
| Antenna | Chaos | Rossler at 8 Hz on width and mix. |
| Melted Valve | Foundation | Triode, pentode and MOSFET with bias. |
| Strange Attractor | Chaos | Logistic map on bias and drive. |
| Contortion | Destruction | Everything at once. |

---

## Build

Requirements: Windows 10/11, Visual Studio 2022 (C++ workload) and CMake 3.22+.
JUCE 8.0.6 is used if a `JUCE/` checkout is present, otherwise CMake fetches it.

```powershell
.\build.ps1              # configure, build VST3 + standalone
.\build.ps1 -Clean       # wipe build/ first
```

Targets:

- `CONTORT_VST3` — `build/CONTORT_artefacts/Release/VST3/ACNA CONTORT.vst3`
- `CONTORT_Standalone` — `build/CONTORT_artefacts/Release/Standalone/ACNA CONTORT.exe`
- `CONTORT_TESTS` — headless DSP test suite
- `CONTORT_PROCESSOR_TEST` — bus, state, parameter and preset integration test
- `CONTORT_UI_PREVIEW` — off-screen theme screenshots in `docs/images/`

### Tests

```powershell
ctest --test-dir build -C Release --output-on-failure
```

or run the executables directly:

```powershell
build\Release\CONTORT_TESTS.exe
build\CONTORT_PROCESSOR_TEST_artefacts\Release\CONTORT_PROCESSOR_TEST.exe
```

`pluginval --strictness-level 10` passes on the VST3 build.

---

## Specifications

| | |
|---|---|
| Formats | VST3, Standalone |
| Platform | Windows x64 |
| Channels | Mono / stereo in, mono / stereo out |
| Processing | 1x–8x oversampling, first-order ADAA |
| Latency | 4 samples at 4x (reported to the host) |
| Framework | JUCE 8.0.6, C++20 |
| Version | 0.1.0 |
| Manufacturer | ACNA Audio |

---

## Credits

Design and DSP: ACNA Audio.
Built with [JUCE](https://juce.com).

© 2026 ACNA Audio.
