# MBV-1 · hands-on workflow review

**Hold HOME** for a map of the current page. While holding it, turn SELECT either way to cycle through the current action and three tips. Release HOME to edit. In the browser, hold 7 and use the left and right arrows. Tap HOME from an editor to get back to the band. Tap it on Home to enter Live. Keys play music everywhere.

The home artwork, chord change and cue position take priority. Each editor keeps its shortcut legend in the bottom 42 pixels, below the K1–4 row. Cyan button names sit on uniform dark keycaps. Unboxed labels identify knobs. Hold HOME to see the complete layout:

| FX | SEL | ENV | LFO | EDIT | GLO |
|:---:|:---:|:---:|:---:|:---:|:---:|
| HOME | SAVE | ARP | SEQ | PLAY | REC |

During a take the transport and undo prompts take priority. During a staged beat replacement, follow SEL to cancel or SEQ to apply. Available buttons glow even when the screen only names the most useful shortcuts. The active page, transport and confirmations shine brighter.

## Try it with Factory A

| Pick a part | Hear the guitar alone | Write the part |
|:---:|:---:|:---:|
| ![Home](screens/band.png) | ![Mixer](screens/mixer.png) | ![Grid](screens/sequence.png) |
| ALGO · PRESET | GLO · OCT+ | SEQ · SELECT · SEL |

1. **Find a sound.** Turn ALGO to guitar and PRESET to audition sounds. For a shorter list press ENV then OCT+. SELECT chooses the instrument type and PRESET chooses its sound. SEL accepts. From the first ENV page OCT− opens the band families. The repeated ENV route still works.
2. **Hear it alone.** PLAY, then GLO. Each row shows the stored level, a live meter and the part state. Press OCT+ to solo, turn ALGO to hear another part, press OCT+ again to return. Solo overrides scene and cue mutes for monitoring. Existing shared reverb tails ring out. Solo follows the selected part and clears on a project change or panic. It isn't saved. SEL changes the selected scene mute and ends solo. A CUE mute comes from the arrangement; change it on EDIT.
3. **Write a variation.** Press SEQ. Turn SELECT to the step. The SEL label shows what a press would do. Turn K1 or K2 on an existing note to change it in place. PRESET opens an action list. Choose Double and press SEL. Edit the new bar, then PRESET → Undo → SEL to restore one edit. OCT changes bars. SEQ again switches views. The white lights show steps but still play notes.
4. **Build a break.** LFO → SEQ opens drum detail. PRESET selects a lane, SELECT picks a step, SEL adds or erases. K1 stages an entire beat; SEQ replaces all drum lanes and their locks, SEL cancels. To add a roll, choose the lane first, tap SEQ for the grid and choose PRESET → Locks → SEL. K1 rolls, K2 odds, K3 macro, K4 depth. SEL exits. On LFO → ENV, OCT+ jumps straight to drum reverb, OCT− back to Tune.
5. **Record.** From stop, REC counts four beats. During playback it waits for the next bar. Play one pass or finish early with REC. SEL cancels or undoes while shown. PLAY stops. Save any edits before changing projects.
6. **Arrange.** EDIT shows cue numbers, scene letters and bar counts. SELECT picks a cue; OCT jumps eight. The top row separates the playing cue, pick and queued cue. Turn K1–4 directly to set scene, bars (zero holds), transpose and cue count. EDIT again shows the scene choices and cue mutes. PRESET → Duplicate → SEL copies your pick. Delete needs a second SEL. PRESET → Mute applies to the ALGO part on that cue. Turn SELECT to return to Queue. SEL launches on the next bar; press again to cancel.
7. **Play live.** On Home press HOME. SELECT chooses a scene and SEL launches it. On Live or Mixer press OCT− to queue a single four-step fill at the next complete final beat; press again to cancel. For repeated fills use Live → PRESET → Repeat fill → SEL. For a one-shot from Song use PRESET → Fill once → SEL. To return to the arrangement press EDIT, select a cue and press SEL with Queue selected.
8. **Keep the take.** Stop, press SAVE, choose Save with K1 and the slot with K2. Check the destination and press SEL twice. HOME exits. Factory, Demo and Load replace unsaved changes. Save new effects in a spare slot if you need backward compatibility.

## Route one part or several

| GLO · select a row | FX · edit the pedals | FX again · adjust timing |
|:---:|:---:|:---:|
| ![Level and send](screens/mixer.png) | ![Board](screens/pedals.png) | ![Timing](screens/space.png) |

Press **FX**. Turn **SELECT** to pick a pedal and **PRESET** to change its effect. **K1** sets the amount. **SEL** turns it on or off. Turning SELECT, PRESET or a pedal knob returns SEL to this job after an action. **ALGO** opens the optional actions.

The rack shows the routed parts on the left, the effect in the middle and the split on the right. **GLO** opens the mixer. **ALGO** selects a part, K1 sets volume and K2 sends that part to the six pedals. K4 blends the whole board. USB input has its own level on GLO K3. Existing tails ring out when you change routing.

Try **guitar only**: choose guitar in the mixer, press FX, turn ALGO all the way right and press SEL. Keep playing the band. Only guitar goes into the rack from the six parts. SELECT a slot, PRESET an effect and raise K1 wet. If SEL says “turn on”, press it. Turn ALGO fully right again and press SEL to recover the previous part sends and pad offsets. Restoring replaces interim send edits. Save in a spare slot; v8 stores both the live routing and the restore snapshot.

## Review on the FM-1

| Previous friction | Design decision | Task to try |
|---|---|---|
| Home gave the knobs and buttons equal emphasis. | Keep the song and chord pair above the macro dials. Group the six most useful routes in two separate rows below. | Pick a sound, change level and find Live without a manual. |
| Isolating one instrument required five mute edits. | Use a temporary solo, named mixer rows and explicit scene/cue mute states. | Solo a muted part, move between parts, restore, then compare the old mute pattern. |
| SEL was ambiguous on occupied steps. | Label Add or Erase; distinguish edit step from playback. | Change a gate while playing without deleting the event. |
| The cue strip showed four values that couldn't be edited. | Give both views the same K1–4 edits. Keep actions next to the cursor and confirm deletion. | Build a two-cue ending, queue, cancel and repeat. |
| A fill was a latched command inside a list. | Add a one-shot shortcut and state feedback. Keep the repeating mode. | Cue once before and once during beat four and check where the fill lands. |
| Secondary actions were easy to forget. | Show physical button labels, short action lists and hold-for-help. | Check maps in sunlight and confirm no surprise edits on release. |
