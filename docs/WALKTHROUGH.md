# MBV-1 / First Light — video guide

[![MBV-1: the shoegaze groovebox](walkthrough.jpg)](https://krachmaninoff.github.io/MBV-1/first-light.mp4)

**[Ride — Leave Them All Behind · 0:58](https://krachmaninoff.github.io/MBV-1/first-light.mp4)** · [Control sheet](MBV-1.pdf) · [All 32 demos](SOUNDS.md#first-light--32-original-demos) · [Screen gallery](contact.png)

| Add a snare roll | Hold a chord | Cue the next scene |
|:---:|:---:|:---:|
| ![Step locks](screens/locks.png) | ![Arpeggiator](screens/arp.png) | ![Live scene launch](screens/live.png) |
| LFO · SEQ · SEL · white key | ARP · hold keys | HOME on Band · white 1–8 |

The 5:04 walkthrough uses the FM-1 simulator's screen and stereo output, with control cues, embedded chapters and a waveform for each take. The USB example feeds a separate MBV-1 guitar performance into the simulator's USB return. The MIDI example sends controller messages to the simulated board.

## YouTube upload notes

**Title:** MBV-1 • A shoegaze groovebox for the M-VAVE FM-1 | Full demo

**Description:** Go from a pulsing organ and a washed-out picked guitar to a programmed break and a complete backing track. Hear what changes when reverse reverb moves behind fuzz, then split the board into two parallel paths. MBV-1 by krachmaninoff includes 32 editable demo arrangements, 256 patches, 36 drum kits and 200 beats. This walkthrough was captured from the firmware simulator. Headphones recommended for the stereo comparisons.

```text
00:00 First Light — power on, haze and glide
00:16 The demo tapes — choose one of 32 songs
00:32 The organ — tremolo depth and pulse rate
00:48 Soft Focus, Lush Strings and Bloom 49
01:04 Pick & wire — offset guitar and wound bass
01:20 Air & dust — pads, drones, noise and leads
01:36 Break dust — drum steps, swing and industrial beats
01:52 Hands on — rolls, probability and macro locks
02:08 The snare — tune, shell, pan and effects send
02:24 Before fuzz — dry, wet, reorder and bypass
02:40 Two paths — scene-local boards and parallel routing
02:56 Live take — scene launch, fills, mutes and chords
03:12 Arpeggios — bounce, triplets, gate and octaves
03:28 Overdub — record and edit pitched steps
03:44 Write a song — duplicate, transpose, hold and advance
04:00 Hands free — MIDI foot and macro controls
04:16 USB return — run audio through the rack
04:32 Take it home — mixer, film stock, loop and save
04:48 Afterimage — full-screen visuals and feedback tail
```

## Render locally

For the 58-second Ride showcase, build the web simulator, put the supplied “Leave Them All Behind” MIDI in `midi-classics/`, then run `uv run --no-project --python 3.14 --with pillow==13.0.0 --with mido==1.3.3 python tools/hub_showcase.py`. The video and contact sheet go to `build/showcase/`. One continuous MIDI performance drives MBV-1's stereo output. Separate panel captures demonstrate recording, sequencing and arrangement without adding sounds to that track. Pages serves the reviewed copy in `docs/first-light.mp4`.

After the public web build and simulator tests in the [README](../README.md), run `uv run --no-project --python 3.14 --with pillow==13.0.0 python tools/walkthrough.py`. Requires ffmpeg with libx264 and ffprobe. The 1080p master, `MBV-1.srt`, `chapters.txt`, each intermediate clip and `review.jpg` are in `build/walkthrough/`. The large master is local; the thumbnail is `docs/walkthrough.jpg`. To resume and redo particular chapters, append e.g. `--resume 2 10`. For a new firmware build, render all chapters. The public media scripts always run the standard host.

### Local classics cut · 6:40

`uv run --no-project --python 3.14 --with pillow==13.0.0 --with mido==1.3.3 python tools/walkthrough.py --classics` adds two 16-second excerpts per arrangement from the local `midi-classics/` folder. This cut, its chapter text and captions are in `build/private/walkthrough/`. The control diagram highlights the buttons and encoders used during each shot. The simulator queues simultaneous MIDI events at the same tick, applies source tempo and adjusts channel levels. The MIDI indicator means the external performance is driving the synth. No extra sequencer backing plays.

| Time | Arrangement | MBV-1 treatment |
|---|---|---|
| 00:48 | Ride — Leave Them All Behind | Leave Organ, Chrome Four, Oxford kit and a modest Bloom 45 return |
| 01:36 | Slowdive — Alison | Neck Velvet, Lush Strings, Flat Neck, quieter Satin drums and Focus |
| 03:44 | My Bloody Valentine — Soon | Glide EQ, Glide Bar, Only Air, P Bass, Baggy drums and Bloom 49 |
