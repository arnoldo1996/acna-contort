# ACNA CONTORT — User Manual

**Version 0.1.0 · Windows x64 · VST3 / Standalone**

---

## 1. What CONTORT is

CONTORT is a distortion processor built around movement. A conventional
distortion applies a fixed curve; CONTORT lets three things change that curve in
real time:

1. **The source's dynamics.** A fast/slow envelope pair extracts attack and
   sustain from each band and pushes drive, bias and harmonic balance.
2. **A chaotic system.** Lorenz, Rossler, Chua, Duffing and four discrete maps
   generate signals that are deterministic but never repeat. They can move any
   band's drive, bias, feedback, tone or mix.
3. **The circuit itself.** Sixteen drive models each have a Morph control that
   changes their nonlinear shape, not just their input gain.

The processing is split into three frequency bands with a transparent
Linkwitz-Riley crossover. Each band has its own complete chain: sculpt detector,
drive, optional second stage, feedback, tone, wet/dry and output trim.

Use it subtly to give a bus transient-dependent bite, or push it into
self-organising, chaotic texture.

---

## 2. First run

1. Insert **ACNA CONTORT** on an audio track, group or return.
2. Leave **Mode** on **3-Band** and **Mix** at 100%.
3. Pick a starting preset with **SAVE / preset name** in the header, or click
   the preset name to open the library.
4. Adjust **Drive** on each band. Use **Bias** for even harmonics, **Morph** to
   change the circuit's character.
5. Increase **Punch** and **Body** to make the sound respond to your playing.
6. Bring in **Chaos Depth** per band and set the chaos route in the Attractor
   panel.

The header shows the current preset. Arrows step through the library; **THEME**
cycles the palette; **SAVE** opens the library where you can write a `.contort`
file.

![Main interface](images/contort_main.png)

---

## 3. The interface

### 3.1 Header

- **ACNA AUDIO / CONTORT** — product mark.
- **Preset name / category** — click to open the preset library.
- **← / →** — previous / next preset.
- **SAVE** — open the library focused on saving.
- **THEME MOLTEN** — cycle Molten → Volt → Vapour → Ember.

### 3.2 Transfer

The left panel shows the selected band's static transfer curve. The dashed line
is unity gain; the solid curve is the current circuit with its Morph and Bias
applied. The moving dot is the current input peak, so you can see where the
signal sits on the curve.

The lower strip is a live input (violet) and output (accent) waveform. Click a
band strip to inspect that band.

### 3.3 Attractor

The chaos monitor draws the actual trajectory of the selected system. It
auto-fits to the panel while preserving the attractor's proportions. The readout
below shows the two routes and their depths, plus spread and injection.

The attractor is visual feedback, not a scope: the audio engine and the display
run the same system but are not sample-synchronised.

### 3.4 Sculpt

The transient follower's output history, plus the three band energy meters and
input/output peaks. Use it to see how hard Punch and Body are working.

### 3.5 Band strips

Three strips, one per band. In **Single** mode Band 1 becomes **FULL BAND** and
the other two are dimmed and inactive.

Each strip contains:

```
LOW BAND        [LED]  BAND 1  [S] [X2]
CIRCUIT  [ Triode ▾ ]
DRIVE  BIAS  MORPH  FEEDBACK  TONE
PUNCH  BODY  SPEED  MIX       OUTPUT
CHARACTER  [------ bar ------]
CHAOS DEPTH [------ bar ------]
```

- **LED** enables the band.
- **S** solos the band.
- **X2** adds a second drive stage after the tone filter.
- **CIRCUIT** opens the 16-circuit menu.

### 3.6 Spectrum

Live input (violet) and output (accent) spectra on a 30 Hz–20 kHz log axis.
In 3-Band mode the coloured regions show the band split; drag the two triangular
handles to move the crossovers. In Single mode the display shows **FULL BAND**
and the handles are disabled.

### 3.7 Output

Mode, oversampling, limiter, auto gain, and the three global knobs: Mix, Output,
Width.

---

## 4. Drive circuits in detail

| Circuit | Best for | Morph does |
|---|---|---|
| Triode | Warm drive, vocals, bass | Moves the asymmetric operating point. |
| Pentode | Guitar, drums, aggression | Raises the saturation slope. |
| BJT Class A | Rounded compression | Increases exponential curvature. |
| Fuzz | Lead lines, destruction | Blends hard clip into the fuzz core. |
| J201 FET | Gentle colour, DI bass | Increases input gain into the FET. |
| MOSFET | Bus glue, wide sweet spot | Scales the cubic clip. |
| Diode | Classic clipping, snares | Raises the forward threshold. |
| LED | Hard rhythm, bright edges | Raises the threshold. |
| Op-Amp | Digital-hard, square leads | Blends tanh into hard rails. |
| Fold | Metallic, west-coast timbres | Increases fold count. |
| Rectify | Octave-up, buzz, texture | Blends dry into full-wave rectification. |
| Chebyshev | Additive harmonics | Moves from T3 toward T5. |
| Crush | Lo-fi, digital grit | Lowers bit depth from 10 to 4 bits. |
| Warp | Detail expansion, air | Increases the power-law warp. |
| Chua | Unstable, N-shaped drive | Fixed Chua diode; use Bias/Drive. |
| Arc | Smooth saturation, pads | Moves from soft atan to a tight knee. |

### Choosing a circuit

- **Valve family** (Triode, Pentode): musical, forgiving, good on full mixes.
- **Transistor family** (BJT, Fuzz): more compression and even harmonics.
- **FET family** (J201, MOSFET): rounded and amp-like, good on drums.
- **Diode family** (Diode, LED, Op-Amp): hard edges, good for attack.
- **Mathematical family** (Fold, Rectify, Chebyshev, Warp): sound design and
  aggressive harmonic generation.
- **Chua** and **Crush**: deliberately unstable or digital.

---

## 5. Sculpt: making distortion follow the source

Each band runs two envelope followers on its input:

- **Fast** — attack time set by Speed.
- **Slow** — roughly eleven times slower, with a longer release.

Their difference is the **transient** value. Punch scales how much that transient
pushes the drive and bias. Body scales the slow envelope's contribution.

**Character** decides what attacks do:

- **0%** — attacks mostly increase drive (odd harmonics, brightness).
- **100%** — attacks mostly shift bias (even harmonics, thickness).

**Speed** changes how quickly the follower reacts. Fast settings track drums and
plucks; slow settings breathe with pads and sustained notes.

Practical starting points:

| Source | Punch | Body | Speed | Character |
|---|---|---|---|---|
| Drum bus | 60–80 | 20–40 | 40–60 | 30–50 |
| Bass | 30–50 | 50–70 | 20–40 | 40–60 |
| Vocal | 20–40 | 40–60 | 30–50 | 50–70 |
| Pad / texture | 0–20 | 60–90 | 10–30 | 50–80 |
| Full mix | 20–40 | 30–50 | 30–50 | 40–60 |

---

## 6. Chaos

### 6.1 Systems

| System | Behaviour | Suggested rate |
|---|---|---|
| Lorenz | Two-lobed, smooth, musical | 0.1–2 Hz |
| Rossler | Single scroll, slow z drift | 0.2–6 Hz |
| Chua | Double scroll, circuit-like | 0.2–3 Hz |
| Duffing | Forced oscillator, periodic/chaotic | 0.5–4 Hz |
| Logistic | Stepped, rhythmic randomness | 0.5–8 Hz |
| Henon | Folded, jumpy | 0.5–8 Hz |
| Ikeda | Spiral, swirling | 0.5–6 Hz |
| Tent | Abrupt, noise-like | 1–15 Hz |

### 6.2 Routes

Each route has a **destination** and a **depth**:

- **Drive** — 18 dB of movement. The most obvious.
- **Bias** — asymmetric movement, from grit to cleanup.
- **Feedback** — pushes the resonant fuzz in and out.
- **Tone** — opens and closes the post filter.
- **Mix** — moves between clean and driven.
- **Width** — global stereo movement.

**Spread** offsets the right channel's starting condition and mixes toward a
second attractor. At 0% both channels move together; at 100% they are
independent.

**Inject** multiplies the band input by the chaos value before the drive stage.
Small amounts (5–20%) add instability; large amounts (50–100%) turn the drive
into a chaotic amplitude modulator.

### 6.3 Making chaos musical

- Keep depth below 30% for movement you feel rather than hear.
- Route X to Bias and Y to Feedback for evolving fuzz.
- Slow Lorenz into Tone is a subtle "breathing" filter.
- Logistic or Tent into Drive gives rhythmic, stepped drive changes.
- Per-band Chaos Depth lets you keep the low band stable while the high band
  moves.

---

## 7. Bands and crossovers

The default split is 250 Hz and 3.2 kHz. Drag the handles in the spectrum.

- **Low** — fundamentals and weight. Use Triode or MOSFET, moderate drive, low
  Punch.
- **Mid** — presence and attack. This is where most distortion character lives.
- **High** — air and edge. Small amounts go a long way; LED and Diode are useful.

At 0 dB drive with per-band Mix at 0% and global Mix at 100%, the three bands sum
back to the input exactly. This makes it safe to automate the mix without a level
jump.

Tips:

- To keep the bass clean while distorting the rest, lower Band 1 Mix.
- To add only high-frequency harmonics, lower Band 1 and 2 Mix and drive Band 3.
- Move the low crossover up (400–600 Hz) for a tighter, more aggressive split.
- Move the high crossover down (1.5–2.5 kHz) for a darker, more "amp-like"
  distortion.

---

## 8. Output stage

- **Mix** — linear dry/wet.
- **Output** — −24 to +12 dB.
- **Width** — 0% mono, 100% unchanged, 200% wide.
- **Limiter** — instant-attack, 120 ms release, −0.13 dBFS. It is a safety net,
  not a sound-design compressor.
- **Auto Gain** — reduces each band's output as drive rises. Turn it off when
  you want drive to get louder.
- **Oversampling** — 1x, 2x, 4x or 8x with polyphase IIR half-band filters.
  Switching is crossfaded. 4x is a good default; 8x is useful on dense material
  and high drive.

---

## 9. Presets

Factory presets are built in. User presets are written to:

```
<Documents>/ACNA Audio/CONTORT/Presets/*.contort
```

The library scans only this folder, so presets from other ACNA products do not
appear.

### Factory library

**Foundation**

- **Init** — neutral starting point.
- **Basalt** — weighty low band, fuzz mid, diode top.
- **Melted Valve** — triode/pentode/MOSFET with bias for even harmonics.

**Chaos**

- **Chua Choir** — all bands on Chua's diode with tone and feedback modulation.
- **Slow Collapse** — very slow Lorenz into drive and bias.
- **Antenna** — fast Rossler on width and mix with heavy injection.
- **Strange Attractor** — Logistic map on bias and drive.

**Texture**

- **Rust Bloom** — fold, rectify and Chebyshev with a wide image.
- **Black Glass** — op-amp clipping and dark tone filters.

**Destruction**

- **Iron Filament** — high feedback and both drive stages.
- **Terminal Bloom** — bit crush and LED with chaos injection.
- **Contortion** — the extreme end: everything moving at once.

### Saving

Open the library, type a name, press **SAVE AS**. The file is written immediately
and appears in the list. **DELETE** removes the selected user preset; factory
presets cannot be deleted.

---

## 10. Themes

| Theme | Accent | Chaos |
|---|---|---|
| Molten | Orange | Violet |
| Volt | Acid lime | Cyan |
| Vapour | Violet | Mint |
| Ember | Amber | Red |

The theme is a host parameter, so it is saved with the session and can be
automated (unusual, but possible).

---

## 11. Performance

- 3 bands at 8x with all stages enabled is the heaviest setting.
- Each band runs one ADAA shaper plus an optional second stage and a tone
  biquad; the crossover is 4th-order.
- If CPU is tight: lower oversampling to 2x, reduce X2 use, or lower the number
  of active bands.
- The plugin reports its oversampling latency to the host (4 samples at 4x in the
  current build) and updates it when the quality changes.

---

## 12. Troubleshooting

**No sound / very quiet**
Check the global Mix, each band's Mix, the mode (Single uses only Band 1), and
whether a band is soloed.

**Too much noise or hiss**
High drive on the high band amplifies noise. Lower Band 3 Mix or Drive, or lower
the high-band Tone.

**The chaos is too fast / too random**
Lower Rate and Depth. For stepped but musical movement, try Logistic at
1–4 Hz with depth around 20%.

**Crackle when changing oversampling**
The engine crossfades over 45 ms. If your host is strict about latency changes,
set the quality before playback.

**A preset won't appear**
Check that the file is in `Documents/ACNA Audio/CONTORT/Presets` and has the
`.contort` extension.

**The UI is too large / small**
The editor is resizable. Drag the bottom-right corner. Minimum 1080 × 720.

---

## 13. Technical notes

- **ADAA.** Smooth circuits use first-order antiderivative anti-aliasing, which
  reduces aliasing without the cost of full oversampling. Bit crush and the BJT
  exponential are evaluated directly because their antiderivatives are either
  discontinuous or numerically hostile.
- **Band reconstruction.** Low and high bands are 4th-order Linkwitz-Riley; the
  mid band is the exact arithmetic remainder. Summing the three bands at zero
  drive returns the input sample-for-sample (verified by the test suite).
- **Chaos integration.** Continuous systems use RK4 with per-system step limits
  (Chua needs a finer step than Lorenz). Discrete maps are interpolated between
  iterates. Outputs are normalised with `tanh` and hard-limited to ±1.
- **Stability.** Every feedback path is bounded, every output is checked for
  finiteness, and the limiter has an instantaneous attack so it cannot be
  overshot by a single sample.

---

## 14. Support

ACNA Audio
Documents/ACNA Audio/CONTORT

© 2026 ACNA Audio. VST3 is a trademark of Steinberg Media Technologies GmbH.
