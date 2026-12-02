---
name: dog-animation
description: Create, fix or retime a dog (Pejsek) animation for the Hafakoci OLED firmware - generate it in Pixellab on the right character, review it, find the loop, clean it, convert to 1-bit XBM, wire it into src/room/pet_free.cpp and record it in assets/README.md. Use for any request about new/changed dog animations (walk, run, idle, sniff, turn, transitions...), "regenerate", "convert", "it stutters", "frames don't match", or adding a behaviour to the dog.
---

# Pejsek animation workflow

Hafakoci = ESP32-C3 + SH1107 128x128 1-bit OLED. Every dog animation is a Pixellab clip converted to a
1-bit XBM header in `src/sprites/dog/dog_*.h` (shared; a sprite used by only one game goes into `src/games/<game>/`) and played by the free-behaviour state machine in `src/room/pet_free.cpp` (scenes in `src/room/scenes.cpp`).
`assets/README.md` is the source of truth for what is on the device and where it came from - read it first.

## Hard rules (from the user)
- **Ask before spending Pixellab generations** (state what you will generate and the cost). Free work
  (downloads, previews, workbench drawing/edits, conversion) needs no approval. "regenerate X" / "go" = approval for that job.
- **Show before you convert**: colour GIF + contact sheet of the raw clip, your honest read of it, then wait.
- **Do not flash automatically**: build every finished change (`pio run -e supermini`); upload to the board only when
  the user asks (`pio run -e supermini -t upload` - plain `-t upload` also flashes `beeper_test`).
- New clips go to the review artifact for the user's rating before they are wired in.
- The user rejects: a different-looking dog at a transition, rotation without body movement ("magic turn"),
  rabbit-like running, missing face/eyebrow, body moving when only head/tail should, held frames that make a
  move look "glued", duplicate frames that make a loop stutter.

## Characters
| Use for | Character | Pixellab id | Direction |
|---|---|---|---|
| everything on two legs | **Pejsek v1** (64x64 canvas) | `6ce62cee-e11a-43e3-aa92-b89633a59d1d` | `west` |
| everything on four legs | **Pejsek 4legs v3** (92x92) | `1049cda2-661c-4e54-a038-66bad87a77dc` | `south` (= side view facing left) |

Rotation views (hosted, usable as pinned frames): `https://backblaze.pixellab.ai/file/pixellab-characters/<owner id>/<char>/rotations/<dir>.png` (`<owner id>` = `$PIXELLAB_OWNER`)
(v1: `west`, `south` = front, `east`; v3: `south` = four-legged base pose).
All sprites face left; the firmware mirrors them.

## Recipe
Scripts live in `.claude/skills/dog-animation/scripts/` (pure Pillow). Work in the scratchpad until accepted,
then put the clip under `assets/animations/<name>/` (`frames_raw/`, `frames_processed/`, `preview_1bit.gif`, `sheet_1bit.png`).

1. **Generate** (after approval): `animate_character(mode="v3", directions=[...], frame_count=8|12|16, keep_first_frame=...)`.
   - Loops that must close or poses that must match: pin `custom_start_frame_url` and/or `end_frame_url`
     (same canvas size as the character: 64 for v1, 92 for v3).
   - Cost: ~2 generations per 8-16 frame clip at these sizes; Pixellab runs one job at a time.
   - `wait_for_jobs` may move to the background - you get a notification; don't poll.
2. **Download**: `get_character` lists frame URLs; the uuid after `/animations/` is the **animation id**
   (not the group id). Newest animation is listed first (output is huge and gets truncated - the first group is enough).
   `python3 scripts/fetch_frames.py <char_id> <animation_id> <dir> <out_dir>`
3. **Review**: `python3 scripts/preview.py <frames_dir> <out_prefix> [frames] [ms] [cols]` -> Read the `_sheet.png`,
   describe what each frame range does, flaws, and ask.
4. **Loop / duplicates**: `python3 scripts/loop_check.py <frames_dir|header.h>`. v3 redraws every frame, so:
   wrap step must be in the inner step range; near-duplicate pairs (i, j) mean frames i..j-1 already form
   the cycle (drop the repeats); one-shot moves: trim static frames at the start/end and near-duplicate middles.
5. **Clean**: `python3 scripts/clean.py <raw_dir> <processed_dir> [--freeze BASE x0,y0,x1,y1]`
   (pink -> gray, black far-leg shading -> light gray; `--freeze` keeps frame BASE except the box, e.g. idle tail).
6. **Convert**: `python3 tools/sprites/pixellab_to_xbm.py <processed_dir> <PREFIX> src/sprites/dog/dog_<name>.h <frames> <ms>`
   then move the written `.gif` / `_sheet.png` out of the header folder into the asset folder. Read the 1-bit sheet - lit
   (white) = body; check the face survived.
7. **Check alignment**: `python3 scripts/header_check.py src/sprites/dog/dog_<name>.h` -> bottom pad should be 1-2
   (feet on the floor line); use the suggested center as `cx`.
8. **Wire into `src/room/pet_free.cpp`**: `#include "sprites/dog/dog_<name>.h"` (includes are paths from `src/`), add a `Mode` enum value (`src/room/pet_free.h`) and an `ANIMS[]` row
   (`src/room/pet_free.cpp`) **in the same order**:
   `{ bits, W, H, frames, ms, loops, first, rev, cx }` (`first`/`frames` select a sub-range of the sprite,
   `rev` plays it backwards - e.g. RISE = DROP reversed, HOLD = 1 frame looped).
   Hook it into `startBehaviour()` (upright stops), `pickActivity()` (four-legged session),
   or `nextAfter()` (what follows when it ends); at the walls an upright walk turns (TURN). Moving modes need a speed
   in `freeStep()`; positions are body-center based (`px` + `cx`), so different sprite widths line up.
9. `~/.platformio/penv/bin/pio run -e supermini`; flash (`pio run -e supermini -t upload`) only when the user asks.
10. **Record** the animation in `assets/README.md` (header, size/frames, frames used, character, animation name/id,
    direction, pinned frames, processing, firmware use) and verify the header regenerates byte-identically.

## Prompting lessons (Pixellab v3)
- Describe the motion concretely and say what must NOT move ("body and legs stay completely still, only...").
- Turns: pinning start=west and end=east gives a flat rotation; a human-like turn needs head-first wording and the
  front view as a middle target - generate it in two halves (west->south, south->east) and cut the held front frames.
- Runs: say "like a real dog / greyhound, body long and low, paws leave the ground, not a rabbit hop"; a
  plain "gallop" produced bunny bounding, "run" produced a trot.
- Seamless cycles: pin start and end to the same pose (e.g. the extended stride frame).
- Cross-character transitions (v1 upright <-> v3 four legs): start frame = v1 pose placed on a 92x92 canvas with
  feet on the v3 floor line (workbench `draw` with `--sources '{"south":"character:<v1>:west"}'` hosts it),
  end frame = v3 base rotation; play reversed for the opposite direction.
- Hosting your own images: base64 uploads get truncated - use the workbench (`pixelart_workbench draw/edit`),
  its output `.../pixel-tools/<id>/...png` URL works as a pinned frame or reference.
- `create_character` v3 with `reference_image_url` treats the reference as "south"; a side-view reference gives a
  character whose `south` is that side view (how v3 was made).
