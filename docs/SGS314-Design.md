# SGS 314 Design — Spring Reverb

Build-ready design for the standalone spring reverb, added by owner decision on 2026-12-11 during the SGS 313 design session. The same `SpringReverb.hpp` engine is copied frozen into SGS 313 (its §10/§13); this module is the standalone form specified in the workspace guidelines' spring reverb clone specification. Items labelled **clone decision** are deliberate choices where sources are silent.

## 1. Identity and packaging

- Module spoken name: **SGS 314**. Description field subtitle: "Spring Reverb — dispersive spring reverb effect, in the Buchla 208 manner."
- Plugin slug: `SGS314`. Brand: Warrior Audio Labs. Test build file: `SGS314-mac-arm64.vcvplugin`.
- Package lives in `SGS Buchla-style Modules/SGS314/`. It is an audio effect: monophonic input path (channel 1 only if a polyphonic cable arrives, duplicated to both outputs per §5).

## 2. Panel

- Size: **18HP wide (270 px) × standard Rack height (380 px)**.
- Column layout (centre x=135): Audio Input jack (135, 52); Mix knob (135, 112); Dwell knob (135, 172); Tone knob (135, 232); Wet Output jack (75, 300); Main Output jack (195, 300).
- Screws: standard four corners. SVG (`res/SGS314.svg`, 270×380): title "SGS 314", subtitle "Spring Reverb", small labels (Input, Mix, Dwell, Tone, Wet, Main Out). All text inside panel; artwork secondary.
- Widget creation order is the §4 tab order.

## 3. Architecture summary

Audio drives a feedback delay network approximating spring dispersion: four parallel modulated delay lines with allpass dispersion and a tone lowpass inside the feedback loop, soft-limited feedback for stability. Wet Output is the network output; Main Output is dry input plus wet at the Mix setting.

## 4. Tab order (creation order, exact)

Audio Input port, Mix knob, Dwell knob, Tone knob, Wet Output port, Main Output port.
Totals: **3 parameters, 1 input, 2 outputs** (6 tab stops).

## 5. Parameters and ports (IDs are build contract)

Parameters: Mix 0, Dwell 1, Tone 2. `PARAMS_LEN = 3`.
Inputs: Audio Input 0. `INPUTS_LEN = 1`.
Outputs: Wet 1 = output 0, Main = output 1. `OUTPUTS_LEN = 2`.

| Parameter | Widget | Range | Default | Randomize |
|---|---|---|---|---|
| Mix | RoundBlackKnob | 0…1, display % | 0.25 (25%) | On |
| Dwell | RoundBlackKnob | 0…1, display % | 0.5 (50%) | On |
| Tone | RoundBlackKnob | 0…1, display % | 0.5 (50%) | On |

Names (exact): "Mix", "Dwell", "Tone", "Audio input", "Wet output", "Main output".

## 6. DSP (locked algorithm — shared with SGS 313)

Rack-free engine in `src/SpringReverb.hpp`, used verbatim (frozen copy) inside SGS 313.

- **Delay lines:** four parallel lines, base delays 19.3, 23.7, 29.1, 34.9 ms (sample counts rounded at the runtime sample rate), each read with linear interpolation under slow LFO modulation: rates 0.13, 0.17, 0.23, 0.29 Hz, depth ±0.4 ms, phases starting at 0. Buffers are zero-initialised.
- **Loop per line, per sample:**
  1. `fb = tanh(state) × feedbackGain`, where `feedbackGain = dwell × 0.92` and `state` is that line's tone-filter state from the previous sample. (Soft limiting by tanh keeps the loop bounded at Dwell 100%.)
  2. Write `input × 0.25 + fb` into the delay line.
  3. Read `y` at the modulated delay position.
  4. Allpass dispersion: first-order allpass `H(z) = (a + z⁻¹)/(1 + a·z⁻¹)` with a = 0.5, per line state: `out = a×in + state; state = in − a×out; y = out`.
  5. Tone lowpass: `state += toneCoeff × (y − state)`, `toneCoeff = 1 − exp(−2π·toneHz·dt)`, `toneHz = 200 × 40^tone` (200 Hz at Tone 0 to 8 kHz at Tone 1). The filtered value becomes the line's stored `state` for the next sample's feedback.
  6. Accumulate the line's tone-filtered output into the wet sum.
- **Wet output:** `wet = 10 × tanh(wetSum / 10)` soft-clipped, clamped ±10 V. Input sanitised (`isfinite`) and clamped ±10 V before the network.
- **Main output:** `clamp(dryInput + wet × mix, −10, 10)`.

> **Build note:** the allpass in step 4 is the normative form; no other allpass arrangement is to be substituted.

## 7. Defaults, reset, randomize (locked)

- New module: Mix 25%, Dwell 50%, Tone 50%.
- `onReset`: Rack restores parameter defaults; module clears all delay buffers, allpass/tone states, and resets LFO phases to 0. No stored JSON state.
- Randomize: Mix, Dwell, and Tone randomize.

## 8. Factory presets (three, locked set)

Files in `presets/SGS314/*.vcvpreset`:

| Preset | Mix | Dwell | Tone |
|---|---|---|---|
| Classic Spring | 35% | 60% | 50% |
| Cavernous Dwell | 60% | 90% | 30% |
| Bright Splash | 25% | 35% | 85% |

## 9. Package file structure and verification (build contract)

```
SGS314/
  Makefile
  plugin.json               (slug SGS314, name "SGS 314", brand Warrior Audio Labs, version 2.0.0, GPL-3.0-or-later)
  src/plugin.cpp
  src/SGS314.cpp            (module + widget per §§2–7)
  src/SpringReverb.hpp      (Rack-free engine per §6; frozen copy also ships in SGS 313)
  res/SGS314.svg            (270×380 panel per §2)
  presets/SGS314/*.vcvpreset (three files per §8)
```

Per `docs/Build-Checklist.md`, plus SGS 314-specific tests (standalone harness against `SpringReverb.hpp`):

1. Stability: 20 s of white noise at ±5 V with Dwell 100% produces no NaN/inf samples and wet RMS stays below the input RMS × 4 (bounded ringing, no blow-up); output returns to silence within ~3 s of input stop at Dwell 90%.
2. Spring character: a short click produces a bright metallic splash with fluttering repeats (wet energy present ≥200 ms after the click at Dwell 75%); a sine glide through the network smears pitch audibly (wet spectral centroid lags the dry glide — harness checks wet has energy between dry partials, or judged by owner listening test).
3. Tone: Tone 0 vs 100 wet spectra differ in the documented direction (dark vs bright) by a measured high-frequency energy ratio.
4. Mix law: Mix 0% Main equals dry input exactly; Wet Output is independent of Mix.
5. Static: 3 params / 1 input / 2 outputs once each in §4 order; widgets inside 270×380.
6. Compile clean + `-Wall -Wextra` syntax clean. Owner VoiceOver/ear test at build-cycle end.

## 10. Clone decisions and deviations summary

- The entire DSP is a clone design approximating spring dispersion (the hardware control set for the 208c reverb section is not fully published); control names Mix/Dwell/Tone follow the workspace spring specification.
- SGS 314 exists alongside the internal SGS 313 spring by owner decision (2026-12-11); both packages freeze their own copy of the engine header so neither depends on the other at runtime.

## 11. Acceptance criteria

Complete when implemented exactly as above, Build Checklist Gates 1–8 pass (including §9 stability test), the three presets load, packaging/installation is hash-verified on go-ahead, and the plain-English completion report is delivered with owner runtime testing pending at build-cycle end.
