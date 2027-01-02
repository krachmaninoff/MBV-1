# MBV-1 / maker handoff

**Candidate:** `v1.1.0` · **product:** `FM-1_917300` · **maker:** `krachmaninoff`. The version and SHA-256 in `release.json` identify the package. `app/app.h` sets the visible version. The build uses the declared prefix plus `00`.

## 1.1.0 test evidence

The maker confirmed the FM-1 tests for v1.1.0 (SHA-256 `3557f51273adac7e90f1d24325084649ded41ca0b1bff8904790873f67dc07cf`): installation from stock V15 and from custom firmware, return to another firmware and project reload after a cold boot. The simulator also checked the panel map and tip navigation across 28 states. The maker confirmed distribution review and authorized publication of this release.

## 1.0.5 test evidence

The maker confirmed all five checks for the v1.0.5 firmware (SHA-256 `eab707fece92f9d4e694ab33fbdb02ef82561e3ef54a0359c8db89b7556e12f3`). Installation on the FM-1 passed from stock V15 and from custom firmware. The device returned to another firmware successfully. A saved project reloaded after a cold boot with its FX routing intact. The maker also confirmed distribution review, including the startup percussion, drum samples, effects, supplied MIDI uses, updated showcase and packaging components.

See the [hands-on review](UX.md) for additional listening and usability checks.

## 1.0.4 test evidence

* The maker approved the brighter guide lights and smoother startup. The simulator verified the blank initial splash, settled title, sequencer cursor, bar arrows, drum lanes, ARP lights, recording and save confirmation. The physical keyboard simulation retained musical input across the editors.
* The local device build passed memory and offline M-Flasher checks. The application uses 574,084 of 581,564 bytes and retains `FM-1_917300`. The PDF and README share the same six-effect 3 + 3 rack capture.
* The maker confirmed all five checks for the final v1.0.4 package. Installation on the FM-1 passed from stock V15 and from custom firmware. Another firmware installed successfully afterwards, and a saved project reloaded after a cold boot. The maker also confirmed distribution review.

## 1.0.3 test evidence

The maker confirmed all five checks for the v1.0.3 package identified by `release.json`. On a physical FM-1, installation from stock V15 and from custom firmware passed, another firmware installed successfully afterwards, and a saved project reloaded after a cold boot. The maker also confirmed the distribution review.

### Retest procedure

Back up existing projects. Test Factory A and a 3 + 3 Soft Focus stack at low master level with sustained chords while watching GLO twice for drops and guard state. Check mono, key attack, the falling tail, bypass, swapping a pedal, moving a ringing pedal and panic. Play repeated eighths and sixteenths on the hats, ride and crash. Compare LFO K4 at zero and above 50 with GLO K2 at zero. Check that playing in SEQ leaves the edit cursor and events intact outside REC.

Load a v4 project and verify the reverb mix starts at zero. On LFO → ENV ×4 set Hall, decay, tone and mix. Set a custom part send, then try guitar only. Save as v8 in a spare slot, cold boot and verify all four controls, pedal order, type, wet levels and Restore sends. Record separate results for installation from stock V15, installation from custom firmware, return to another firmware and save/reboot. Review the [audio changes](AUDIO.md), Hub sound declaration, CC0 drum sources, supplied MIDI uses, effects and packaging inputs in the [notices](../THIRD_PARTY.md) before signing off on distribution.

## 1.0.2 test evidence

The maker confirmed all four hardware checks on the final v1.0.2 package with the revised Home chord spacing. On a physical M-VAVE FM-1, installation from stock V15 and from custom firmware both passed, another firmware installed successfully afterwards, and a saved song reloaded and played after a full power cycle. Distribution review was also confirmed.

## 1.0.1 test evidence

The maker confirmed that MBV-1 v1.0.1 ran on a physical M-VAVE FM-1 after installation from stock V15 and from custom firmware. The maker also successfully installed another firmware from v1.0.1 and confirmed the distribution review.

Pending: save a distinctive pattern to slot A on v1.0.1, turn the FM-1 fully off and back on, and verify that the saved pattern plays correctly.

If the tag precedes the test results, the workflow runs rehearsal but holds the release. Update only the test evidence and switches on `main`, then rerun all jobs on the original tag. The release workflow checks that the code and candidate digest still match.

## 1.0.0 test evidence

* The maker reported that PLAY was clean on the FM-1 after the DSP changes in `0.2.1-dev`. This confirms the symptom retest on that unit. The 1.0 candidate also corrects the instrument browser's initial category when entering from a band sound.
* Windows built the public 1.0 candidate twice with matching SHA-256. M-Flasher's pinned offline parser and simulated plan checked the product, application, OTA loader, flash boundaries, repeat install and corrupt input. Browser tests exercised the listening room, playback, local storage and return to session. The stress and pitch tests exercise software, not flash hardware.
* On 2026-12-28 the Hub's catalogue had no exact or range match for the product among 624 listings and seven pending reservations. Recheck at submission. The compiled platform supports flash IDs `856014` and `B36014`; this does not assert physical test coverage of both.
* The maker confirmed FM-1 operation after the groovebox revision. The standard build now matches the previous MIDI-intro package byte for byte. `build/release/MBV-1-v1.0.0.fwsc` is the release copy of `app/build/mbv1.fwsc`.
* The maker confirmed installation on a physical M-VAVE FM-1 via M-Flasher from stock V15 and custom firmware, successful return to another firmware, and slot A save and reload after a cold boot. The switching tests included TALA, AMASS-20 and Radio To Drone.
* The maker reviewed distribution of the startup cues, effects, SDK inputs and MBV-1 showcase. See [the notices](../THIRD_PARTY.md).

## Assemble locally

Use the [README](../README.md) commands in order, from a recursive checkout. On Windows the compiler reads the same generated headers the device build rewrites; do not run the two compilers at once. Run the independent planner against a clean M-Flasher checkout at `018e3de02f7395f576a5b49f183102e045d09535`. Nothing in these commands talks to an FM-1.

```sh
node tests/package.mjs build/m-flasher
python tools/release.py check
python tools/release.py package
uv run --no-project --python 3.14 --with pillow==13.0.0 --with pymupdf==2.3 python tools/release.py pages
```

Use Python 3.12+ with Pillow for these checks. `package` compares the binary to the pinned hash and stages seven files plus local `SHA256SUMS`. The screens ZIP includes the native captures and help overlays. `pages` uses PyMuPDF to render previews from the three staged PDFs into `build/pages/manuals.html`, the Firmware Hub documentation link. Check the page and its downloads alongside the player before deployment. `tools/press.py --video` refreshes the gallery, guides, boot clip and alternate tour. The [MBV-1 showcase](WALKTHROUGH.md#render-locally) is a separate export. The share image is [release.jpg](release.jpg).

## First public history and tag

1. The first release is a single parentless commit on `main`. Verify the preview build against `release.json`. Check `git submodule status --recursive` and confirm `git ls-files -- '*.mid' '*.midi' 'midi-classics/*' 'build/*'` is empty.
2. Select **GitHub Actions** under Settings → Pages. Run **Player and Firmware Hub media** on public `main`. Check the player, PDF and 58-second video using the URLs in `fmhub.json`.
3. Use the actual hardware evidence for [The Firmware Hub](https://thefirmwarehub.com/submit/). When assigned, add the MBV-1 ownership code as `verify` in `fmhub.json`. Keep the test record in this file and the matching approvals in `release.json`.
4. Tag the tested root `v1.0.0` only after review. From that commit, `python tools/release.py approved --review-main` checks the current `origin/main` for the recorded approvals. Only the test record, approval switches and the addition of the ownership code may differ. The tagged firmware digest must match the candidate.
5. The release workflow runs rehearsal, reserves a draft, calls `zvenson/fm1-build@v1` and checks the draft with SHA-256 and GitHub attestations. Inspect the draft before publishing. The Hub needs a public release with a `.fwsc` attached to complete listing.

Workflow files can be reviewed and validated locally; a successful GitHub-hosted run, publication and Hub acknowledgement require the actual remote.
