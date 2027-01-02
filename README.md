# MBV-1

**krachmaninoff / M-VAVE FM-1 / v1.1.0**

Write a backing track, push a reverse swell through fuzz, then hold a section while you play over it. MBV-1 is a six-track shoegaze groovebox for the M-VAVE FM-1 with 256 sounds, 36 kits, 200 beats and 32 editable songs.

[![Watch MBV-1](docs/release.jpg)](https://krachmaninoff.github.io/MBV-1/MBV-1.mp4)

[Play in the browser](https://krachmaninoff.github.io/MBV-1/) · [Manuals & controls](https://krachmaninoff.github.io/MBV-1/manuals.html) · [Watch MBV-1 · 0:58](https://krachmaninoff.github.io/MBV-1/MBV-1.mp4) · [Download firmware](https://github.com/krachmaninoff/MBV-1/releases) · [Installation](#installation-and-return)

## What changed

- **v1.1.0 · Contextual help.** Hold HOME and turn SELECT to browse tips for the current editor. The web player adds live control labels. The panel map, quick start and illustrated manual explain each use of SEL.
- **v1.0.5 · Routing and textures.** Give each part its own send to the six-pedal board. Prism adds pitched echoes and Mist scatters a chord into overlapping grains.
- **v1.0.4 · Panel lights.** Follow the sequence on the illuminated keys while you play.
- **v1.0.3 · Reworked sound engine.** Guitar notes bend down while the bass stays in tune. Recorded drum hits and synthesized percussion share 36 balanced kits with independent Plate and Hall reverb.

## Meet the panel

**[Printable control map · 2 landscape pages](docs/MBV-1-controls.pdf)** — [Page 1: the full FM-1](docs/control-map.png) labels the knobs, buttons and keys. [Page 2: tasks and controls](docs/control-tasks.png) shows which buttons to tap from Home, what SEL does and what each knob changes.

**[Printable quick start · 2 pages](docs/MBV-1-quick-start.pdf)** — Print double-sided for a labeled FM-1 panel and eight short recipes.

**[Illustrated manual · 20 pages](docs/MBV-1.pdf)** — Try a snare roll (p. 5), arrange a song (p. 6), compare pedal orders (p. 8) or record a loop from scratch (p. 11). Find knobs on p. 12, SEL on p. 13, editor commands on pp. 14–17, MIDI and USB on p. 18, browser and system settings on p. 19 and troubleshooting on p. 20.

[![FM-1 on Home: MASTER, SELECT, PRESET and ALGO at left, K1–K4 and two rows of buttons at right, playing keys below](docs/panel.png)](docs/MBV-1-quick-start.pdf)

**Turn SELECT**, the knob beside MASTER, to set tempo on Home, move to a step in SEQ or choose a pedal in Rack. **Tap SEL**, the button between FX and ENV, to do the following:

| Where you are | What tapping SEL does |
|---|---|
| Home during a song | Advance to the next cue on the next bar, even though Home has no SEL label. From stop, select the next cue immediately. |
| Home in a scene loop | Show the song shortcut. Tap EDIT, then SEL to return to the arrangement. |
| Mixer | Mute or unmute the selected part in this scene. |
| SEQ | Add a note or hit to an empty step, or **erase** a filled step. To edit an existing note, turn K1 or K2 instead. |
| Rack | Bypass or enable the selected pedal. |
| Files | Review the choice, then press again to confirm. Tap HOME instead to cancel before writing. |

If you picked a menu command, SEL runs that command. During a take, SEL cancels or undoes it. Hold HOME to check before you tap.

Follow the steps **one at a time**. Press means tap and release. “Twice” means two separate taps. **OCT+** is one button. The only two-button command during play is [panic](#panic).

### Hold HOME for a live panel map

1. **Hold HOME** to see the current panel. The first card tells you what a tap on SEL would do, such as *mute guitar* or *bypass Reverse*.
2. **Keep holding HOME and turn SELECT** to browse three tips for this editor. Turn either way. The fourth turn brings you back to the first card. You can play the keys while reading.
3. **Release HOME** to try the tip. Your selection stays in place. In the browser, hold **7** and use the left and right arrow keys.

| Rack · current action | Change a pedal | Route one part | Split the chain |
|:---:|:---:|:---:|:---:|
| ![Current action](docs/help-rack.png) | ![Change a pedal](docs/help-rack-1.png) | ![One part](docs/help-rack-2.png) | ![Parallel routing](docs/help-rack-3.png) |

| Home · change sounds | Live · launch a scene | SEQ · edit a step |
|:---:|:---:|:---:|
| ![Home help](docs/help-home.png) | ![Live help](docs/help-live.png) | ![Sequencer help](docs/help-seq.png) |
| **Sleeves · apply a rig** | **Mixer · mute a part** | **Rack · bypass a pedal** |
| ![Sleeves help](docs/help-sleeves.png) | ![Mixer help](docs/help-mixer.png) | ![Rack help](docs/help-rack.png) |

Try this: press **GLO**, turn **ALGO** to guitar and hold **HOME**. Check what SEL will do. Release HOME, press **FX** and hold **HOME** again. The same button now controls the selected pedal. A short tap of HOME returns from an editor; tapping HOME on Home opens Live.

### Find a page

Start on Home. For the two ENV examples, turn ALGO to a pitched part such as guitar first.

| Play along | Program a break | Split the pedals | Build a song |
|:---:|:---:|:---:|:---:|
| ![Current and next chords](docs/screens/band.png) | ![Snare lane](docs/screens/drums.png) | ![Fuzz, Reverse and Chorus in parallel with Tremolo, Tape and Soft Focus](docs/screens/parallel.png) | ![Arrangement editor](docs/screens/song.png) |
| Stay on Home | Press LFO, then SEQ | Press FX | Press EDIT |

| Find a band sound | Pick an instrument | Arpeggiate | Watch the film |
|:---:|:---:|:---:|:---:|
| ![Slowdive sleeve](docs/screens/sleeves.png) | ![Offset guitar](docs/screens/guitar.png) | ![Bounce arpeggio](docs/screens/arp.png) | ![Live exposure](docs/screens/stage.png) |
| Press ENV twice | Press ENV, then OCT+ | Press ARP | Press LFO twice |

[Release notes](docs/RELEASE_NOTES.md) · [All 24 simulator screens](docs/contact.png) · [Individual 240 × 240 PNGs](docs/screens/) · [Startup film](docs/boot.mp4) · [Sound library](docs/SOUNDS.md) · [Walkthrough](docs/WALKTHROUGH.md) · [Research](MASTERPLAN.md)

## Installation and return

Back up the FM-1 and keep a known-good return package. MBV-1 does not import projects from other firmware. Switching firmware can erase user data. Download the `.fwsc`, `SHA256SUMS` and the notices archive together. Compare `Get-FileHash .\MBV-1-v1.1.0.fwsc -Algorithm SHA256` with the firmware entry. Use the normal **firmware** operation in [M-Flasher](https://github.com/jvitkauskas/m-flasher) with your existing m-bootloader, or the Hub installer. Never select **Flash Bootloader**. Stop on any model, verification or flash error. To leave MBV-1, use the normal update path with another known-compatible package or M-VAVE's updater and official FM-1 firmware. Changing back does not restore data. See [release testing](docs/RELEASE.md) and [notices](THIRD_PARTY.md).

## Quick start

### Hear the guitar by itself

Start on Home with a song that has a guitar part. Set MASTER low and press PLAY.

1. **Press GLO** to open the mixer.
2. **Turn ALGO** until the guitar row is highlighted.
3. **Press OCT+** to solo the guitar. Listen for the attack of each note and the sound that hangs behind it.
4. **Press OCT+ again** to bring the band back with your previous mutes intact.

Want to hear the whole band but put the pedals on guitar alone? Try [Guitar only](#wire-a-board).

### Try another part

Start each of these examples on Home. **All 27 keys play music on every page.** Use the panel buttons and knobs to edit. The four values above the button legend follow K1–K4 from left to right.

| Task | Panel controls |
|---|---|
| Change instrument | Turn ALGO to choose a part, then turn PRESET to audition sounds. For pitched parts, press ENV, then press OCT+ for instrument types or OCT− for bands. |
| Mix one part | Press GLO. Turn ALGO to choose a row and K1 to set its level. Press SEL to mute or unmute that part in the scene. A mute edit ends solo. |
| Write a loop | Press SEQ. Turn ALGO to choose a part, then turn SELECT to a step. Press SEL to add a note or erase an existing one. |
| Trigger a fill | Press GLO, then press OCT− once. Listen for toms on beat four. Press OCT− again before the fill starts to cancel it. |
| Build a song | Press EDIT. Turn SELECT to choose a cue. Set the scene with K1, bars with K2, transpose with K3 and cue count with K4. Turn PRESET to choose an action, then press SEL to apply it. |

[Hands-on workflow review](docs/UX.md)

### Make a chord fall

1. Save any edits first. Press **SAVE**, turn **K1** to Factory and **K2** to A. Press **SEL** once to review and again to load.
2. On Home, turn **ALGO** to guitar. Set **K2** (Glide) to zero. Play two notes together and let them ring.
3. Raise **K2** to 85 and play the same notes again. Listen for the pitch to sink after the attack. Strike the notes again to start back in tune.
4. Raise **K3** (Bloom) and release the keys. Listen to the space the chord leaves behind. [More listening experiments](docs/AUDIO.md).

The four factory songs and 32 demos have individual mixes balanced against the MBV-1 showcase. Use GLO to adjust part levels and rack mix, or LFO K4 for drum ambience. To hear the new mix of a song you saved previously, load a fresh factory or demo copy. Save it to a spare slot to keep your earlier edits.

| Play drums | Write the band | Count in | Overdub |
|:---:|:---:|:---:|:---:|
| ![Pads](docs/screens/pads.png) | ![Six parts](docs/screens/sequence.png) | ![Count](docs/screens/count.png) | ![Take](docs/screens/record.png) |
| LFO | SEQ | REC from stop | REC while playing |

### Read the lights

The active page lights brightly. Available buttons glow even when the screen shows only a few shortcuts. PLAY is green during playback and red with REC. SEL lights brightly for confirmations, a take you can undo, or a selected launch you can cancel.

* **SEQ:** The 16 white keys show the current bar of the selected part or drum lane. Dim lights mark events. The bright light follows the edit cursor when stopped and the playhead when running. If playback is on a different bar, the bright OCT button points toward it. Turn SELECT to move and press SEL to edit.
* **Drums:** The keys flash with actual hits. On Tune, Shell and Channel the selected pad also glows softly.
* **ARP:** Held keys glow, and the current note lights brightly.

### Record your first drum loop

1. **Start empty.** Save your work first: Blank replaces unsaved edits. Stop playback, press **SAVE**, turn **K1** to Blank and **K2** to A. Press **SEL** to review, then press **SEL** again.
2. **Find the drums.** Press **LFO**. Play the first two white keys: kick, then snare. Turn **PRESET** to try another kit.
3. **Record one bar.** Press **REC** and wait four clicks. Play kick on beats 1 and 3, snare on 2 and 4. The take closes after one pass and the loop keeps playing. If playback is already running, recording starts on the next bar.
4. **Listen back.** Press **SEL** while Undo is shown to discard the take. Turning a knob, changing pages or starting another take dismisses Undo. During a take, **REC** finishes early and **PLAY** stops.
5. **Keep it.** Stop playback. Press **SAVE**, turn **K1** to Save, then turn **K2** to a spare slot. Press **SEL**, check the slot letter and press **SEL** again to write. Press **HOME** instead to cancel.

### Panic

**If a sound runs away, press both OCT buttons together** (Escape in the player). This stops playback, releases voices, clears the rack and sets the USB input to zero. Turn MASTER down before reconnecting a host.

<details>
<summary>Check playback load and dropped audio on the FM-1</summary>

Start with MASTER low. Press GLO twice, note `drops`, then press PLAY and watch for 30 seconds. `DSP %` is the smoothed render load; `peak %` is its highest value since boot. `drops` counts missed audio buffer handoffs since boot. A rising count means playback actually missed deadlines. The red `DSP` indicator stays visible for two seconds after any block uses over 90% of its time; `LIM` means output limiting. The simulator shows dashes for hardware-only readings.

The device renders one 256-frame block ahead (5.8 ms additional latency). The guard starts at `full` (14 pitched voices). Sustained load or a late block can switch to `light` (9 voices, fewer reverse and chorus taps), then `lean` (6 voices and shorter percussion tails), then `dry` (4 voices and rack bypass). `ECO` identifies either reduced-effects mode. Stop, release the keys and set USB input to zero to allow recovery after about three quiet seconds. Track settings and saved boards are not rewritten.

</details>

### Record notes and arpeggios

REC writes events, not audio. Notes snap to the nearest sixteenth, including swing. Holding a key sets its gate. Each pitched step stores one note or chord root; the most recent note on that step wins. Each drum lane has independent hits. Existing events on other steps remain. The first recorded event unmutes that part. The scene loop uses its own mutes and original key, without song-cue mutes or transposition.

**Play an arpeggio.** Press ARP and hold several panel keys. It works while stopped. K1 chooses up/down/bounce/outside-in, K2 sets the division from quarter to 32nd including triplets, K3 note length, K4 octave range. SELECT adjusts tempo. With REC and PLAY running, pulses write into the current sixteenth-note cells. Press ARP again to leave. **To hold a song section**, press ARP then SEL. Return to Band and press SEL to advance on the bar. Arpeggiator settings are live, not stored in tapes.

## Listen first

Power on the [browser player](https://krachmaninoff.github.io/MBV-1/) and scroll below the keys. **Listen** auditions one item. **Play all** plays the selected bank once, starting at your selection. **Stop** returns to the working session. The three banks are 32 songs, 256 dry patch auditions and 36 kits playing the same four-bar groove. The listening room pauses the main instrument and runs a separate copy of the synth.

**To edit a demo on the FM-1 or in the player:** press SAVE, set K1 to Demo and turn SELECT to choose a song. SEL twice replaces unsaved edits and starts the arrangement, on the next bar if playing. Each demo runs 12 bars, with eight editable scenes and looping off. To open it again after power-off, stop and save it to a slot. [Full demo index](docs/SOUNDS.md#32-original-demos).

[![The listening room playing Still Tides](docs/listening.png)](docs/listening.png)

[Startup](docs/player.png) · [Phone layout](docs/phone.png) · [Page overview](docs/pages.png)

## First take

Open the locally built `build/MBV-1.html` in Edge or Chrome and choose **Power on**. Start at low volume. Four shell hits cut between exposures, then the crash brings up the title. The artwork keeps moving behind the lettering. Play or turn anything to skip. For a still background, press GLO twice and set K2 to Still, then save. Space runs the band. Drag or scroll dials and play the printed letter keys. On the hardware use PLAY, ALGO for part and PRESET for sound. The screen and synth run the same C sources in both builds.

Switch **Live labels** on to see the assignments directly beneath the controls. The sidebar lists the values and shortcuts. Use **1–0** for the ten panel buttons in order, **Space** for PLAY, **R** for REC, **−/+** for OCT and **Escape** for panic. The letters printed on the keyboard play the selected part.

[![Live labels on the web panel and mixer help on the display](docs/live-labels.png)](docs/live-labels.png)

1. On a pitched part press **ENV twice**, turn SELECT to Slowdive and try PRESET 5 and 6. Turning a family or variant edits the selected part. **SEL** also copies a board and macros into this scene. On voices 5–8 it sets the global room, pulse rate/depth, echo division and feedback as well. **ENV a third time** opens guitar / bass / pad / drone / noise / lead. Turn SELECT for type and PRESET for sound. HOME returns to the band. All **256 patches** are available through normal PRESET browsing.
2. Press **FX**. Select Reverse, raise K1 wet, and move it through Fuzz with K2. Listen to the difference on a short note. **PRESET replaces the selected pedal.** Turn fully right for Mist, back one for Prism or two for Abyss. FX again exposes tremolo rate and depth, tape time and feedback. Try rate 4 for two pulses per beat.
3. From Home press **HOME** for Live. Turn SELECT to pick a scene A–H and return the action to Launch. Press SEL to queue the scene for the next bar or cancel that launch. Turn PRESET to choose Mute, Fill, Copy, Paste, Latch or Voicing, then press SEL to apply. ALGO picks the part to mute or play. Copy includes the current scene's local board. To return to the arrangement, **press EDIT**, **turn SELECT** to a cue, then **press SEL**.

### Write a song

**Make a second ending.** Start with a 16-step bass line. On the six-row SEQ screen use ALGO to select bass, PRESET to choose Double, then SEL. The line repeats across 32 steps and the editor shows the copy. Turn SELECT to a note in the second bar. Adjust K1 for pitch or K2 for gate. The change is immediate; pressing SEL in Toggle mode would erase the note.

**Grid actions:** PRESET chooses Toggle, Double, Undo, Locks or Mute. SEL applies the action. Double works on parts of 1–32 steps. All 16 drum lanes, rolls and probabilities copy together; scene-wide macro motion stays in place. If prompted, press SEL again to replace hidden events beyond a shortened loop. Undo restores one edit, including a pattern replacement. Switching views keeps undo; leaving SEQ clears it.

* **SAVE** opens the song library. K1 chooses Save, Load, Factory, Blank or Demo. K2, SELECT or PRESET picks the slot or demo. SEL twice confirms; HOME cancels. Load, Factory and Demo can switch on the next bar; SEL cancels a queued switch. Stop before saving or making a blank project. The last saved or loaded slot becomes the startup song. After a live load, press PLAY to stop before powering off. Factory and Demo only become startup songs if saved. With no preference the instrument tries A, then Factory A. Browser slots use local storage for this origin.
* **SEQ**: each part loops 1–64 sixteenths. OCT changes bar. K1 note, K2 gate, K3 part length, K4 global swing. On an empty pitched step, set K1/K2 and press SEL to write. Chords plays a four-note voicing per trigger. Press SEQ for detail.
* **Drums**: LFO opens pads. Black keys play softer hits. K1 or PRESET chooses one of 36 kits, K2 gain, K3 length, K4 reverb mix. GLO K2 sends drums through the pedals separately. In drum detail, PRESET picks the lane, SELECT the step and K2 the strength. K1 stages a replacement beat. Press SEQ to replace drums and drum locks or SEL to cancel. Beats 1–128 are 32 grooves with four treatments each: core, dub cut, sticks, blown-out fills. 129–192 add 32 grooves with cut and roll variations. 193–200 are industrial rhythms.
* **Locks**: choose a drum lane in detail, press SEQ for the overview, turn PRESET to Locks, then press SEL. SELECT picks a step. K1 rolls 1–4, K2 probability 25–100%, K3 chooses a macro, K4 locks it for this step (1–63, zero releases). One drum lane and one macro per step. Drum locks follow the drum loop; macro locks repeat every 64 steps. Press SEL again to exit.
* **EDIT** browses cues. NOW is playing, PICK is the cursor, NEXT is queued. SELECT picks without triggering; OCT moves eight cues. During playback SEL queues the pick for the next bar. Press SEL on the same pick to cancel, or choose another and press SEL to replace it. Stopped, SEL readies a cue and PLAY starts the pick. Stop clears the queue.
* **EDIT again** switches between the cue strip and the scenes view. Both allow edits: K1 scene, K2 bars (0 holds), K3 transpose ±12, K4 cue count. PRESET chooses Queue, Duplicate, Delete, Mute, Voicing, Fill once or Hold. SEL applies. Delete needs a second SEL within three seconds. Mute affects the ALGO part for that cue; Voicing changes the referenced scene. Changes to the playing cue take effect on a bar boundary. Stop to remove the active cue. ARP then SEL holds, SEL on Home advances at the next bar.
* **GLO**: ALGO selects a part. K1 controls its gain, K2 its FX send, K3 the USB return and K4 the overall rack mix. SEL mutes. GLO again: boot (1 audible, 2 silent, 3 short, 4 skip), reduced motion, colour stock, loop song. Save the project to retain its settings. **LFO twice** opens the full-screen film, SELECT changes colour. Macros on band/live/film: Haze, Glide, Bloom, Burn.

### Shape a sound

**Pitched tracks:** ENV opens attack, release, tone and gain. Turn SELECT forward one detent for colour, air, drift and edge. Each starts at 50 (the patch as designed). Drift scales the pitch movement from Glide. These four offsets follow the scene and track when copying scenes and switching presets. The 32 engines include picked strings, bowed strings, breath-driven reeds, ring modulation, octave fuzz, octave swells and bounded phase feedback. Try Pale Saints → foxglove, Spacemen 3 → slow orbit and Boris → earth wire.

**Glide:** a strike bends downward from the played note. It settles without a repeating pitch wobble. K2 sets the depth; the bass track stays anchored. Re-strike to start at pitch again.

**Drums:** press ENV and choose the lane with K1 on Tune. Press ENV again or turn SELECT to change pages. Playing a pad auditions it without moving the edit cursor. Settings apply to subsequent hits across the project; the kit itself changes per scene. Try Oxford for a roomy backbeat, Brushwork for softer attacks, Jungle for short breaks, Dub cellar for low kicks or Cold steel for metallic hits.

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| Tune | Lane | Pitch | Decay | Whole kit gain |
| Shell | Model | Wire noise | Attack snap | Saturation |
| Channel | Pad gain | Brightness | Pan (50 centre) | FX send (50 follows GLO; 0 dry, 100 fully routed) |
| Reverb (all pads) | Plate / Hall | Decay | Tone | Mix (same as LFO K4) |

**Try the showcase sound:** select Oxford, then press ENV four times. Choose Hall, decay 53, tone 52 and mix 45. Plate builds faster and sounds brighter. For a long tail, try decay 88. Mix controls the stereo return independently of decay.

Model 0 follows the kit. Override just the snare or build a hybrid kit: 1 skin, 2 felt, 3 chopped, 4 metallic, 5 dub, 6 crushed, 7 spring, 8 room. v2–v5 projects start with the reverb mix at zero; v6 and v7 retain their mix. Saving writes v8. Use a spare slot to keep a copy readable by older firmware.

### Wire a board

**Which instruments go through FX?** One six-pedal board processes the parts you send to it. Press **GLO**, choose a row with **ALGO** and turn **K2**. Zero keeps that part dry; 100 sends it fully to the board. The starting sends are 100 for lead, chords, guitar and drone, 12 for bass and zero for drums. Drum pad offsets can still feed the board (shown as “pads”). The separate drum reverb stays independent. USB audio also feeds the board when enabled.

**Guitar only:** choose guitar on Home or Mixer with ALGO. Press **FX**, turn **ALGO** fully right to *guitar only* and press **SEL**. The other parts keep playing dry. To restore the previous sends and pad offsets, turn **ALGO** fully right to *restore sends*, then press **SEL**. This works even after saving and rebooting. Restoring replaces any send edits made since the shortcut. To hear just the guitar, use [mixer solo](#hear-the-guitar-by-itself).

**Six slots, any combination.** Press FX. SELECT picks a slot. PRESET chooses Reverse, Fuzz, Chorus, Tremolo, Tape, 40, 42, 45, 46, 47, 49, Soft Focus, Strings, Abyss, Prism or Mist. Each slot has its own effect, wet level, bypass and history. Swapping the type fades and clears just that pedal. Moving a pedal carries its sound and tail with it.

**Prism** adds a fifth above and an octave below the rhythmic echo. Try 30% wet, then press FX again. Turn K3 for time and K4 for feedback. **Mist** builds a granular stereo cloud. Try 35% wet behind Fuzz, then press HOME. Turn K1 (Haze) for drift and K3 (Bloom) for longer, denser grains. Demos 13 and 17 use these effects. Save to a spare slot if returning to older firmware; older builds cannot load the new effect IDs.

**Six Soft Focus pedals:** select slot 1, turn PRESET fully right and back four steps, then set K1 to 36. Turn **ALGO** to *Copy right* and press **SEL five times**. Each press replaces the next slot with a copy and moves selection there. Press OCT+ three times from serial for two parallel chains of three. Try a short chord, leave a gap, then switch to mono. Six 100% wet reverbs can take seconds to build up.

K1 wet, K2 move, K3 reverse rise, K4 master FX mix. OCT changes the split. ALGO chooses the action for SEL: Bypass, Copy right, Scene / shared, Reset or the one-part shortcut. Scene / shared gives the scene its own pedal settings or rejoins the shared board. Reset requires SEL twice and restores stock types and order, clears bypass and split, and retains wet levels. FX again edits global pulse and tape; PRESET here changes the selected custom room or the stock Bloom program. Sends, timing and rack mix apply across scenes.

USB/TRS MIDI channels 1–5 play the pitched tracks, 10 the drum kit from note 36, other channels follow selection. CC16–19 control macros, CC64 holds the arrangement, CC65 advances, FA/FC start and stop. USB return is host audio, enabled with GLO K3. Disable host monitoring of the returned signal before raising it. The browser build uses simulated ports. External MIDI clock, individual drum nudges, deep undo and a project librarian are outstanding.

## Build and verification

Clone recursively, or run `git submodule update --init --recursive`. Windows x64: use uv, Python 3.14 and a short NTFS path. Set `MBV_CACHE` to the directory containing the [FriBiDi archive](https://repo.msys2.org/mingw/ucrt64/mingw-w64-ucrt-x86_64-fribidi-1.0.18-1-any.pkg.tar.zst) and, for the device, [open Pi32v2 LLVM zip](https://github.com/jvitkauskas/pi32v2-llvm/releases/download/pi32v2-23.1.8-4/pi32v2-llvm-23.1.8-4-windows-x64.zip). `build.py` checks the archive hashes. Set `AC79_SDK` to the AC79NN SDK V1.2.1 checkout (`d179b4484759423312073f5fbb232501aa491047`) with `cpu/wl82/tools/{uboot.boot,cfg_tool.bin,cfg/eq_cfg_hw.bin}`. Linux uses native cc, FriBiDi and `FM1B_OPEN_TC` pointing at the open compiler's `bin`.

```powershell
uv run --no-project --python 3.14 --with ziglang==0.14.1 --with pillow==13.0.0 python build.py web
uv run --no-project --python 3.14 --with pillow==13.0.0 python tests/run.py
uv run --no-project --python 3.14 python tests/tails.py
uv run --no-project --python 3.14 python tests/cymbals.py
uv run --no-project --python 3.14 --with ziglang==0.14.1 python -m ziglang cc -O2 -g0 -ffp-contract=off -std=c99 -DPLAT_HOST -Ibase/include -Iapp -Iapp/build/gen tests/render_cost.c -o build/render-cost.exe
./build/render-cost.exe
./build/render-cost.exe --catalog
uv run --no-project --python 3.14 --with pillow==13.0.0 python tests/layout.py
uv run --no-project --python 3.14 --with pillow==13.0.0 python tests/help.py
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

See the [release checklist](docs/RELEASE.md) for hardware test results by version.

## License

MBV-1 © 2026 krachmaninoff. The firmware is licensed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`). See [third-party notices](THIRD_PARTY.md) for individual component and artwork terms.
