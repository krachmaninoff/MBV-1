# MBV-1

**krachmaninoff / M-VAVE FM-1 / v1.0.2**

Write a backing track, push a reverse swell through fuzz, then hold a section while you play over it. MBV-1 is a six-track shoegaze groovebox for the M-VAVE FM-1 with 256 sounds, 36 kits, 200 beats and 32 editable songs.

[![Watch MBV-1](docs/release.jpg)](https://krachmaninoff.github.io/MBV-1/MBV-1.mp4)

[Play in the browser](https://krachmaninoff.github.io/MBV-1/) · [Watch MBV-1 · 0:58](https://krachmaninoff.github.io/MBV-1/MBV-1.mp4) · [Controls PDF](https://krachmaninoff.github.io/MBV-1/MBV-1.pdf) · [Firmware](https://github.com/krachmaninoff/MBV-1/releases) · [Sound library](docs/SOUNDS.md) · [Walkthrough](docs/WALKTHROUGH.md)

| Play along | Program a break | Split the pedals | Build a song |
|:---:|:---:|:---:|:---:|
| ![Current and next chords](docs/screens/band.png) | ![Snare lane](docs/screens/drums.png) | ![Two parallel effects paths](docs/screens/parallel.png) | ![Arrangement editor](docs/screens/song.png) |
| HOME | LFO → SEQ | FX | EDIT |

| Find a band sound | Pick an instrument | Arpeggiate | Watch the film |
|:---:|:---:|:---:|:---:|
| ![Slowdive sleeve](docs/screens/sleeves.png) | ![Offset guitar](docs/screens/guitar.png) | ![Bounce arpeggio](docs/screens/arp.png) | ![Live exposure](docs/screens/stage.png) |
| ENV twice | ENV three times | ARP | LFO twice |

[All 24 simulator screens](docs/contact.png) · [Individual 240 × 240 PNGs](docs/screens/) · [Startup film](docs/boot.mp4) · [Installation](#installation-and-return) · [Research](MASTERPLAN.md)

## Installation and return

Back up the FM-1 and keep a known-good return package. MBV-1 does not import projects from other firmware. Switching firmware can erase user data. Download the `.fwsc`, `SHA256SUMS` and the notices archive together. Compare `Get-FileHash .\MBV-1-v1.0.2.fwsc -Algorithm SHA256` with the firmware entry. Use the normal **firmware** operation in [M-Flasher](https://github.com/jvitkauskas/m-flasher) with your existing m-bootloader, or the Hub installer. Never select **Flash Bootloader**. Stop on any model, verification or flash error. To leave MBV-1, use the normal update path with another known-compatible package or M-VAVE's updater and official FM-1 firmware. Changing back does not restore data. See [release testing](docs/RELEASE.md) and [notices](THIRD_PARTY.md).

## Quick start

| Play drums | Write the band | Count in | Overdub |
|:---:|:---:|:---:|:---:|
| ![Pads](docs/screens/pads.png) | ![Six parts](docs/screens/sequence.png) | ![Count](docs/screens/count.png) | ![Take](docs/screens/record.png) |
| LFO | SEQ | REC from stop | REC while playing |

1. **PLAY** starts the current project. **SAVE → white 1–4 → SEL twice** opens a saved song. **SAVE → white 5 → SELECT → SEL twice** loads a demo. Loading replaces unsaved edits. To start fresh, stop and choose **SAVE → K1 Blank → SEL twice**.
2. **LFO** opens the drums. Play the 16 white keys, starting with kick, snare and hat. **SEQ** opens the lanes. Turn SELECT to choose one and tap white keys to toggle steps. Try kick on 1, 5, 9 and 13 and snare on 5 and 13. Tap SEQ again to see the whole band.
3. **SEQ** from a pitched part opens the band grid and loops this scene. SELECT or black keys 1–6 choose lead, chords, guitar, bass, drone or drums. White keys edit the selected row. SEL mutes it. SEQ switches between overview and detail. **EDIT → SEL** returns to the arrangement.
4. **REC** captures notes or hits on the selected part. From stop, wait four clicks. During playback, wait for the next bar. Play one pass: recording closes at the part length and the band keeps looping. REC finishes early; PLAY stops. **SEL cancels or undoes** while shown, before you change page, turn a dial or start another take. Use SAVE to keep the result.

**If a sound runs away, press both OCT buttons together** (Escape in the player). This stops playback, releases voices, clears the rack and sets the USB input to zero. Turn MASTER down before reconnecting a host.

**Checking PLAY on the FM-1:** start with MASTER low. Press GLO twice, note `drops`, then press PLAY and watch for 30 seconds. `DSP %` is the smoothed render load; `peak %` is its highest value since boot. `drops` counts missed audio buffer handoffs since boot. A rising count means playback actually missed deadlines. The red `DSP` indicator stays visible for two seconds after any block uses over 90% of its time; `LIM` means output limiting. The simulator shows dashes for hardware-only readings.

The device renders one 256-frame block ahead (5.8 ms additional latency). The guard starts at `full` (14 pitched voices). Sustained load or a late block can switch to `light` (9 voices, fewer reverse and chorus taps), then `lean` (6 voices and shorter percussion tails), then `dry` (4 voices and rack bypass). `ECO` identifies either reduced-effects mode. Stop, release the keys and set USB input to zero to allow recovery after about three quiet seconds. Track settings and saved boards are not rewritten.

**Recording detail.** REC writes events, not audio. Notes snap to the nearest sixteenth, including swing. Holding a key sets its gate. Each pitched step stores one note or chord root; the most recent note on that step wins. Each drum lane has independent hits. Existing events on other steps remain. The first recorded event unmutes that part. The scene loop uses its own mutes and original key, without song-cue mutes or transposition.

**Play an arpeggio.** Press ARP and hold several panel keys. It works while stopped. K1 chooses up/down/bounce/outside-in, K2 sets the division from quarter to 32nd including triplets, K3 note length, K4 octave range. SELECT adjusts tempo. With REC and PLAY running, pulses write into the current sixteenth-note cells. Press ARP again to leave. **To hold a song section**, press ARP then SEL. Return to Band and press SEL to advance on the bar. Arpeggiator settings are live, not stored in tapes.

## Listen first

Power on the [browser player](https://krachmaninoff.github.io/MBV-1/) and scroll below the keys. **Listen** auditions one item. **Play all** plays the selected bank once, starting at your selection. **Stop** returns to the working session. The three banks are 32 songs, 256 dry patch auditions and 36 kits playing the same four-bar groove. The listening room pauses the main instrument and runs a separate copy of the synth.

**To edit a demo on the FM-1 or in the player:** press SAVE, tap white 5, turn SELECT to choose a song. SEL twice replaces unsaved edits and starts the arrangement, on the next bar if playing. Each demo runs 12 bars, with eight editable scenes and looping off. To open it again after power-off, stop and save it to a slot. [Full demo index](docs/SOUNDS.md#32-original-demos).

[![The listening room playing Still Tides](docs/listening.png)](docs/listening.png)

[Startup](docs/player.png) · [Phone layout](docs/phone.png) · [Page overview](docs/pages.png)

## First take

Open the locally built `build/MBV-1.html` in Edge or Chrome and choose **Power on**. Start at low volume. The four shell hits open a three-second film, followed by a 2.6-second title hold. Play or turn anything to skip. Space runs the band. Drag or scroll dials and play the printed letter keys. On the hardware use PLAY, ALGO for part and PRESET for sound. The screen and synth run the same C sources in both builds.

1. On a pitched part press **ENV twice**, turn SELECT to Slowdive and try PRESET 5 and 6. Turning a family or variant edits the selected part. **SEL** also copies a board and macros into this scene. On voices 5–8 it sets the global room, pulse rate/depth, echo division and feedback as well. **ENV a third time** opens guitar / bass / pad / drone / noise / lead. Turn SELECT for type and PRESET for sound. HOME returns to the band. All **256 patches** are available through normal PRESET browsing.
2. Press **FX**. Select Reverse, raise K1 wet, and move it through Fuzz with K2. Listen to the difference on a short note. PRESET chooses MidiVerb II 40, 42, 45, 46, 47 or 49, then the native Focus and Strings returns. FX again exposes tremolo rate and depth, tape time and feedback. Try rate 4 for two pulses per beat.
3. Use **HOME** to reach live. White 1–8 cue scenes A–H at the next bar, leaving the automatic arrangement. White 9–14 mute the six parts; 15 copies and 16 pastes, including a local board. Black 1–8 change voicing, 9 toggles panel latch. SEL toggles the fill. **EDIT → SELECT → SEL** returns to the arrangement at the selected cue.

### Write a song

**Make a second ending.** Start with a 16-step bass line. On the six-row SEQ screen, select bass and press the second-last black key (10). The line repeats across 32 steps and the editor shows the copy. Hold a note in the second bar and turn K1 for pitch or K2 for gate. A quick tap erases; holding for a third of a second lets you inspect a note without erasing it. On drums, K2 edits velocity.

**Black 10 doubles, black 11 undoes.** These shortcuts work on the six-row overview. Double any part of 1–32 steps. All 16 drum lanes, rolls and probabilities copy together; scene-wide macro motion stays in place. If there are hidden events beyond a shortened loop, press 10 again while prompted to replace them. The last black key restores one grid edit, including a pattern replacement. Switching between detail and overview keeps undo; leaving SEQ clears it.

* **SAVE** opens the song library. K1 chooses Save, Load, Factory, Blank or Demo. K2, SELECT or PRESET picks the slot or demo. SEL twice confirms; HOME cancels. Load, Factory and Demo can switch on the next bar; SEL cancels a queued switch. Stop before saving or making a blank project. The last saved or loaded slot becomes the startup song. After a live load, press PLAY to stop before powering off. Factory and Demo only become startup songs if saved. With no preference the instrument tries A, then Factory A. Browser slots use local storage for this origin.
* **SEQ**: each part loops 1–64 sixteenths. OCT changes page. White keys toggle steps. K1 note, K2 gate, K3 part length, K4 global swing. Hold a step while turning K1/K2 to set it. Chords sequences a four-note voicing per trigger. The drum row shows all hits until selected, then shows the current lane. Press SEQ for detail.
* **Drums**: LFO opens pads. Black keys play softer hits. K1 kit, K2 gain, K3 length, K4 swing. In drum detail, SELECT picks the lane, K1 browses replacement patterns and K2 sets strength. Press SEQ to replace drums and drum locks or SEL to cancel. Patterns 1–128 are 32 grooves with four treatments each: core, dub cut, sticks, blown-out fills. 129–192 add 32 grooves with cut and roll variations. 193–200 are industrial rhythms. PRESET picks one of 36 synthesized kits.
* **SEL in detail**: white key or SELECT picks a lock step. K1 rolls 1–4, K2 probability 25–100%, K3 chooses a macro, K4 locks it for this step (1–63, zero releases). One drum lane and one macro per step. Drum locks follow the drum loop; macro locks repeat every 64 steps. Press SEL again to exit.
* **EDIT** browses cues. NOW is playing, PICK is the cursor, NEXT is queued. SELECT or white 1–8 picks without triggering; OCT moves eight cues. During playback SEL queues the pick for the next bar. Press SEL on the same pick to cancel, or choose another and press SEL to replace it. Stopped, SEL readies a cue and PLAY starts the pick. Stop clears the queue.
* **EDIT again** toggles the cue editor without moving the cursor. K1 scene, K2 bars (0 holds), K3 transpose ±12, K4 cue count. White 1–8 assign scenes, 9–14 mute per cue, 15 deletes and 16 duplicates. Changes to the playing cue take effect on a bar boundary. Stop to remove the active cue. ARP then SEL holds, SEL on Band advances at the next bar.
* **GLO**: part gain, drum send, USB return, rack mix. SEL mutes. GLO again: boot (1 audible, 2 silent, 3 short, 4 skip), reduced motion, colour stock, loop song. Save the project to retain its settings. **LFO twice** opens the full-screen film, SELECT changes colour. Macros on band/live/film: Haze, Glide, Bloom, Burn.

### Shape a sound

**Pitched tracks:** ENV opens attack, release, tone and gain. Turn SELECT forward one detent for colour, air, drift and edge. Each starts at 50 (the patch as designed). Drift scales the pitch movement from Glide. These four offsets follow the scene and track when copying scenes and switching presets. The 32 engines include picked strings, bowed strings, breath-driven reeds, ring modulation, octave fuzz, octave swells and bounded phase feedback. Try Pale Saints → foxglove, Spacemen 3 → slow orbit and Boris → earth wire.

**Drums:** press ENV repeatedly or turn SELECT. Play a pad on any of these pages to select and audition it. Settings apply to subsequent hits across the project; the kit itself changes per scene.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| Tune | Lane | Pitch | Decay | Whole kit gain |
| Shell | Model | Wire noise | Attack snap | Saturation |
| Channel | Pad gain | Brightness | Pan (50 centre) | FX send (50 follows GLO; 0 dry, 100 fully routed) |

Model 0 follows the kit. Override just the snare or build a hybrid kit: 1 skin, 2 felt, 3 chopped, 4 metallic, 5 dub, 6 crushed, 7 spring, 8 room. Older v2/v3 project records load with neutral settings; saving upgrades the record to v4. Keep backups before changing firmware.

### Wire a board

All six pedals run left to right on one row. SELECT or white 1–6 picks up a pedal. K1 wet, K2 inserts it anywhere, K3 reverse swell length, K4 overall mix. White 9–14 jumps it directly to slots 1–6; the other pedals retain their order. SEL or white 7 bypasses; enabling a zero-wet effect starts at 50%. OCT changes the split point from serial to two equal parallel returns. White 8 toggles the split after the selection. **2 + 4**, for example, feeds the original input separately to slots 1–2 (pink) and 3–6 (cyan). White 15 forks the shared board for this scene or discards the fork and rejoins the shared board. White 16 resets order, bypass and split. Wet levels follow pedal identity. The MidiVerb program, time controls and rack output mix are global. A clean bass path and independent drum send keep the rhythm audible.

USB/TRS MIDI channels 1–5 play the pitched tracks, 10 the drum kit from note 36, other channels follow selection. CC16–19 control macros, CC64 holds the arrangement, CC65 advances, FA/FC start and stop. USB return is host audio, enabled with GLO K3. Disable host monitoring of the returned signal before raising it. The browser build uses simulated ports. External MIDI clock, individual drum nudges, deep undo and a project librarian are outstanding.

## Build and verification

Clone recursively, or run `git submodule update --init --recursive`. Windows x64: use uv, Python 3.14 and a short NTFS path. Set `MBV_CACHE` to the directory containing the [FriBiDi archive](https://repo.msys2.org/mingw/ucrt64/mingw-w64-ucrt-x86_64-fribidi-1.0.18-1-any.pkg.tar.zst) and, for the device, [open Pi32v2 LLVM zip](https://github.com/jvitkauskas/pi32v2-llvm/releases/download/pi32v2-23.1.8-4/pi32v2-llvm-23.1.8-4-windows-x64.zip). `build.py` checks the archive hashes. Set `AC79_SDK` to the AC79NN SDK V1.2.1 checkout (`d179b4484759423312073f5fbb232501aa491047`) with `cpu/wl82/tools/{uboot.boot,cfg_tool.bin,cfg/eq_cfg_hw.bin}`. Linux uses native cc, FriBiDi and `FM1B_OPEN_TC` pointing at the open compiler's `bin`.

```powershell
uv run --no-project --python 3.14 --with ziglang==0.14.1 --with pillow==13.0.0 python build.py web
uv run --no-project --python 3.14 --with pillow==13.0.0 python tests/run.py
uv run --no-project --python 3.14 python tests/tails.py
uv run --no-project --python 3.14 --with ziglang==0.14.1 python -m ziglang cc -O2 -g0 -ffp-contract=off -std=c99 -DPLAT_HOST -Ibase/include -Iapp -Iapp/build/gen tests/render_cost.c -o build/render-cost.exe
./build/render-cost.exe
uv run --no-project --python 3.14 --with pillow==13.0.0 python tests/layout.py
uv run --no-project --python 3.14 --with playwright python tests/browser.py
uv run --no-project --python 3.14 --with pillow==13.0.0 --with reportlab==5.2.0 --with pymupdf==2.3 python tools/press.py --video
node tools/mixtape.mjs
uv run --no-project --python 3.14 --with pillow==13.0.0 python tools/walkthrough.py
uv run --no-project --python 3.14 --with pillow==13.0.0 python build.py device
```

`web` also builds the host. Browser checks use Edge on Windows. The press script uses ffmpeg and the preceding test captures. Use Node 20+, ffmpeg and ffprobe for the optional chaptered album (`build/MBV-1.m4a`, individual tracks and playlist in `build/mixtape/`). Device output is `app/build/mbv1.fwsc` with the platform update loader. The GitHub workflow builds previews; manual hardware validation, attested releases and Hub ownership verification are separate release steps.

### Startup percussion

The FM-1, browser player and simulator use the same [startup cues](app/performance.h). MBV-1 synthesizes four snare hits and the following kick and cymbal accent using timing and velocity from a MIDI performance. The source MIDI is neither required to build nor bundled with the firmware. See [credits](THIRD_PARTY.md).

### Build cleanup

Run `python tools/prune.py` with Python 3.14 to preview removal of generated frames, temporary renders and cache files. Pass `--final` to include extracted toolchains, staged sources, simulator and debug objects. Add `--apply` after reviewing the list. Rebuild before testing again. The script only operates on ignored paths inside this checkout.

The maker confirmed clean playback after the DSP update on an FM-1. Read the [release checklist](docs/RELEASE.md) for what has been tested on the current candidate.

## License

MBV-1 © 2026 krachmaninoff. The firmware is licensed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`). See [third-party notices](THIRD_PARTY.md) for individual component and artwork terms.
