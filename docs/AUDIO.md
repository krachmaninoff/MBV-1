# MBV-1 — sound design and engineering notes

## v1.0.5 · two texture pedals

Both use the selected slot's existing 16,384-word bank. The first half holds source history. Mist uses the remaining space for input and stereo output diffusion. Each instance has its own modulation and feedback. The controls are shared across the board, but levels, bypass and histories stay independent.

* **Prism** (demo 13, Glass Lift): two pairs of crossfaded delay heads read at 1.5× and 0.5×. An unshifted tap keeps the pulse clear. FX → FX → K3 sets spacing and K4 controls regeneration. Try it after Reverse and before Fuzz.
* **Mist** (demo 17, Sea Loom): staggered overlapping grains sample different places in the history. Two run near pitch, one plays at half speed and one reads backwards. K1 Haze on Home increases scatter and slow pitch wander. K3 Bloom lengthens the windows and feeds more sound back through a damped diffuser. Try it after Fuzz and use OCT to split it from a clearer path.
* Both derive a filtered breath layer from the input envelope. Silence stays silent. The deliberately unstable pitch movement is in the wet layer; the dry note and downward Glide are separate. At four or more room assignments the existing reduced clock also slows these textures.

## v1.0.3 reference measurements

## Three ways to hear the changes

1. **The falling wash.** Load Factory A (save edits first). Start with K1 Haze 66, K2 Glide 62, K3 Bloom 68, K4 Burn 54. On the guitar part, play a low note and a fifth, hold the low note and move the fifth. Release both. Listen for the change in pitch behind the chord, then try Glide around 85. The bass should still have a definite pitch.
2. **The vacuum.** On FX, put Reverse before Fuzz. Start at 75% and 55% wet respectively, K3 rise 55. Try three short attacks separated by silence. Move Reverse behind Fuzz with K2. In the first order the swell drives the distortion, so its colour changes as it rises; in the second the reflections inherit the already distorted attack.
3. **The six-room experiment.** On FX, SELECT slot 1 and turn PRESET to Soft Focus. Set K1 to 36. Choose Copy right with ALGO and press SEL five times, then set OCT to 3 + 3. Raise just one K1. At 100% wet per stage a long build-up in series is normal. ALGO Reset → SEL twice restores stock types, order, bypass and split, retaining the six wet levels.

## What informed the sound

These are interviews, design references, documentation and source inspections. The plug-ins were not installed or auditioned here. The comparisons below are from our own host renders. No third-party plug-in code or presets were imported. The acoustic drum recordings are credited in the [notices](../THIRD_PARTY.md).

| Source | Observation and decision |
| --- | --- |
| [Tom Doyle interviewing Kevin Shields, Sound On Sound](https://www.soundonsound.com/techniques/classic-tracks-my-bloody-valentine-only-shallow) | The arm changes timbre and tuning unequally across strings. Wet rising taps can drive the amplifier, and the bass can have both clean and driven paths. Use one pressure trajectory per gesture, slightly different compliance per note, and keep bass mostly direct. |
| [Shields on chasing chords with EQ, via George Howlett](https://ragajunglism.org/tunings/menu/i-only-said/) | A moving resonance can suggest a different instrument. Let an input-sensitive vowel move through the falling layer rather than sweeping the entire mix. |
| [Neil Halstead, Synth History](https://www.synthhistory.com/post/three-questions-with-neil-halstead-of-slowdive) · [Frank Yang's board histories](https://spaceecho.chromewaves.net/2023/10/03/in-soft-focus-the-pedalboards-of-slowdive/) | Delay, modulation, dirt and room are separable. Keeping a distinct attack under a shifted tail makes a chord change legible. Retain the option of a second parallel branch. |
| [Curve, Musician interview](https://curve-online.co.uk/archive/articles/1992/musician.php) | The rhythm loop, bass and manipulated guitars have different jobs. Keep drum synthesis and its send independent of the guitar's pitch bend. |
| [Keeley Loomer](https://robertkeeley.com/product/loomer/) · [Catalinbread Soft Focus](https://catalinbread.com/products/soft-focus-reverb) | Increasing reflections and strum-controlled pitch are distinct from an ensemble or octave return. A rising envelope needs a distribution of arrivals. A diffuse space needs some unshifted signal. |
| [Eventide Blackhole](https://www.eventideaudio.com/plug-ins/blackhole/) · [Valhalla Bloom](https://valhalladsp.com/2010/12/02/valhallashimmer-tips-and-tricks-bloom/) · [Valhalla Shimmer](https://valhalladsp.com/2010/12/02/valhallashimmer-tips-and-tricks-shimmering/) | Inverse decay, an expanding field and pitched feedback do different things. Separate the envelope from the pitch motion. Filter the moving voice and let it sink when the input drops. |
| [Fraility Synth and FX](https://github.com/aable0/fraility) · [source](https://github.com/aable0/fraility/tree/HEAD/fraility_dsp/src) | The closest software instrument reference: pitched and noisy sources, dirt on either side of the room, damping and moving taps. Use a signal-following friction layer. Skip desktop-scale unison, persistent hiss, bit reduction and a second sequencer. |
| [Baby Audio Atoms](https://babyaud.io/atoms) | Continuing excitation is a useful alternative to a bright attack followed by a nearly static oscillator. Feed light filtered friction into the picked string and let the bridge course beat against it. |
| [Shimwash](https://github.com/twinpowers/schwung-shimwash/blob/HEAD/src/shimmerwash.c) · [Signalsmith reverb design](https://signalsmith-audio.co.uk/writing/2021/lets-write-a-reverb/) | Diffuse before the matrix. Modulate a subset of paths. A post-tank pitch voice avoids cumulative detuning. For six instances on the FM-1, use one pitch layer outside each loop instead of two shifters per loop. |
| [Sorrow Storm](https://github.com/spectralgarden/sorrowstorm) · [GazeBoard](https://github.com/donrelyea/gazeboard) | Useful comparisons for fuzz plus ambience and editable routing. A larger inventory or more presets alone would leave the exposed source unchanged. Keep one row of six, and spend memory on real independent histories instead. |

## Signal paths and trade-offs

* The earlier picked guitar began with a sine-heavy excitation and died into a narrow fundamental. The new excitation uses octave-banded pickup spectra, friction, a second course and a moving spectral balance. Low strings switch to a fixed half-rate clock at note start. Bass is exempt from the arm. The Tape engine now has its own worn dual-course voice.
* **Glide is downward only.** In the Sound On Sound interview above, Shields describes an unusually loose arm: the downward push, rather than a repeating strum wobble, does the work. On a real string, frequency is proportional to the square root of tension for a fixed vibrating length and mass per unit length. The firmware uses a small-strain approximation, scaled per string and by strike strength. A fresh stroke starts at its nominal pitch and eases down without cycling. Less pressure on a held note does not pull it sharp. Rearticulate for a fresh pitch. Chorus and the wet return are separate. On the glide-bar patch at A4, the primary oscillator settled at 440.00, 431.08 and 421.97 Hz at depths 0, 50 and 100. The bench checks both course increments every 32 frames.
* **Drums.** Fourteen CC0 Virtuosity Drums strikes supply kick, snare, closed and open hats, crash, ride, rim and two toms. The snare, rim and toms layer recorded attacks over tunable synthesized bodies. The remaining seven pads use synthesis. Fourteen playback voices let successive strikes overlap. Closed hats alternate recordings and damp the open hat. Repeated cymbal hits soften earlier tails and vary the playback rate slightly. The 188,493-byte companded bank uses 16 kHz kicks, toms and cross-stick, 22.05 kHz snares, 32 kHz hats and 28 kHz crash and ride. Samples are expanded before interpolation.
* **Kick and bass.** Each kick blends the body of a close-mic recording with early shell and beater detail from a separate overhead strike. The two variants are mixed offline; each uses one playback voice. Deep Stack and Chrome Four give the lower string harmonics a brief finger attack. The centred neck-pickup sound and reduced sub-octave sit under a separately driven bridge sound. The sub fades in above 49 Hz.
* **Band balance.** The bass track has a higher reference level and more low-mid harmonics. The snare, hats and cymbals use lighter filtering and a presence boost controlled by Channel tone. The reverb takes its input before the presence boost. The rack compensates for level lost at intermediate wet settings on the time-based pedals, capped at about 4 dB. The tremolo organ's upper drawbars and rotor fade faster than the fundamental between pulses.
* **Drum reverb.** LFO → ENV ×4 opens the project-wide return: Plate or Hall, decay, tone and mix. LFO K4 is a shortcut for mix. The independent 11.025 kHz network uses three input diffusers, four damped feedback lines and a diffuser per line. Plate has 12 ms of pre-delay; Hall has 32 ms and longer paths. Feedback depends on decay and path length. Mix is outside the loop. The return fades out at the lean and dry guard levels. For the MBV-1 showcase sound, choose Oxford, set kick and snare Channel levels to 87 and 85, then choose Hall, decay 53, tone 52 and mix 45.
* Reverse runs at 22.05 kHz with three entrance allpasses, a low cut and increasingly weighted taps. Fuzz cuts bass ahead of saturation, follows both channels with one power-supply envelope, then rolls off the speaker top. A tapped delay line builds a rising envelope; it does not play recorded audio backwards.
* Abyss uses a dark 11.72 kHz internal field at normal room rate. Five entrance allpasses feed eight unequal damped lines, mixed by an energy-normalized Hadamard transform. Two moving reads spread pitch motion. Overlapping descending heads feed a moving resonance after the matrix. A small input follower eases the wet return back on attacks. Two different diffusers feed the stereo outputs. The normalized loop multiplier is bounded below unity even at maximum Bloom.
* Six independent 16,384-word banks replace the single rack history. Keeping instance identity separate from effect type lets a tail move through the chain. Retyping one slot fades it and clears that bank in slices. Bypass clears the retired tail. Four or more room assignments lower the room clock for the whole board, giving slower, darker returns. Bypassing a room does not switch the clock. Timing parameters and macros are shared. Algorithms, levels, histories and bypass are independent.
* The transition uses an 80 × 72 cache in global RAM. v8 stores five pitched sends in addition to the existing kit send and retains a snapshot for Restore sends. The original clean bass body is calibrated at 12% send. The other pitched parts default to 100%. The kit keeps its per-pad offsets and independent reverb. v7 adds type, decay and tone to the v6 reverb mix. v2–v5 projects start with dry drum reverb. Use a spare slot to retain an older copy.

## Kit balance

Every kit has 16 starting gains in `app/kit_levels.h`. Oxford is the unity reference. The engine reads the selected kit's trim once per strike and scales the sample and shell together. It leaves the player's fader, mute, pan, send and pad edits in the tape. A separate gain correction compensates for the louder half-open hat recording on soft strokes and shorter kits.

`tools/kit_balance.py` measures 576 pads at velocities 62 and 105 on blank projects. Each score combines K-weighted hit energy, the first 35 ms of the strike and unweighted body energy. The trims make a partial correction so the quieter brushed and muted kits retain their character. The four-bar comparison uses beat 17 in Factory A scene E at a common master level. The dry drum spread fell from 2.05 to 0.94 dB; the complete mix varied by 0.22 dB across kits. Those figures describe that groove, not every possible pattern.

Run `python tools/kit_balance.py after` with NumPy and a current host to audit the bank. For a fresh calibration, capture `before` with the pre-calibration host, then run `generate` to write the header. Rebuild the calibrated host before running `after`. With both captures present the script also exports dry and full-band comparisons under `build/kit-balance/`.

## Factory and demo balance

The reference is the approved showcase performance rendered through the host at master 4096 before the film fades and loudness processing. The dense section from 00:26 onward was the reference for the balance of bass, kit and layered instruments. Each arrangement has its own six faders, rack blend and drum Hall return. The shared starting point is kick level 87, snare 85, Hall decay 53 and tone 52. Sparser songs get more sustain. These settings are copied into the working tape at load, so GLO and ENV edit the same values the renderer uses.

For the mix pass, the complete factory and demo arrangements were measured alongside four full-band scenes (C–F) with individual parts isolated at the mixer. A K-weighted energy estimate over 8192-frame Hann windows, excluding windows more than 10 dB below each take's mean power, put the full-song spread at 2.7 dB, down from 9.6 dB before balancing. This is a relative comparison, not a broadcast loudness reading. The quiet openings and cue mutes are part of the arrangement.

Run the host render bench with `--catalog` to check a complete pass of all 36 arrangements at full master. It reports unweighted stereo RMS and the percentage of blocks ending with over 4% limiter reduction. It checks duration, levels, peak bounds and excessive limiting. The original source performance is not needed for this check.

## Bench and listening protocol

Run the same `tools/soundcheck.py` with argument `before` on the v1.0.2 host and `after` on the v1.0.3 host with NumPy installed. Use the same `build/soundcheck/` folder. Each AB file plays old, half a second of silence, then new. A constant gain per take matches stereo RMS over the playing window; it is not perceptual loudness normalization. The raw WAVs and JSON reports remain separate. Only the dry tests isolate the voice engine. The wet tests include deliberate changes to Factory A's board and envelopes.

| Host measurement | v1.0.2 | v1.0.3 |
| --- | ---: | ---: |
| Dry offset guitar, strongest 4096-point Hann bin / total power | 55.86% | 42.80% |
| Dry air lead, strongest bin | 56.83% | 29.76% |
| Factory A, side / mid RMS | −18.30 dB | −11.82 dB |
| Factory A, mono fold-down relative to stereo RMS | −0.06 dB | −0.28 dB |
| Guitar chord, 1–2 seconds after release vs playing | −17.79 dB | −12.06 dB |
| High-macro wash, 3–3.5 seconds after release vs playing | −16.55 dB | −3.21 dB |

These numbers describe changes, not a quality score. A concentrated peak can still be desirable for bass. The extreme wash loses 2.67 dB on mono fold-down. Try the wet chord in mono and turn down Bloom if the old harmony stays too long. For an exposed lead, compare the dry files before deciding how much haze to add.

`tools/kits.py before` and `tools/kits.py after` use a common dry groove with a ghost hit for all 36 kits. `AB-kits.wav` alternates the earlier synthesis-only prototype and the acoustic revision for Baggy, Bristol, Oxford, Jungle, Tea towel, Brushwork, Tin chapel, Dub cellar, Brick hall and Cold steel. `kits-after.wav` is the full bank in order, at actual relative levels.

`tests/cymbals.py` renders 16 strikes each of closed hat, open hat, ride and crash, in that order. Compare eighths and sixteenths at 90, 120 and 165 BPM in `build/soundcheck/plates-<bpm>-<division>.wav`. Listen for abrupt cuts, harsh buildup and identical attacks. The test compares `plate.wav` and `hall.wav` to short, dark and low-mix variants with the rack off. Factory A measured −5.64 dBFS peak and −13.09 dBFS RMS in the host render.

`tests/stack.txt` covers replacement, duplicate instances, movement, independent wet/bypass, split, local copy, reboot and reset. `tests/render_cost.c` exercises every algorithm six times, checks pitch across the rate change, and stresses guard recovery, panic and the transport. `tests/tails.py` checks sustained playback and all eleven room and texture choices. Host time is not the hardware deadline: on the FM-1, compare Haze and Bloom at their defaults and at maximum, monitor drops in GLO twice, and compare the default, 3 + 3 and six-in-series boards.
