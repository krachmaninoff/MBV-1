// SPDX-License-Identifier: GPL-3.0-only
// Page zero is the live SEL readout. Each other card has a title and two
// deliberately broken lines. Store them together in flash, not in the tape.
#define TIP(title,a,b) title "\0" a "\0" b
enum { H_DRUM= PADS+1,H_LOCK,H_BEAT,H_TUNE,H_SHELL,H_CHANNEL,H_ROOM,H_SHAPE,H_TAKE,H_UNDO };
static const char *const tips[][HELP_CARDS-1]={
    [BAND]={TIP("PICK A SOUND","Turn ALGO for part,","PRESET for sound."),
            TIP("GLIDE","Raise K2. Strike again.","The pitch dips down."),
            TIP("GO LIVE","Tap HOME. Pick a scene","with SELECT. Tap SEL.")},
    [LIVE]={TIP("LAUNCH","Turn SELECT for scene.","Tap SEL to launch."),
            TIP("ONE FILL","Tap OCT- before beat 4.","Tap again to cancel."),
            TIP("BACK TO SONG","Tap EDIT. Pick a cue","with SELECT. Tap SEL.")},
    [GRID]={TIP("EDIT A NOTE","Pick a note with SELECT.","K1: pitch. K2: gate."),
            TIP("DOUBLE","Turn PRESET to Double.","Tap SEL. Edit the copy."),
            TIP("UNDO","Pick Undo with PRESET.","Tap SEL before leaving.")},
    [H_DRUM]={TIP("ADD A HIT","Pick an empty step with","SELECT. Tap SEL."),
              TIP("GHOST HIT","Pick a hit with SELECT.","Lower K2 to soften it."),
              TIP("ROLLS","On the six-row grid, pick","Locks with PRESET.")},
    [H_LOCK]={TIP("ROLL","Set K1 to 3 to play","three hits on one step."),
              TIP("CHANCE","Set K2 to 50. The hit","plays half the time."),
              TIP("MOTION","K3 picks the macro.","K4 sets it. Zero clears.")},
    [H_BEAT]={TIP("BROWSE","Turn K1 to pick a beat.","SEL keeps your pattern."),
              TIP("REPLACE","SEQ replaces all drum","lanes and drum locks."),
              TIP("UNDO","In grid, pick Undo with","PRESET. Tap SEL.")},
    [SONG]={TIP("QUEUE","While playing, pick a cue.","Tap SEL for next bar."),
            TIP("HOLD A CUE","Turn K2 to zero. Set a","bar count to continue."),
            TIP("CUE MUTE","ALGO picks the part.","PRESET: Mute. Tap SEL.")},
    [VOICE]={TIP("SOFTER ATTACK","Raise K1. Play again","for a slower swell."),
             TIP("SHAPE","Turn SELECT right.","Start all knobs at 50."),
             TIP("BROWSE","OCT- opens Sleeves.","OCT+ opens Sounds.")},
    [H_SHAPE]={TIP("RESET SHAPE","Set all four knobs to 50","for the original patch."),
               TIP("PITCH DRIFT","K3 changes how much","Glide bends this part."),
               TIP("ENVELOPE","Turn SELECT left for","attack and release.")},
    [H_TUNE]={TIP("PICK A PAD","Turn K1 to select.","Keys only play hits."),
              TIP("SHORT SNARE","Pick snare with K1.","Lower K3 for a tight hit."),
              TIP("DRUM ROOM","Tap OCT+ for reverb.","OCT- returns to Tune.")},
    [H_SHELL]={TIP("AUTO MODEL","Turn K1 to zero to use","the kit's own model."),
               TIP("CRACK","Raise K3 for more snap.","K4 adds grit."),
               TIP("CHANGE PAD","Tap OCT-. Pick with K1.","Tap ENV for Shell.")},
    [H_CHANNEL]={TIP("PAD SEND","K4 at 50 follows the kit.","Zero keeps this pad dry."),
                 TIP("CENTRE","Set K3 to 50 for equal","left and right levels."),
                 TIP("LEVEL","K1 sets this pad only.","Tune K4 sets the kit.")},
    [H_ROOM]={TIP("PLATE OR HALL","Turn K1. Plate starts","sooner than Hall."),
              TIP("LONG TAIL","Raise K2 for decay.","K4 blends the room."),
              TIP("DRUM ROOM","All pads share it, even","with FX mix at zero.")},
    [RACK]={TIP("SWAP PEDAL","Turn SELECT for slot,","PRESET for effect."),
            TIP("ONE PART","Turn ALGO fully right.","Tap SEL. Repeat to undo."),
            TIP("PARALLEL","From series, tap OCT+","3 times for two chains.")},
    [SPACE]={TIP("TREMOLO","Set K1 to 4 for two","pulses per beat."),
             TIP("ECHO","K3 sets repeat spacing.","K4 adds more repeats."),
             TIP("PRISM","K3 and K4 also set","Prism's time and regen.")},
    [MIX]={TIP("SOLO","Tap OCT+ to solo.","Tap again to restore."),
           TIP("SEND TO FX","ALGO picks the part.","Raise K2 to send it."),
           TIP("CUE MUTE","Tap EDIT. Pick Mute","with PRESET. Tap SEL.")},
    [SETUP]={TIP("BOOT","K1: 1 sound, 2 silent,","3 short, 4 skip."),
             TIP("DROPS","If drops rise, try fewer","active pedals."),
             TIP("LOOP","K4 at 1 repeats the song.","Zero plays it once.")},
    [ARCHIVE]={TIP("SAVE","Stop. K1: Save. K2: slot.","Check it. Tap SEL twice."),
               TIP("DEMO","K1: Demo. K2: song.","Save your edits first."),
               TIP("CANCEL","Tap HOME before the","second SEL to exit.")},
    [FILM]={TIP("COLOUR","Turn SELECT to change","the film palette."),
            TIP("SOUND","K1 to K4 still control","the scene macros."),
            TIP("STILL","Tap GLO twice. Turn","K2 to 1 to stop motion.")},
    [SLEEVES]={TIP("VOICE ONLY","Browse with PRESET.","Tap HOME to keep it."),
               TIP("FULL RIG","SEL also replaces this","scene's board and knobs."),
               TIP("EXTRA VOICES","Applying voices 5 to 8","changes global FX too.")},
    [CRATES]={TIP("BY TYPE","Turn SELECT for type,","PRESET for sound."),
              TIP("SLOW SWELL","Raise K3 for attack,","K4 for a longer tail."),
              TIP("ALL SOUNDS","On Home, turn PRESET","to browse all 256.")},
    [ARPEGGIO]={TIP("BOUNCE","Hold a chord. Turn K1","to Bounce. Try K4 at 2."),
                TIP("SHORT NOTES","Lower K3 for gaps","between the notes."),
                TIP("CAPTURE","Tap REC. Hold a chord","after the count.")},
    [PADS]={TIP("SOFT HITS","Black keys play softer","hits than white keys."),
            TIP("EDIT A PAD","Tap ENV. Turn K1 to","pick the pad to edit."),
            TIP("EDIT A BEAT","Tap SEQ. Turn PRESET","to choose a lane.")},
    [H_TAKE]={TIP("COUNT IN","From stop, wait four","clicks before playing."),
              TIP("FINISH","While writing, tap REC","to end the pass early."),
              TIP("UNDO TAKE","Tap SEL to cancel or","undo the last take.")},
    [H_UNDO]={TIP("UNDO TAKE","Tap SEL before turning","a knob or leaving."),
              TIP("KEEP TAKE","Stop. Tap SAVE. Pick","a slot. Tap SEL twice."),
              TIP("OVERDUB","Tap REC for a new pass","on the next bar.")}
};
#undef TIP
static const char *next_line(const char *s){while(*s)s++;return s+1;}
static const char *tip_card(void){
    int p=desk.page;
    if(deck.rec)p=H_TAKE;
    else if(deck.undo)p=H_UNDO;
    else if(p==GRID)p=desk.stagedBeat?H_BEAT:desk.lock?H_LOCK:deck.track==DRUMS?H_DRUM:GRID;
    else if(p==VOICE)p=deck.track==DRUMS?H_TUNE+desk.layer:desk.layer?H_SHAPE:VOICE;
    return tips[p][desk.tip-1];
}
