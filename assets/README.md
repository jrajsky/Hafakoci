# Pejsek animation assets

Source frames for every animation that runs on the device, and where each one came from in Pixellab.
The 1-bit XBM headers the firmware uses live in `src/sprites/dog/dog_*.h`; they are generated from the frames here
with `tools/sprites/pixellab_to_xbm.py` (lit pixel = body, outline dark, union-bbox crop).

## Layout

```
assets/
  characters/                         base images of the Pixellab characters
    cat_v1_relaxed_rotations/         state "Relaxed idle 2" (arms down) - base posture; east + south-west are outline-only
    dog_v1_rotations/*.png            Pejsek v1 rotation views (64x64), west = walk/idle pose
    dog_4legs_v3_base.png             Pejsek 4legs v3 base view (92x92, "south" = side view facing left)
    dog_4legs_v3_source_frame.png     frame the v3 character was built from (v1 quad frame + hand-drawn eyebrow)
    stand_down_start_frame.png        v1 west pose placed on a 92x92 canvas (start frame of stand_down)
    dog_v1_bowl_chest.png             v1 west holding a bowl at the chest (start frame of the bowl clips)
  animations/<name>/
    frames_raw/        frames exactly as downloaded from Pixellab (w0.png = frame 0)   (deleted 2026-11-26 where `frames_processed` exists)
    frames_processed/  frames after cleanup (pink removed, dark leg shading lightened, compositing) - converted from these
    preview_1bit.gif   1-bit preview, white = lit pixel on the OLED
    sheet_1bit.png     1-bit contact sheet
```

All sprites face **left** (west); the firmware mirrors them when the dog walks right.

## Pixellab characters

| Character | Pixellab ID | Notes |
|---|---|---|
| **Pejsek v1** | `6ce62cee-e11a-43e3-aa92-b89633a59d1d` | Upright dog, 64x64, 8 directions. Used for everything on two legs. |
| **Pejsek 4legs v3** | `1049cda2-661c-4e54-a038-66bad87a77dc` | Four-legged dog, 92x92, created (v3 mode, reference image) from frame 7 of v1's `quad_stand_v3` animation (`7474c4b0-825e-4a80-97b7-b08729630109/west/7.png`) with an eyebrow added in the Pixellab workbench (image `c246715b-51d1-49f5-a5a4-3918c8716610`). Its "south" direction is the side view facing left. |
| **Kocicka v1** | `c4abe037-893b-4bd8-bfcb-e86edcae191f` | Upright cat (Kočička) for the minigame, 64x64, side view, v3 mode from a line-art reference image (not included in this repository; its first state "Idle" is not used and its rotations were removed). State **"Relaxed idle 2" `2c9bfe1e-b3fc-4215-b0bb-d31630ecd830`** = base posture (arms down; edit "relaxed, idle: standing calmly upright, both arms hanging loosely down at the sides, tail curled behind, same face and body, plain white body with black outline in every direction", no palette snapping): west/south/north and the diagonals are clean, east + south-west came out as outline only (transparent body - fill it if needed; east = mirrored west anyway). First attempt "Relaxed idle" `e4fba9c0-0d81-4f13-8394-994fed36fbeb` (same edit with palette snapping) had gray/dark side and back views - not used. |

## Animations

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

| Firmware header (`src/`) | Size | Frames used | Asset folder | Pixellab character | Pixellab animation (name / animation id / direction) | Processing | Firmware use |
|---|---|---|---|---|---|---|---|
| `dog_walk.h` (`DOGWALK`) | 27x62, 7 fr | raw 1..7 | `walk` | Pejsek v1 | `walk_v3_slim_16` / `6b10d0ac-b93c-427a-9c47-c8451707418e` / west | 16 generated frames contain ~2 cycles; frames 1..7 are one exact cycle (frame 8 = frame 1) | WALK, 115 ms, 3 px/frame |
| `dog_idle.h` (`DOGIDLE`) | 29x62, 8 fr | processed 0..7 | `idle_tail` | Pejsek v1 | `idle_tail_v3` / `c09f296e-0a97-4f15-bb5c-f1f08aeb3779` / west | body frozen: raw frame 0 everywhere except the tail box (x>=51, y 48..69) taken from each raw frame 0..9; frames 8,9 dropped (they repeat 1,2 and made the loop stutter) | IDLE, 140 ms, 2 loops |
| `dog_turn.h` (`DOGTURN`) | 31x64, 11 fr | processed 0,1,2,3,4,11..16 | `turn` | Pejsek v1 | `turn_front_a_v3` / `6163129c-c8d3-45a8-9cd8-9da97c85813d` / west (end pinned to v1 south) + `turn_front_b_v3` / `b0cf89b3-946e-4e89-8ec5-3c945024fa81` / west (start v1 south, end v1 east) | halves joined (a0..a8 + b1..b8 = processed 0..16), held front frames cut so it is one sweep | TURN, 80 ms; dir flips afterwards |
| `dog_scratch.h` (`DOGSCRATCH`) | 27x64, 12 fr | processed 0..11 | `scratch` | Pejsek v1 | `idle_scratch_back2_v3` / `2c0d14bc-c760-47c6-b5b4-373d508596c1` / west (end pinned to v1 west) | frame 12 = frame 0, dropped | SCRATCH, 100 ms, 2 loops |
| `dog_down.h` (`DOGDOWN`) | 56x62, 10 fr | processed 1,2,3,4,5,6,7,9,11,12 | `stand_down` | Pejsek 4legs v3 | `stand_down_v3` / `c267582e-3934-4d56-b944-e33e91238843` / south (start = `characters/stand_down_start_frame.png`, workbench drawing `66b1c232-f534-4de7-998c-35da986354ff`; end = v3 base) | static first frame and near-duplicate low frames trimmed | DROP (forward, 90 ms), HOLD (last frame), RISE (reversed) |
| `dog_quad.h` (`DOGQUAD`) | 54x44, 8 fr | processed 0..7 | `quad_walk` | Pejsek 4legs v3 | `walk_quad_v3b` / `19c41f05-df92-4457-a73e-ed26d5093653` / south | dark far-leg shading lightened | QUAD, 110 ms, 4 px/frame (sessions + edge crossings) |
| `dog_gallop.h` (`DOGGALLOP`) | 60x44, 12 fr | processed 0..11 | `quad_run` | Pejsek 4legs v3 | `run_quad_v3c` / `1f300024-dc0e-4f9a-a65f-cdeea0b9bede` / south | dark hind-leg shading lightened | GALLOP, 90 ms, 6 px/frame in sessions, 8 on crossings |
| `dog_qsniff.h` (`DOGQSNIFF`) | 58x42, 13 fr | processed 0..12 | `quad_sniff` | Pejsek 4legs v3 | `sniff_still_quad_v3` / `a6b8fee2-3765-42e4-977f-c1dde85b2668` / south (end pinned to v3 base) | none needed | QDOWN 0..3, QSNIFFING 4..8 (3-5 loops), QUP 9..12 |
| `dog_bowl.h` (`DOGBOWL`) | 38x63, 18 fr | processed 0..11 = `bowl_up` raw 0..5 + `bowl_floor_squat` raw 1..6 (copied, no cleanup); 12..17 = `bowl_bleh` raw 1..6 (first half of the clip; frames 18..22 = raw 7..11 are not in the header) (canvas 64x104 cropped to rows 6..97 to match, red tongue recoloured white) | `dog_bowl` | Pejsek v1 | start frame `characters/dog_v1_bowl_chest.png` = Pro Flash edit of v1 `west` (`13c0d4a8-3a73-559f-8311-026f15028d28`, seed 2: "...holding a round white mixing bowl with both front paws in front of its chest..."); `bowl_up` / `ef84227b-0b69-47a5-85e7-4f90352ac017` / west ("lifts the white bowl ... until it is held high..."); `bowl_floor_squat` / `6ff49753-00ab-4b25-9f73-04b13ea204d3` / west ("squats down very deep ... bowl just above the floor") | rejected: `bowl_down` `2f1c384b-...` (bowl not low enough), `bowl_floor_kneel` `0825a526-...` (bowl merges with the feet, looks sitting), edit seed 1 `c6524739-...` (gray bowl) | minigame dog: frame 0 bowl at chest (rim 39 px above feet), 1..5 lifting (5 = over the head, rim 59), 6..11 squat (11 = rim 21); shelves end at the rims; 12..22 = "bleh" after catching a yucky item (`bowl_bleh` / `7de009a6-a59e-4402-833b-d5b538b8ea8e` / west, 12 frames, 2 generations, start = bowl_up frame 0: "sniffs into the white bowl held at the chest, then jerks the head back in disgust, sticks the tongue out and shakes the head ..."; raw 12 dropped - pink ears) |
| `dog_toss.h` (`DOGTOSS`) | 39x65, 11 fr | processed 2..12 (raw 0..1 = static stand dropped) | `toss_book` | Pejsek v1 | `toss_book` / `ed07f170-9587-4ee8-a6e0-29954f773916` / west (13 frames, 92x92 canvas, 2 generations; group `25373101-2da0-4bbf-bc92-6be186287946`) | `clean.py` only (6 pink px); the book the dog holds is part of the frames (white box with outline); frames 6.. (header index) have empty hands | Vez game (`src/games/tower/game_tower.cpp`): played once per new book, 100 ms/frame, mirrored, x = `TOSS_LEFT_X`; the code-drawn book appears at header frame 6 (`TOSS_REL`) at `TOSS_FROM_X/Y` (book centre in frame 5) and flies the toss arc |
| `pejsek_dig.h` (`PEJSEKDIG`) | 56x41, 8 fr | processed 0..7 | `dig` | Pejsek 4legs v3 | `dig_quad_v3b` / `908174eb-8d4c-4caa-a7f8-27476b64c426` / south (8 frames, 2 generations, start pinned to the v3 base rotation, `keep_first_frame=false`: "a dog digging a hole: the front half of the body is lowered, chest and head down close to the ground ... front paws scratch backwards rapidly and alternately ... hind legs stay straight, still and planted ... does not walk or move forward"); first try `dig_quad_v3` `43a548dd-d979-4be2-9f96-d137e21a33d9` (start+end pinned to base) came out as a trot - not used | `clean.py` (21 dark px lightened, 9 pink) | Kopani game (`src/games/dig/game_dig.cpp`): frames 0..2 lower the dog, then loop 3,4,5,6,5,4 at 70 ms; the sand stroke happens in frame 6 (front paw back); front paw contact ~18 px in front of the body centre (`DIG_FRONT`, `DIG_CX` 28). Rough: no real scratching cycle, frame 7 (head up) unused |
| `dog_idleq.h` (`DOGIDLEQ`) | 50x42, 8 fr | processed 0..7 | `idle_breathe_quad` | Pejsek 4legs v3 | **no Pixellab clip**: made from the character's own base rotation `south` (92x92) by `Pillow`: torso columns x 38..59 / rows 47..63 stretched vertically by 0,0,1,2,2,2,1,0 px (back and chest rise, belly and legs stay), `tools/sprites/idle_breathe_quad.py` with the base rotation `south.png`. Rejected: Pixellab `idle_breathe_quad_v3` `69c2734d-cb14-4881-a81d-02bc0de72f89` (start+end pinned to the base) - the dog rises on its hind legs | `clean.py` only | Kopani game: standing still, 160 ms/frame, `IDLEQ_CX` 24 |
| `road_dog.h` (`ROADDOG`) | 15x37, 6 fr | processed 5..10, `--scale 0.55` | `run_rear_quad` | Pejsek 4legs v3 | `run_rear_quad_v3` / `ad6b5c7b-4776-4842-8aef-7109eb565fd3` / north (start frame = straight-behind pose made with Pro Flash `edit_image_pro_flash` from the north-west rotation, 5 generations, image `c669e605-dbf3-5830-9391-23213efbf126`, saved as `characters/dog_4legs_v3_rear_start.png`; clip 16 frames, 3 generations) | `clean.py`; frames 5..10 = a 6-frame loop (diff 20); symmetric, so no mirroring | road minigame (`src/game_road.cpp`): dog at the bottom centre, 100 ms/frame, 1 px black outline. Rejected: upright back-view runs `run_back_v3` / `run_back_v3b` (Pejsek v1, north: arms moved together, legs stiff) and `run_back_quad_v3` (4legs v3 north-west, diagonal 3/4 view) |
| `road_dog_jump.h` (`ROADDOGJUMP`) | 25x44, 12 fr | processed 0..11 (stray specks under frame 2 removed), `--scale 0.55` | `jump_diag_quad` | Pejsek 4legs v3 | two halves, both `north-west` (rear three-quarter view, dog heads to the upper right), 6 frames, 1 generation each, pinned to the character's own north-west rotation and to an airborne key pose (Pro Flash edit of that rotation, 5 generations, `characters/dog_4legs_v3_diag_air.png`): take-off `jump_up_diag_quad_v3` / `9acbc974-ab7f-43d2-a379-42b069f9dc4e` (rotation -> air), landing `jump_down_diag_quad_v3` / `7af50ff2-5d68-4e87-8118-82d749a07aec` (air -> rotation) | `tools/sprites/join_rear_jump.py` joins them (landing canvas shifted vertically so air matches air and the last frame sits on the start's ground), `clean.py`, tiny disconnected specks removed; raw halves in `frames_raw/up_w*` / `down_w*`. Rejected: straight-from-behind jumps (one 12-frame clip start -> start, `jump_rear_quad_v3`: only crouched; and two halves via a straight air pose, `jump_up/down_rear_quad_v3`: correct but too stiff/small) | lane change in the road game: plays once per lane switch, 35 ms/frame (420 ms); right jump as is, left jump mirrored (`jumpDir`); anchored by body centre (`JUMP_CX`) and the standing-frame floor (`JUMP_FLOOR_Y`) |
| `road_dog_vjump.h` (`ROADDOGVJUMP`) | 17x45, 12 fr + `_pad` | processed 0..11 of `jump_rear_quad`, `--scale 0.55` | `jump_rear_quad` | Pejsek 4legs v3 | the straight-behind jump (two halves `jump_up_rear_quad_v3` `9bf4c884-ca2d-405a-89c3-0e710bd23d6d` + `jump_down_rear_quad_v3` `199b4feb-21e9-4e05-89b6-19de5d171638`, joined by `tools/sprites/join_rear_jump.py`; first used for lane changes, replaced there by the diagonal jump) | frames restored from git commit 2c607ca | road game: vertical jump over logs / stones (button 2), 50 ms/frame; frames 3..7 count as airborne |
| `road_dog_roll.h` (`ROADDOGROLL`) | 17x40, 16 fr + `_pad` | `roll_rear_quad` 0..15, `--scale 0.55` | `roll_rear_quad` | Pejsek 4legs v3 | roll-in `roll_in_rear_quad_v3` / `11e8cffa-32a5-4233-8dd9-3cb72d6c25c7` (rear start frame -> curled ball) + roll-out `roll_out_rear_quad_v3` / `7d1aff34-826d-4e98-b192-24138ab447dc` (ball -> rear start frame), 8 frames, 2 generations each; ball key pose = Pro Flash edit of the rear start frame (`characters/dog_4legs_v3_ball_pose.png`, 5 generations); both clips have a 92x96 canvas, the roll-out is pasted 5 px higher so the ball poses match | `clean.py`, `tools/sprites/xbm_pads.py` (feet / lowest pixel locked to `GROUND_ROW`). Rejected: the flat sprawl (`fall_rear_quad_v3` `bbd2de52-...` + `getup_rear_quad_v3` `6944e1c8-...`, key pose with the dog lying flat) - the user expected a roll | road game: stumble on an obstacle = somersault into a ball (45 ms/frame), 80 ms ball, unroll and stand (70 ms/frame), 1 s total |
| `road_dog_turn.h` (`ROADDOGTURN`) | 29x37, 12 fr + `_pad` | `turn_back_quad` 0..11, `--scale 0.55` | `turn_back_quad` | Pejsek 4legs v3 | `turn_side_to_back_quad_v3` / `2009a655-1a3c-46da-bade-04d480d67491` / north (start = the character's `south` rotation = side view on all fours, end = the straight-behind rear start frame; 12 frames, 2 generations) | `clean.py`, `tools/sprites/xbm_pads.py` | road game intro: after the drop and a short hold the dog turns from the side view to the back view (80 ms/frame, mirrored when entering from the left), then the run starts |
| `road_dog_party.h` (`ROADDOGPARTY`) | 27x38, 16 fr | `dog_triumph/frames_processed` 0..15 (same clip as `pejsek_jump.h`), `--scale 0.55`, no `_pad` (the jump height is part of the clip) | `dog_triumph` | Pejsek v1 | see `pejsek_jump.h` below | `tools/sprites/pixellab_to_xbm.py --scale 0.55` | road game ending: the dog faces the player and jumps with arms raised in the party phase (90 ms/frame, `cx` 13, standing frames have 1 empty row under the feet = `GROUND_ROW + 1`); the ending also plays `road_dog_turn.h` and `road_dog_drop.h` backwards |
| `road_dog_walk.h` (`ROADDOGWALK`) | 16x35, 7 fr | raw 1..7 of the `walk` clip (unprocessed, like `dog_walk.h`), `--scale 0.55` | `walk` | Pejsek v1 | same clip as `dog_walk.h` | none | road game intro: the dog walks in from the side of the screen (mirrored when entering from the left), 80 ms/frame, 38 px/s |
| `road_dog_drop.h` (`ROADDOGDROP`) | 32x35, 10 fr | processed 1,2,3,4,5,6,7,9,11,12 of `stand_down`, `--scale 0.55` | `stand_down` | Pejsek 4legs v3 | same clip as `dog_down.h` | none | road game intro: the dog lowers onto all four legs (90 ms/frame), holds 0.6 s, then the run starts with a 1.4 s speed ramp |
| `dog_fix.h` (`DOGFIX`) | 36x102, 16 fr | processed 0..15 of `fix_pin_jump` | `fix_pin_jump` | Pejsek v1 | `fix_pin_jump` / `cefcb3e7-a5b1-4f5a-b21d-9b1e054444b0` / west, v3, 16 frames, 3 generations (canvas grew 64x104 -> 64x148), `keep_first_frame=false`; start AND end pinned to the `west` rotation placed on a 64x104 canvas (feet at the bottom, headroom above; uploaded with `get_upload_url`, `upload:<id>`): "stands in place in side view facing left, crouches slightly with bent knees to gather itself, then springs straight up in place, stretching the whole body upward: the head tilts back with the muzzle pointing straight up and both front paws reach high above the head, feet clearly leave the ground; holds the full stretch ... lands softly ... returns to the same standing pose ... legs stay together and straight ... nothing is held in the paws or mouth" | `clean.py`; frames 14, 15 = standing (bottom pad 1) | Kolicky: the dog repairs a clothespin (1 frame per 60 ms step): 0..3 crouch, 4..9 stretch (muzzle at the line y=22 in frames 6..8), 10..13 landing; `cx` 18; no clothespin is drawn in the dog's mouth (too fast to see); at the apex (`JUMP_APEX` 7) one flies from the muzzle tip (`APEX_TIP_X/Y`) to the missing corner of the piece |

Frame download URL pattern:
`https://backblaze.pixellab.ai/file/pixellab-characters/<owner id>/<character id>/animations/<animation id>/<direction>/<frame>.png`
(`<owner id>` = your Pixellab account id, kept in the environment variable `PIXELLAB_OWNER`)

## Regenerating a header

```
python3 tools/sprites/pixellab_to_xbm.py assets/animations/<name>/frames_processed <PREFIX> src/sprites/<dir>/<header>.h <frames> <ms>
# e.g.
python3 tools/sprites/pixellab_to_xbm.py assets/animations/stand_down/frames_processed DOGDOWN src/sprites/dog/dog_down.h 1,2,3,4,5,6,7,9,11,12 90
python3 tools/sprites/pixellab_to_xbm.py assets/animations/dog_bowl/frames_processed DOGBOWL src/sprites/dog/dog_bowl.h 0-17 90
```
The script also writes `<header>.gif` and `<header>_sheet.png` next to the header - move them out of `src/`.
If a header's width changes, re-check its `cx` (body-center) value in the `ANIMS` table in `src/main.cpp`.

## Minigame "Jak pejsek a kocicka varili dort" - ingredient icons

`src/games/cake/cake_items.h` (`CAKEITEM`, 8 falling icons 16x16, order = `Kind` enum in `src/games/cake/game_cake.cpp`) is generated from
`assets/cake/items/<name>.png` (preview: `assets/cake/items_sheet_1bit.png`):

```
python3 tools/sprites/icons_to_xbm.py src/games/cake/cake_items.h CAKEITEM egg milk butter sugar mouse:nofill bone onion pickle
mv src/games/cake/cake_items_sheet.png assets/cake/items_sheet_1bit.png
python3 tools/sprites/icons_to_xbm.py --dir assets/cake/items32 --center src/games/cake/cake_big.h CAKEBIG egg:x2 milk butter sugar mouse bone onion pickle
mv src/games/cake/cake_big_sheet.png assets/cake/items32_sheet_1bit.png
```

Source: Pixellab `create_image_pro_flash`, 16x16 (native, experimental), `no_background`, style image
`assets/cake/items/_style_ref.png` (hand-drawn 1-bit mouse, white fill + black outline) with usage
"1-bit style: only pure white fill and black outline, no grays, no other colors" - this keeps the output black/white.
Prompt pattern: "<object>, simple 1-bit icon: pure white body with black outline (and black details), only black and white".

| Icon | Pixellab image id | Prompt object | Conversion |
|---|---|---|---|
| egg | `26c0e8b6-61c8-5310-9366-42ee086597b3` | white chicken egg, small black shine detail | fill |
| milk | `195a8b78-ca43-539a-a408-bed12dfc8728` (seed 99) | simple glass milk bottle with a cap, plain bottle with no label, very simple bold shape (labelled version `f28cefaa-...` rejected) | fill |
| flour (not used - unrecognizable, dropped from the game; its png was deleted) | `d5830441-fdec-541b-aea0-d3b42e7e305c` | sack of flour tied with string at the top | fill |
| butter | `6d4a5e9d-c050-5995-b7f4-8050a67fb802` | block of butter on a small dish | fill |
| sugar | `eecbd4e9-f735-5ac6-99eb-fbae802af816` | three white sugar cubes stacked in a pyramid | fill |
| mouse | `5fe6dce6-95f6-5913-a97d-93d6c0bbe61c` | white mouse from the side, facing left, round ear, black eye, long curled tail | nofill |
| bone | `7f40fe55-0214-5330-8ef2-e59b5e3e059c` | dog bone lying horizontally | fill |
| onion | `4e5b8506-a15c-5462-b7c0-af7cfee9c3fe` (seed 42) | round onion bulb, pointed top with a short sprout, curved vertical lines, tiny roots | fill |
| pickle | `8455ed94-5aa1-5899-b04b-3c94d4c4c7b6` | pickled cucumber lying diagonally, bumpy skin with black dots | fill |

Conversion (`tools/sprites/icons_to_xbm.py`): lit = white pixels + the outer outline, black lines inside stay dark (the outline
would be invisible on the black OLED); "fill" also lights transparent holes enclosed by the outline, because some
icons came back as outline-only drawings. Downscaled 32 px Pixellab art and the 16 px `create_1_direction_object`
packs were tried first and collapsed into featureless blobs in 1-bit - don't go that way.

### Big icons (32x32) - `src/games/cake/cake_big.h` (`CAKEBIG`)

Shown (steady) next to the cat before each throw, so kids can tell what is coming (the 16 px falling icons alone
were hard to recognize). Same generator, style image and prompt pattern as above at 32x32 (+ "icon filling the
canvas"); 5 generations each. Converted with `--center` (cropped to the drawing and centred); the egg came out
small and is scaled 2x after conversion (`egg:x2`). Sugar is also drawn small (~17 px) but left as is.

| Icon | Pixellab image id | Prompt object |
|---|---|---|
| egg | `6c02c361-87ab-5dc7-bc65-e9e0a1688d4b` | white chicken egg standing upright, with a small shine highlight |
| milk | `6f983041-02eb-5de9-aa9c-abc022caf2d5` (seed 99) | simple glass milk bottle with a cap, plain bottle with no label, very simple bold shape (the labelled version `114ab68c-...` was rejected) |
| butter | `802b0e4c-0e07-5fe0-90db-5167f150e812` | rectangular block of butter on a small oval dish, the wrapper half peeled back |
| sugar | `46378f4d-3b17-5269-a26e-3d4ecf2e9d0e` | three white sugar cubes stacked in a pyramid, each cube in 3D |
| mouse | `7e507699-e8c3-57d5-8467-530d9d14b151` | cute white mouse from the side, facing left, big round ear, eye, whiskers, feet, curled tail |
| bone | `e73f69ea-ca7d-521c-8534-e68279e4c00f` | cartoon dog bone lying diagonally, two round knobs at each end |
| onion | `2e6e2a93-74a6-5dd1-b41e-e4f024af0567` (seed 3) | simple onion: round bulb with a short pointed tip, one or two curved lines, no roots, no leaves, very simple bold shape (the first version with sprout + roots, `f2d4d031-...`, had too much detail) |
| pickle | `d1a8e650-ad87-52eb-a656-6d8d8914f6cf` | pickled cucumber lying diagonally, bumpy skin with black dots, small stem |

A second try at simpler 16 px icons ("extremely simple bold icon ... like a Game and Watch LCD icon") was not more
readable than the first set - Pixellab does not get better at 16 px; use the big icon for recognition instead.

## Minigame cat (Kočička) - horizontal layout

`src/sprites/cat/cat_h.h` (`CATH`, 51x62, 13 frames) is generated by `tools/sprites/cat_game_h.py`: the **side-view body with
bent-elbow reaches** (Relaxed idle 2, direction `west`, mirrored to face the dog) with the **head replaced by the
three-quarter `south-east` head of "Relaxed idle"** (`characters/cat_v1_relaxed1_rotations/south-east.png`, rows
1..14 = ears .. chin, aligned on the neck; the old head is erased as the region connected to the head top above the
neck and inside the rest-frame head shape; when the paw crosses the face the neck position of the previous
frame is used and the new head is pasted behind the arm). Frame 0 = rest, then one clip per shelf (rest -> reach pose), v3 on Relaxed idle 2 /
west, 8 frames, 1 generation each:

| Frames | Asset folder | Animation / id | Prompt |
|---|---|---|---|
| 1..2 (bottom) | `cat_place_low/` raw 1..2 | `side_place_low` / `a257f383-e2e6-4e95-995b-1971fcc3618c` | reaches forward with the front paw with a relaxed, naturally bent elbow, as if gently putting something onto a low shelf in front of the hips ... soft natural arm, not stiff |
| 3..6 (middle) | `cat_place_mid/` raw 1..4 | `side_place_mid` / `82d359c8-7752-4e50-91af-92c156300408` | lifts the front paw forward with a relaxed, naturally bent elbow, as if gently putting something onto a shelf in front of the chest ... |
| 7..12 (top) | `cat_place_high/` raw 1..6 | `side_place_high` / `5d22b061-b9ff-4543-9c58-890e1d06b4d4` | raises the front paw up in front of the face with a relaxed, naturally bent elbow, as if putting something onto a high shelf just above the head ... |

The firmware plays a shelf's clip forward to reach and backward to lower the paw (between shelves: down, then up);
the cat is drawn with a 1 px black halo so the shelves pass behind her. Body center x 8 (tail partly off-screen),
shelves start at x 26 and are parallel (top shelf start y 59 = as high as the paw gets), the held ingredient sits
centred on the paw and moves along the shelf when released.

Rejected (their asset folders were deleted): front view reaching sideways (`cat_arm_*`, south); side view with a straight arm
(`cat_side_*`); the same side clips with the original side head + hand-drawn profile face and
ears ("does not look much like a cat"); the whole cat in the south-east view (`cat_se_*` = `se_place_*`
`71f19b61-...`, `e1b57e27-...`, `5b63a8c1-...` on Relaxed idle) - the user wanted only its head. The tool keeps the
switches for those (`MIRROR`, `HEAD_FROM`, `HAND_FACE`, `ADD_EARS`).

```
python3 tools/sprites/cat_game_h.py
```

## Minigame happy ending - eating the cake

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

| Header | Size | Source | Notes |
|---|---|---|---|
| `src/games/cake/dog_eat.h` (`DOGEAT`) | 52x64, 13 fr | `dog_eat/` = Pejsek v1 v3 `eat_cake` / `0f122c23-7dc4-4643-a669-592f5cdfe6e3` / west, 12 frames, 2 generations: "standing in side view, reaches forward with the front paw to take a piece of cake from a table in front, brings it up to the mouth, takes a big bite and chews happily, then lowers the paw; the legs and tail stay still" | `frames_processed` = raw with detached bits (the cake slice Pixellab drew on a table) removed - only the largest connected part kept; legs at x 38 |
| `src/pejsek_jump.h` (`PEJSEKJUMP`) | 47x67, 16 fr | `dog_triumph/` = Pejsek v1 (`6ce62cee-e11a-43e3-aa92-b89633a59d1d`) direction `south` (front view), two 8-frame v3 halves, pinned to a key pose in the air (`key_pose_pin.png`, drawn in the workbench: arms in a V, legs together; hosted as `.../pixel-tools/52fe3697-2115-47db-ad62-ebdfd98029a7/assets/south/full.png`): up `triumph_up_front` / `1fc66514-1c37-4454-bed6-196a140210db` (start free, end = key pose) and down `triumph_down_front` / `9cfeffc2-0575-410c-bbe0-abc679cb9dce` (start = key pose, end = the `south` rotation), prompts "facing the viewer, bends the knees slightly, then springs straight up ... arms swing up into a V ... both legs stay together and straight, feet side by side, never spread". `frames_raw` = both halves joined (up halves padded +2 px left to the 68 px canvas); `tools/sprites/fix_legs.py` pastes the standing legs into the airborne frames 2..12 (the model kept spreading the legs) -> `frames_processed` | the jump of the Dort good ending (front view, replaces the old side-view hop); the cat and dog play 90 ms/frame from the same tick; dog `cx` 23 |
| `src/kocicka_jump.h` (`KOCICKAJUMP`) | 48x61, 12 fr | `cat_triumph/` = Kocicka v1 state "Relaxed idle 2" (`2c9bfe1e-b3fc-4215-b0bb-d31630ecd830`) direction `south`, `triumph_jump_front` / `16c1dd64-ede5-4ce4-8432-a2ac76be5232` (12 frames, end pinned to the `south` rotation): "facing the viewer, crouches slightly, then jumps straight up in place with both arms raised high above the head in triumph, feet leave the ground, lands softly..." (many re-rolls with pinned key poses were worse) | `tools/sprites/fix_cat3.py` (legs/waist of the airborne frames from the standing frame, lower body mirrored from the left half, one drawn tail curl in every frame, lone dots removed) -> `frames_processed`; `python3 tools/sprites/fix_cat3.py assets/animations/cat_triumph/frames_raw <out> 11 3-9 0,1,2,10,11`; the old `cat_game_h.py jump` mode is gone | Dort good ending, cat `cx` 24 |
| `src/games/cake/cat_eat.h` (`CATEAT`) | 73x61, 13 fr | `cat_eat/` = Relaxed idle 2 v3 `eat_cake` / `bcc0d77b-3e34-4172-9287-703e2619e4c2` / west, same prompt (12 frames, 2 generations) | detached bits removed the same way, then `python3 tools/sprites/cat_game_h.py eat` (mirrored, south-east head swapped in like the game cat); legs at `CATEAT_CX` |

```
python3 tools/sprites/pixellab_to_xbm.py assets/animations/dog_eat/frames_processed DOGEAT src/games/cake/dog_eat.h 0-12 120
python3 tools/sprites/cat_game_h.py eat
python3 tools/sprites/fix_legs.py assets/animations/dog_triumph/frames_raw <out> 15 60 25 42 2-12   # -> frames_processed
python3 tools/sprites/pixellab_to_xbm.py assets/animations/dog_triumph/frames_processed PEJSEKJUMP src/pejsek_jump.h 0-15 90
python3 tools/sprites/pixellab_to_xbm.py assets/animations/cat_triumph/frames_processed KOCICKAJUMP src/kocicka_jump.h 0-11 90
python3 tools/sprites/pixellab_to_xbm.py --scale 0.55 assets/animations/dog_triumph/frames_processed ROADDOGPARTY src/games/letters/road_dog_party.h 0-15 90
```

Scene (`drawEndGood` in `src/games/cake/game_cake.cpp`, ~8 s): drawn 3-tier cake with a lit candle between the cat (left)
and the dog (right); they take turns tier by tier - who starts (and so eats two) is random - each taking a tier (it disappears at frame 5 of the eating clip, the candle goes
with the top tier), finally both jump for joy facing the player (jump clips, arms raised) and the stars (3 - ruined)
appear. (A candle-blowing step was dropped - it looked like spitting.)

## Minigame bad ending - the strange (evil) dog

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

`src/games/cake/bad_dog_belly.h` (`BADDOGBELLY`, 72x33, 6 frames; current): bulldog flopping onto its back (frames 0-1) and rocking
on its back with a full belly (2-5, looped). Source: v3 custom `belly` / `a7b6da92-7be4-461a-b438-18ec64a577f0` / west
of Zly pes v3 bulldog (8 frames, 2 generations, keep_first_frame=false; raw frames 0-1 standing are not used; prompt:
"bulldog with a huge round overfull belly flops onto its back and lies on its back, belly up, four paws in the air,
belly swollen, rocking slightly from side to side with a tummy ache"):

```
python3 .claude/skills/dog-animation/scripts/clean.py assets/animations/bad_dog2_belly/frames_raw assets/animations/bad_dog2_belly/frames_processed
python3 tools/sprites/pixellab_to_xbm.py assets/animations/bad_dog2_belly/frames_processed BADDOGBELLY src/games/cake/bad_dog_belly.h 2-7 140
```

Removed: an earlier belly sprite `BADDOGCUTOUT` (made with `tools/sprites/lineart_cutout.py` from a reference drawing that is not included in this repository) and its folder.

**Zly pes v3 bulldog** (current evil dog; Pixellab `392d23b9-a18f-4f37-a485-48dcd96c2bc8`, standard mode, quadruped
template `dog`, size 64 (canvas 92), view side, flat shading, black outline, 1 generation; description: "bulldog, stocky
muscular body, wide chest, big square head with underbite and small folded ears, short tail, mean sneaky look, white body
with thick black outline, black-and-white line art").
Rejected: **Zly pes v2** (`780b8cf5-3b60-48db-a7ea-90711e88dcf6`, flat, cat-like, "not like a dog"; nothing of it is in this repository) and v1 below. Animations use direction `west` (= facing left):

`src/games/cake/bad_dog.h` (`BADDOG`, 75x51, 16 frames; `bad_dog2/frames_processed` = `clean.py` of raw run + chomp):

| Frames | Source | Prompt |
|---|---|---|
| 0..7 run | `bad_dog2_run/frames_raw` = template `running-8-frames` / `42f8ed2a-47be-4244-b2ab-13aa97db709a` / west (1 generation) | template |
| 8..15 chomp | `bad_dog2_chomp/frames_raw` = v3 custom `chomp` / `68ce6f83-6cd2-4f58-af6f-c65fabe1b32f` / west (8 frames, 2 generations, keep_first_frame=false) | bulldog gobbling food: head lunges forward and down, mouth opens wide showing teeth, then snaps shut and chews, head comes back up; feet, legs and body stay completely still, only the head and jaw move |

(unused: template `bark` `c87ce03e-1076-4e73-bedc-06b41476f2b0`.)

```
# raw frames: run -> w0..w7, chomp -> w8..w15 in one dir
python3 .claude/skills/dog-animation/scripts/clean.py <dir> assets/animations/bad_dog2/frames_processed
python3 tools/sprites/pixellab_to_xbm.py assets/animations/bad_dog2/frames_processed BADDOG src/games/cake/bad_dog.h 0-15 110
```

<details><summary>Zly pes v1 (replaced; its animation folders and header were deleted, only the Pixellab character and these notes remain)</summary>

Zly pes v1 (Pixellab `5ff0e1fb-3be2-450a-be35-be992e0798a3`, 64x64, v3 from reference, its `south` = side view
facing left like Pejsek 4legs v3): a fat four-legged stray dog, deliberately unlike our slim upright Pejsek. Reference
`characters/bad_dog_stand_ref.png` = Pro Flash create 64x64 (`155c8da8-c11f-5ea4-aee7-ba012f48b707`, seed 17, 5
generations; style image = a reference drawing not included in this repository): "a fat greedy stray dog standing on all
four legs, pure side view facing left, very big round belly, short thick legs, small round floppy ears, freckles on the
muzzle, long curly tail, mischievous look, plain white body with a thick black outline, simple Czech children's book
line art (Josef Capek style), only black and white"; the other variant (seed 5) is `characters/bad_dog_stand_alt.png`.
Rotations in `characters/bad_dog_v1_rotations/`.

former `src/games/cake/bad_dog.h` (`BADDOG`, 64x51, 21 frames; `bad_dog/frames_processed`, red tongue recoloured white):

| Frames | Source | Prompt |
|---|---|---|
| 0..7 run | `bad_dog_run/` raw 1..8 = `run` / `1ddbd791-c29f-4736-bbd8-6fa80c4f9545` / south (8 frames, 1 generation) | runs fast to the left on four legs like a real dog, a heavy fat dog trotting quickly, belly bouncing ... looping run cycle, stays in place |
| 8..20 gobble | `bad_dog_gobble/` raw 0..12 = `gobble` / `55aecfc1-f1ac-4490-a3d2-1ff7ad365fa7` / south (12 frames, 2 generations) | standing on four legs, lowers the head down in front to the ground and greedily gobbles food, mouth opening and closing, chewing fast, head bobbing, then lifts the head and licks its lips |

```
python3 tools/sprites/pixellab_to_xbm.py assets/animations/bad_dog/frames_processed BADDOG src/games/cake/bad_dog.h 0-20 110
```

</details>

Bad ending (`drawEndBad`, ~11 s, our dog is not in it): the same 3-tier cake with candle as in the good ending (shifted left, `BAD_CAKE_CX`) stands alone with the stink cloud above it (`drawStinkCloud`, as over bad ingredients), the evil dog runs in from the
right, eats it in three chomps (one tier per bite, top first, the dog stays at the plate), then lies on its back with the full belly (`BADDOGBELLY`, 6 s) and the same stink cloud rises from him.

## Minigame intro

`drawIntro` in `src/games/cake/game_cake.cpp` (~3 s, any button after 0.4 s skips it): the cat walks in from the left and the dog
from the right (without the bowl, the existing pet walk `DOGWALK`), then the cat (body still in profile) turns her head to the player and nods once while the dog wags his tail
(the existing `DOGIDLE` clip, still without the bowl), then the bowl appears at his chest and he lifts it over his
head once (frames 0..5 of `DOGBOWL`). Feet are aligned with
the game sprites at the stop (`INTRO_CAT_X`, `INTRO_DOG_X`).

Cat clips (Kocicka v1 `c4abe037-893b-4bd8-bfcb-e86edcae191f`, v3 on the Relaxed idle 2 `west` rotation as start frame,
`keep_first_frame=false`), mirrored + south-east head swapped by `tools/sprites/cat_game_h.py walk` (the head nod: `tools/sprites/cat_hello_h.py`):

| Header | Source | Notes |
|---|---|---|
| `src/sprites/cat/cat_walk.h` (`CATWALK`, 37x61, 10 fr) | `cat_intro_walk/` raw 2..11 = `intro_walk2` / `312b22d0-0c65-4b40-90d8-0ad30da5bcbd` / west, 16 frames, 2 generations, start AND end pinned to the standing pose: "walks forward calmly in side view with exactly two steps: left foot steps forward, then right foot steps forward, the legs pass each other in the middle of each step, arms hanging and swinging slightly, head and tail steady, body stays in place; ends back in the standing pose" | frames 2..11 are one exact leg cycle (frame 12 = frame 2); the first 8-frame try (`intro_walk` `2833649a-...`) had only one passing pose per cycle (stutter) and was dropped |
| `src/sprites/cat/cat_hello.h` (`CATHELLO`, 28x61, 12 fr) | `tools/sprites/cat_hello_h.py`: the game cat at rest (`cat_reach/frames_processed/w0.png`, side view facing right) with the **head replaced by the front-view head** (rows 15..27 of `cat_intro_wave_front/frames_raw/w0.png` = Pixellab `intro_wave_front` / `e4db9e47-4cf6-4f08-bfd3-97aa061a5696` / south, start frame Relaxed idle 2 `south`) that **nods once** (1-2 px down) | body stays in profile, no arm: drawn at `CAT_CX - CATHELLO_CX`; only the front clip's head is used |

Wave attempts, all rejected by the user (6 generations in total): the side-view `intro_wave` (`6216bef4-...`) and `intro_wave_far` (`197b7004-9c77-46ff-8e92-64135efc9970`, start frame = side body + front head) - the arm always reached forward "like placing something on a shelf"; the front-view `intro_wave_front` as it is (body turned to the player; the user wants the body in profile); a hand-drawn far arm behind the body ("horrible"). The nod replaced the wave.

The first wave (`intro_wave` `6216bef4-...`, side view) was rejected: the arm reached forward towards the dog like placing something on a shelf, and the cat looked away from the player.

A dog wave without the bowl (`intro_wave2` `dde27b7a-9edc-49ed-a7eb-6f50af8a0937`, 2 generations, "raises one front paw up high in front of the
face, away from the head, and waves it back and forth twice ...") never raised the paw (the arm stays hidden against the body in the side view),
so the tail wag replaces it. Not used: a dog walk with bowl (`intro_walk_bowl` `cce0d07a-...`: irregular gait like the cat's first walk) and a dog wave
with the bowl (`intro_wave_bowl` `b9186c94-...`: the bowl floats away from the body) - both generated on Pejsek v1
(6 generations in total, folders deleted).

## Road minigame scenery sprites

`src/games/letters/road_sprites.h` is generated by `python3 tools/sprites/road_sprites.py > src/games/letters/road_sprites.h` (`--sheet out.png` writes a contact
sheet of every kind at every size). Kinds drawn locally with PIL vector shapes (free): conifer, signpost, well. Removed kinds: birch, haystack, milestone, mushroom, reeds, and the fence (the Pixellab fence `5256c5e5-229b-461d-90fe-a8077de3ee0b` was too thin/small, a local tilted one looked bad; the user dropped it). Seven come from Pixellab Pro Flash objects
(`create_object_pro_flash`, 96x96, side view, 1 direction, ~5 generations each; prompt asked for pure black and white, thick
outline, picture-book style); the PNGs are in `assets/road_sprites/`:

| Kind | Pixellab object id | Conversion (`PNG_OPTS` in the script) |
|---|---|---|
| TREE | `1f4d5a51-35fb-4bf2-8080-4a5e00f30bc1` | brightness >= 140 is lit |
| BUSH | `a621e191-7205-48da-88cf-d394dc3fe54f` | brightness >= 140 is lit |
| SUNFLOWER | `8e03a45c-40b9-47c4-921e-8e3d81928e15` | outline-only art: transparent holes inside the silhouette become white |
| BALE | `ca8c60fa-cf2f-4b02-a37e-a121510f6539` | same (holes become white, black spiral kept) |
| COTTAGE | `f83a5525-2bbf-4e50-b10b-7fff4dd62e00` | came out as an all-black silhouette with transparent walls/windows: transparent holes inside the silhouette become the white walls, plus a white outline around the dark roof; big dark areas (roof) get a checkerboard fill so they are not see-through (`dark_fill`) |
| WINDMILL | `5f73f3d7-ec7d-45b6-a78c-09a1d63c5232` | brightness >= 140 is lit, white outline around the black roof |
| SCARECROW | `a338f70b-f838-4670-a664-29ab57e1ce14` | brightness >= 60 (so the brown pole is lit), white outline around the black hat |

Placement (`placeScenery()` in `src/road_core.cpp`; fixed period and phase per kind, left/right alternating, so it looks intentional, not random): zones of 100 segments in the order nature, village, fields, forest, nature,
fields, village, forest. Each segment has four slots (left near/far, right near/far; far drawn first). Village: a cottage every 20 segments, well / signpost, bushes and sunflowers as small gardens; fields: haystacks, bales,
sunflowers, scarecrows, a windmill far away; forest: dense conifers/birches/trees with bushes; nature: scattered bushes, mushrooms,
sunflowers, reeds, birches. Periods were stretched (about 1.5x); draw distance is 80 segments and scenery sprites smaller than 6 px (`SCENERY_MIN_DH`) are not drawn (9 px made objects pop in; below 6 px the far ones are blobs again), about 13 sprites (letters included) on screen on average, 21 at most. Sprites have world heights in `SPECS` (e.g. cottage 900, windmill 2000); render cost with the
scenery is about 3 ms per frame (about 0.14 ms per drawn sprite).

## Minigame "Kolicky" - laundry icons

`src/games/pegs/pegs_icons.h` (`PEGS`, 5 icons 32x32 + `PEGS_PINX` x of the two clothespins; order = `Shape` enum in `src/games/pegs/game_pegs.cpp`)
is generated from `assets/pegs/raw/<name>.png` by `python3 tools/sprites/pegs_icons.py src/games/pegs/pegs_icons.h trousers skirt shirt sock towel`
(OUTLINE only: the silhouette boundary plus the black lines drawn inside, white fills stay dark - the user liked the sock best and asked for the same
style on the rest; each icon is cropped, centred horizontally and hung from row 1; preview `assets/pegs/icons_sheet_1bit.png`). Pin x: 0 = left corner (pops out first), 1 = right corner. A piece always hangs on two pins: the wind makes it wave, the left pin pops, it hangs on the right one, then the right one pops and it falls; a save (dog jump) puts both pins back.

Source: Pixellab `create_image_pro_flash`, 32x32, `no_background`, style image = the big Dort mouse icon
(`7e507699-e8c3-57d5-8467-530d9d14b151`, "1-bit style: only pure white fill and black outline, no grays"); 1 generation each,
prompt pattern "<object>, simple 1-bit icon filling the canvas: pure white body with black outline (and black details), only black and white".
`assets/pegs/preview_1bit.png` = the first (filled) conversion, kept for comparison; `assets/pegs/preview_game.png` = frames from the PC simulation.
Drying progress is shown by drops under the piece (3 - dry), not by fill or extra pins.

| Icon | Pixellab image id | Prompt object |
|---|---|---|
| trousers | `1296ffd0-3bc0-5913-bc78-b05d221c8da5` | pair of trousers hanging flat, front view, two legs, waistband, waistband line and pocket |
| skirt | `2013956b-c114-5720-b2c9-a37e686ea21b` | girl's skirt hanging flat, flared A-line, waistband, hem line (first try failed on server load) |
| shirt | `b31ba6a3-0f6a-5b30-b9ce-c42dbb82d5f9` | t-shirt hanging flat, short sleeves spread, round neckline |
| sock | `278a051a-8cfc-52a4-9127-d414d0d2103b` | knitted sock, L shape, stripe near the cuff |
| towel | `f9c7fefa-e747-57e7-b37a-f279f03b1f84` | bath towel, tall rectangle, two stripes near the bottom, fringe |

The dog's repair jump is `dog_fix.h` (see the animations table); game logic and scenes (`src/games/pegs/game_pegs.cpp`) are drawn by code
(line, pegs, clothespins, wind, basket, rain, puddles); characters reuse existing clips (see the file header).

## Clips for the tamagotchi main loop (2026-10-18) - converted and wired

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

Generated for `docs/design-main-loop.md` (part 3), used by `src/room/pet_free.cpp` (`ANIMS[]`), `src/room/scenes.cpp` and `src/room/home.cpp`.
Per folder: `frames_raw` (as downloaded) -> `frames_processed` (`clean.py`) -> header (`tools/sprites/pixellab_to_xbm.py`, scale 1), `preview_color.gif` / `sheet_color.png` (raw),
`preview_1bit.gif` / `sheet_1bit.png` (converted). Anchor `cx` = body centre of frame 0 (+0.5 for the dog) so the four-legged stand lines up with `dog_down.h` / `dog_qsniff.h`.

| Folder -> header | Character / direction | Pixellab animation id | Frames used / firmware use |
|---|---|---|---|
| `lie_down` -> `dog_lie.h` (`DOGLIE` 67x43, 17 fr, cx 31) | 4legs v3 / south | `a7d589a9-fff3-4f1d-8f52-386641dbbada` | all; `LIE` (stand -> lying), `LIEUP` = reversed: bed, wake, medicine, trick "lehni" |
| `lie_sleep` -> `dog_lsleep.h` (`DOGLSLEEP` 63x19, 12 fr, cx 27) | 4legs v3 / south | `4e4fb6d5-9191-4146-8007-3c5905dc3e4f` (start+end pinned to lie_down 16) | all, 220 ms; `LSLEEP` = sleeping dog (breathing) |
| `lie_sick` -> `dog_lsick.h` (`DOGLSICK` 63x25, 12 fr, cx 27) | 4legs v3 / south | `bad5592e-ea67-4aa6-b809-177d1f182b45` (2nd try, same pins; panting, red tongue becomes dark, shivering; the 1st try `1d853a73-...` looked like lie_sleep) | all; `LSICK` = sick dog lying at rest (`homeDraw`) |
| `sit` -> `dog_sit.h` (`DOGSIT` 54x44, 17 fr, cx 27) | 4legs v3 / south | `b3b32482-aac8-43ba-b9ef-7380abedd5e5` | `SITDOWN` 0..5, `SITHOLD` 6..16 (tail wag), `SITUP` = SITDOWN reversed: trick "sedni" |
| `eat_bowl_quad` -> `dog_qeat.h` (`DOGQEAT` 66x42, 17 fr, cx 35) | 4legs v3 / south | `e59db2ec-6bb4-40c3-b1b7-0a71f7cea683` | `QEATDOWN` 0..3, `QEATLOOP` 4..8 (x4), `QEATUP` 9..16: feeding. The bowl stays in the sprite from frame 3; `drawBowlSprite()` (gfx.cpp) draws the same bowl (12x8 cut from frame 16, 19..30 px in front of the body centre) for the other phases |
| `shy_look` -> `dog_shy.h` (`DOGSHY` 28x63, 17 fr, cx 13) | v1 / west | `aeb2abbd-3ee8-4df4-9dbc-464f83bb9f9d` | all; `SHY` = shy look-around, 20 % of stops in stage 1 (4 % later) |
| `eat_bone` -> `dog_bone.h` (`DOGBONE` 39x63, 17 fr, cx 24) | v1 / west | `bf5a98b4-66fa-415e-9480-1dce248e869d` | `BONEIN` 0..4, `BONELOOP` 5..16 (x2), `BONEOUT` = BONEIN reversed: snack. Red tongue turned grey by `clean.py` |
| `cat_sweep` -> `cat_sweep.h` (`CATSWEEP` 65x64, 16 fr, cx 47) | Kocicka v1 / west | `600fdc51-91cd-4abe-8d4e-0ff064d8c9e7` (2nd try; 1st `fd9f3346-...` walked with the broom on her shoulder - rejected) | all; 0..4 broom comes out, 5..15 sweeping. Grey floor shadows (lum 55..100) removed before `clean.py`; the broom is long, so the cat stands `CLEAN_REACH` = 38 px from the poop |
| `cat_hold_nose` -> `cat_nose.h` (`CATNOSE` 44x61, 7 fr, cx 24) | Kocicka / west | `8b4efd70-5d5c-4893-a497-4ade748b981c` | frames 0..6 forward, hold (6/5 alternating), then reversed: pinch nose before the first poop is swept |
| `cat_sleep` -> `cat_sleep.h` (`CATSLEEP` 62x61, 19 fr, cx 34) | Kocicka / west | `47723287-b543-4259-8a6d-87046ab8a94a` frames 0..10 + `d0495be2-a873-4d2a-b7d4-dd1afc6a8d74` (`cat_sleep_end`, 2nd try, start pinned to frame 10 of the first) frames 1..8 | sits and lies, head sinks flat sideways on the floor (the 1st try `d5edd7fd-...` and the original end looked like dying); the last 4 frames loop back and forth as breathing |

Rejected / dropped: `beg` (trick "panacek" removed - looked like nothing; the third trick is "lehni" from `lie_down`), the first `lie_sick`, the first `cat_sweep` and the first `cat_sleep_end` (deleted locally, still in the Pixellab account).
Cat clips are `rawLeft` (face left) in `gfxActor`, unlike the older cat headers (face right). Regenerate with
`python3 tools/sprites/pixellab_to_xbm.py assets/animations/<folder>/frames_processed <PREFIX> src/sprites/<dir>/<header>.h <frames> <ms>`
(`cat_sleep`: `frames_full` = processed `cat_sleep` 0..10 + `cat_sleep_end` 1..8; `cat_hold_nose`: `0-6`, 120 ms).

Cost: 33 generations in total (92x92 canvases 3 each, 64x64 cat 2 each, lie_sleep / lie_sick 2 each, re-rolls: lie_sick 2, cat_sleep_end 1 + 1).

## Title screen (2026-10-18) - replaced 2026-11-14 (see "Title logo"; header deleted)

`assets/logo/title.png` (128x128) = 3rd of the 4 variants Pixellab returned for "title screen illustration" (doghouse with Pejsek and Kocicka). `src/logo_title.h` (`LOGO_TITLE`, 102x84) via
`python3 tools/sprites/pixellab_to_xbm.py assets/logo/frames LOGO_TITLE src/logo_title.h 0 1000` (`frames/w0.png` = `title.png`; white fill lit, black outline dark). Shown by `showTitle()` in `main.cpp` for 2.5 s at boot (any button skips).

## Name screen "Haf-a-kočí" (2026-11-07) - replaced 2026-11-14 (the bold_7 lettering is used in the new logo; header deleted)

Second boot screen. Pixellab `create_image_pro`, 128x128, palette `#000000/#ffffff` (1-bit), 4 batches of 4 candidates
(`assets/splash/raw/`: `text_*` and `bg_*` = first try, too detailed; `bold_*` = second try "big chunky letters, very low detail").
Picked `bold_7`; `assets/splash/frames/w0.png` = `bold_7.png` with the frame line on the top row and right column blacked out.
`src/logo_name.h` (`LOGO_NAME`, 118x118) via `python3 tools/sprites/pixellab_to_xbm.py assets/splash/frames LOGO_NAME src/logo_name.h 0 1000`
(gif + sheet moved to `assets/splash/`). Shown by `showName()` in `main.cpp` at (5, 4) with a black band at the bottom for the copyright line.


## Graphics comparison: hand-drawn (code) x Pixellab (2026-10-18)

`assets/graphics_compare/`: `mine/` = frame dumps of the code-drawn graphics (`tools/board/screen.py -c I` icons, `-c J` props, `-c K<stage>` bare room; `K13` = night window, `K21` = open door), `pixellab/` = generated PNGs
(`create_image_pro_flash` 32x32 .. 64x32 / 128x128 rooms, `no_background`, style image = Dort mouse `7e507699-...`, prompt pattern as for the Dort icons, ~5-6 generations each, ~35 images in total),
`compare_*.png` built by `python3 tools/sprites/compare_graphics.py` (rows: mine / Pixellab as it would look on the OLED = dark outline lit / Pixellab original). Nothing from Pixellab is wired into the firmware yet.
Observation: Pixellab returns outline-only drawings with transparent interior (the style image notwithstanding), so the OLED version is "lines lit, fill dark" like the laundry icons.

Decisions 2026-10-18 (evening): icons / props from Pixellab are wired (`src/sprites/ui/pl_gfx.h`, `PL_*`; regenerate with
`python3 tools/sprites/pl_to_xbm.py src/sprites/ui/pl_gfx.h assets/graphics_compare/pl_gfx_preview.png bowl bone ball=play_basket medicine moon heart sick=sick_c sit lie fetch speaker poop:0.75 zzz sparkle:0.75 cloud:0.8 smell:0.6 bundle:0.8 box:0.9 clean=clean_stink`
(2026-11-24: the menu cleaning tile `iconClean()` = `clean_stink` (poop with stink lines and flies, `create_image_pro_flash` 32x32, style image = Dort mouse, prompt "cartoon dog poop pile with a stink cloud and two flies above it, simple 1-bit icon ...") replaced the shovel (user: not obvious it means cleaning; matches the poop in the dog's thought bubble); other candidates `clean_pan/pan2/pan3/sweep/sweep2/set/bin/mop.png` rejected);
`medicine` has its label cross repainted by hand in `fix_medicine()`). Small 9x8 hearts stay hand-drawn. Ball: all 3 variants rejected, alternatives for the play tile in `variants_play.png`
(`play_tennis/frisbee/stick/yarn`). Furniture picked: both windows, stove, bed, shelf, picture + `table_b`, `door_b`, `chair_c` (not wired yet - waiting for the room choice). Rooms: `room*_b` style liked
(clean outlines, straight floor line); further variants `room*_e/_f` (variant sheets `variants_rooms.png`, `variants_rooms_b.png`).

Room built from pieces (2026-10-18, late): `src/room/room.cpp` now draws Pixellab furniture sprites (`src/sprites/ui/pl_room.h`, generated by
`python3 tools/sprites/pl_to_xbm.py src/sprites/ui/pl_room.h assets/graphics_compare/pl_room_preview.png door=door_fill2 window=window_fill window_night=windown_fill stove=stove_fill2 table=table_fill:0.75 bed=bed_fill:0.75 chair=chair_fill:0.75 shelf=shelf_fill picture=picture_fill`)
instead of the hand-drawn lines; every piece stands on the floor (bottom row y = 122), positions are the same in all stages (stage only adds pieces). Lesson: Pixellab draws an object at its own size whatever the canvas is -
to get a piece at a given pixel size generate it on a canvas of that size (>= 32 px because of the style image) and say "fills the entire canvas edge to edge". The full 128x128 `room*` images were only used as style reference
(each variant had different door / window / furniture, and furniture reached below the floor line). Ball icons: `variants_balls.png` (`play_basket/beach/volley/rubber/base/star`), the menu still uses `ball_b`.
Debug: `K<stage>` draws the bare room (`K23` = stage 3 with the door open, `K13` = night).
Final (2026-10-18): ball icon = `play_basket` (basketball); room layout without overlaps (x: door 1, stove 31, chair 51, table 71, bed right edge 127; table / bed / chair scaled 0.75).

## Game menu icons: Klubicko, Vez, Kopani (2026-10-24)

`src/sprites/ui/pl_gameicons.h` (`PL_GYARN`, `PL_GBOOKS`, `PL_GDIG`) is generated by
`python3 tools/sprites/pl_to_xbm.py src/sprites/ui/pl_gameicons.h assets/graphics_compare/pl_gameicons_preview.png gyarn=gi_yarn gbooks=gi_books2 gdig=gi_dig2`
from `assets/graphics_compare/pixellab/gi_*.png` (Pixellab `create_image_pro_flash`, 32x32, `no_background`, style image = Dort mouse
`7e507699-e8c3-57d5-8467-530d9d14b151`, prompt pattern "<object>, simple 1-bit icon filling the canvas: pure white body with black outline (and black details), only black and white", 5 generations each). Used by `iconYarn()` (`game_yarn.cpp`), `iconTower()` (`game_tower.cpp`), `iconDig()` (`game_dig.cpp`).

| Icon | Image id | Prompt object | Note |
|---|---|---|---|
| `gi_yarn` (used) | `b0b29fae-88b9-53f3-bcd9-cf40c26fb23d` | a ball of yarn with a loose thread trailing out to the lower right | seed 11 |
| `gi_yarn_b` | `59b1ea76-6d47-546b-8778-945f223bbd93` | a round ball of yarn with wound strands as curved lines and a short wavy loose thread on top | seed 12; looks like a bomb |
| `gi_books` | `8f9ccd25-2f57-57fd-9cef-534f99c58fd3` | a stack of three books lying on top of each other, the top one slightly tilted, side view with page edges | seed 21; a bit like a layered cake |
| `gi_books_b` | `72d61b41-488b-521c-ad7f-135bcfe26200` | a tall wobbly stack of four books of different sizes, spines visible | seed 22; looks like a backpack |
| `gi_dig` | `e9ed0069-643e-5ed5-b5e8-adf1cce81a91` | a mound of earth with a dog bone sticking out of it and a few small specks of dirt flying up | seed 31 |
| `gi_dig_b` | `f7d55a85-cdea-5c96-a3d9-c9175167389c` | a hole dug in the ground with a heap of earth beside it and a dog paw print | seed 32; unreadable |
| `gi_books2` (used) | `f1948875-0ec8-59ba-be9c-60272a998e74` | a stack of three thick books seen straight from the front, each book shows its spine as a wide horizontal band with a stripe and a small mark, the books slightly uneven | seed 41; second round, clearly books |
| `gi_books2_b` | `be97c1b2-2409-563a-a1fd-6b267932d0cd` | two big closed books lying flat stacked with a third smaller one leaning tilted on top, front view | seed 42; messy |
| `gi_dig2` (used) | `7a5b3d21-d61d-5f5e-93cf-f68f16c768ed` | a single big dog bone lying on top of a small low pile of earth, side view, no extra details | seed 51; clearly a bone |
| `gi_dig2_b` | `104a62ff-d202-5749-8351-ed6885f5eb70` | a big dog bone half buried, only the two ends sticking out of a small round mound | seed 52; thin |


## Clips batch 2026-11-12 (generated + converted, NOT wired into the firmware yet)

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

20 missing animations (list agreed with the user 2026-11-12): placeholders in `scenes.cpp` (arrive/leave/warning/unpack/stage-up/aport/walk reward/medicine),
the cat in the room, free dog behaviour, minigames and the paw trick. Cost: 59 generations in total (balance 1960 -> 1901), incl. rejected tries.
Per folder `assets/animations/<folder>/`: `frames_raw` (as downloaded; `w0` = the pinned/reference frame when `keep_first_frame` was on),
`frames_processed` (`clean.py`, + `tools/sprites/clean_extra.py` where noted), `preview_color.gif` / `preview_color_sheet.png` (raw), `preview_1bit.gif` / `sheet_1bit.png` (converted).
`tools/sprites/clean_extra.py` (new): `--whiten` turns coloured mid-tone pixels (brown stick / cardboard) white so props stay lit shapes, `--keep-largest` deletes detached bubbles/sparks.
Regenerate any header with the generic command (`<frames>` and `<ms>` from the table):
`python3 .claude/skills/dog-animation/scripts/clean.py assets/animations/<folder>/frames_raw assets/animations/<folder>/frames_processed [; python3 tools/sprites/clean_extra.py ... <flags>]`
then `python3 tools/sprites/pixellab_to_xbm.py assets/animations/<folder>/frames_processed <PREFIX> src/sprites/<dir>/<header>.h <frames> <ms>` (move the `.gif` / `_sheet.png` into the folder).
`cx` = median body centre in px of the header (as `header_check.py` prints); bottom pad is 1 px everywhere unless stated. All sprites face left (dog `rawLeft`, cat `rawLeft` like the other 2026-10-18 cat clips).
Quality: **OK** / **with reservation** (usable, see note).

### Upright Pejsek (Pejsek v1 `6ce62cee-...`, west, 92x92 canvas)
| Header (size, frames, cx) | Folder / animation id | Prompt (shortened) | Frames, flags, ms | Quality | Suggested firmware use |
|---|---|---|---|---|---|
| `dog_wbundle.h` `DOGWBUNDLE` 53x62, 8 fr, cx 26 (body only ~ x 8..30 of the sprite; stick/bundle stick out left+right, centre by the torso) | `walk_bundle` / `b2e10f31-5a48-4af6-9366-55f55da3834e` (8 fr, `keep_first_frame=false`) | walking left, stick over the right shoulder with a cloth bundle tied to its end | 0-7, `--whiten`, 100 | OK (closed loop, wrap step in normal range; stick is a thin 1-px line) | `SC_ARRIVE` / `SC_LEAVE` / `SC_WARN_ENTER` dog walk instead of `WALK` + `drawBundleCarried()` |
| `pejsek_bark.h` `PEJSEKBARK` 30x64, 9 fr, cx 15 | `bark` / `dce4b4c6-49e7-4f14-9686-7c768c689833` | head thrown back, mouth wide open, barks twice, legs still | 0-8, 100 | OK | call bubble: 1-2 barks (+ sound) when a need is pending; frames 3..8 = bark, 0..2 = wind-up |
| `dog_sadidle.h` `DOGSADIDLE` 30x63, 13 fr, cx 14 | `sad_idle` / `c534c761-3405-4a5e-8097-8099a6f3a99d` | upright, head hangs low, ears droop, slow sad sigh | 0-12, 120 | OK (subtle; head bowed from frame 4) | free behaviour at hunger/joy < 1 heart and for the warning phase when the dog stands; hold 4..12 looping 6..12 |
| `pejsek_grimace.h` `PEJSEKGRIMACE` 28x63, 13 fr, cx 14.5 | `med_grimace` / `58e7c8b9-0061-453e-8519-a75d8f56e29b` | opens mouth for the medicine spoon, closes it, scrunches the face, shakes the head, tongue out | 0-12, 100 | OK | `SC_MED` instead of `DOGBOWL` 12..17: 1..3 mouth open (spoon arrives), 4..12 grimace |

### Four-legged Pejsek (Pejsek 4legs v3 `1049cda2-...`, south, 92x92 canvas)
| Header (size, frames, cx) | Folder / animation id | Prompt (shortened) | Frames, flags, ms | Quality | Suggested firmware use |
|---|---|---|---|---|---|
| `dog_fetch.h` `DOGFETCH` 53x43, 13 fr, cx 25.5 | `fetch_pick_b` / `532ca8cc-a6e1-4970-9868-8ba3a5bfb66b` (1st try `fetch_pick` `1bdbc59e-...` messy paws: rejected) | head and neck lower to a small white ball on the floor, grabs it, lifts the head with the ball in the mouth | 0-12, 100 | with reservation: the ball in the mouth (frames 10-12) is a small dark/white blob; the floor ball (1-3) is a white square | trick "aport" (`sTrick(2)`): dog gallops to the ball, plays 0..12 at the ball (ball drawn by code until frame 3, then from the sprite), gallops back with the ball by code at the mouth |
| `pejsek_roll.h` `PEJSEKROLL` 67x69, 17 fr, cx 28.5 (bottom pad 1..11: the dog is on its back / flying in the middle) | `roll_over` / `8507cdac-69a3-47e4-8aff-203e65dc3d90` | drops on its side, rolls on the back, legs kicking, rolls side to side, flips back on its feet | 0-16, 100 | with reservation: frames 3-5 tumble in the air (odd but readable), 7-12 have scrappy shading dots | `SC_WALK_REWARD` (instead of `PEJSEKJUMP`), also a joy idle |
| `pejsek_stretch.h` `PEJSEKSTRETCH` 58x43, 13 fr, cx 27.5 | `stretch_yawn` / `4e933569-f4e0-43c4-99a0-1ab29c741165` | play-bow stretch with a wide yawn, back to standing | 0-12, 100 | OK | free behaviour (QUAD session, ~5 %) and `SC_WAKE` (after `LIEUP`/`RISE`); loop-less one-shot, starts and ends standing |
| `pejsek_shake.h` `PEJSEKSHAKE` 56x42, 13 fr, cx 27 | `shake_off_c` / `a43a1c8c-6f3a-4f0a-8554-6b3d252af817` (**pixminimax**, 1 gen; the two v3 tries `1b0720a6-...` = dog rears up on hind legs + grey blob, `0fbe7eb9-...` = pinned end, dust specks: rejected) | stands planted, head and torso twist quickly left/right like a wet dog | 0-12, 90 | with reservation: a mild shake (mostly head + ears) | free behaviour in a QUAD session; after the Kopani dig; frames 3..11 = shaking |
| `dog_paw.h` `DOGPAW` 57x48, 13 fr, cx 29.5 | `paw` / `03bd1a69-2d24-44cb-b213-8fee6e0b5b4c` (start+end pinned to `sit` raw frame 8) | sits, lifts one front paw to offer a handshake, tail wags, lowers it | 0-12, `--keep-largest` (removes a floating drop/bubble above the head in frames 3-8), 100 | OK | optional 4th trick "packa" (needs `tricksKnown`/`trickProgress[4]`, a design change); starts and ends in the `DOGSIT` hold pose, so play `SITDOWN` -> this -> `SITUP` |
| `dog_sadsit.h` `DOGSADSIT` 51x44, 13 fr, cx 26.5 | `sad_sit_b` / `2a6b1b87-0b35-4f08-b0e1-4ca5b6d8aa43` (start+end pinned to `sit` frame 8; 1st try `sad_sit` `42f84ae1-...` lay down flat: rejected) | sits, lowers the head to the floor, stays sad, lifts it again | 0-12, 120 | OK | `SC_WARN_ENTER` / warning phase (waiting at the door, instead of the last `DOGDOWN` frame): `SITDOWN` -> loop 4..9 |
| `pejsek_qscratch.h` `PEJSEKQSCRATCH` 50x44, 13 fr, cx 26.5 | `quad_scratch_b` / `f6143556-c0d5-4eee-8363-606d23da2b4c` (start pinned to `sit` frame 8; the 1st try `quad_scratch` `ed511e17-...` only wagged the tail: rejected) | sitting, raises a leg to the ear/neck and scratches fast | 0-12, 100 | with reservation: a paw covers the face (reads like scratching/washing the head, the hind leg is not clearly visible) | QUAD session after `SITDOWN`: play 3..12 once or twice (loop 7..12), then `SITUP` |
| `pejsek_tailchase.h` `PEJSEKTAILCHASE` 56x42, 17 fr, cx 26.5 | `tail_chase_c` / `f15fccc8-25f8-4010-8da8-ebfd7c09c3b0` (**pixminimax**, 1 gen; the v3 tries `ca0f9718-...` / `900cabdc-...` made an upright C-shaped dog: rejected) | stays on four legs and turns around in place after its own tail | 0-16, 100 (frame 16 == frame 0, play 0-15 when looping) | with reservation: reads as turning round in place (rear view in 4..12), the tail bite itself is not visible | free behaviour (rare, ~3 % in a QUAD session) |

### Kocicka v1 (state "Relaxed idle 2" `2c9bfe1e-...`, west, 88x88 canvas)
| Header (size, frames, cx) | Folder / animation id | Prompt (shortened) | Frames, flags, ms | Quality | Suggested firmware use |
|---|---|---|---|---|---|
| `kocicka_wbundle.h` `KOCICKAWBUNDLE` 45x60, 8 fr, cx 21 (bottom pad 1..3) | `cat_walk_bundle` / `e9459c22-2392-4017-a7c4-1c35af16e16b` (8 fr, `keep_first_frame=false`) | walking left with a bundle on a stick over the shoulder | 0-7, `--whiten`, 100 | OK (bundle swings; loop closed) | `SC_WARN_ENTER` (cat walks in with the bundle, replaces `CATWALK` + `carriedBundle`), `SC_LEAVE` |
| `cat_sad.h` `CATSAD` 45x60, 9 fr, cx 21 | `cat_sad_b` / `29da0e87-15ad-43fa-8d78-746203393d0f` (1st try `cat_sad` `4de92134-...` only bent forward: rejected) | head bows deep, shoulders slump, arms limp, tail hangs | 0-8, 140 | OK | warning scene (cat standing at the door: play 0..4 once, loop 5..8) |
| `cat_unpack.h` `CATUNPACK` 56x60, 13 fr, cx 27 | `cat_unpack` / `24018413-6345-4003-852d-5f876a003938` | crouches, unties a small cloth bundle on the floor, cloth falls open, looks up, stands | 0-12, `--whiten`, 100 | OK (the bundle is a small blob on the floor in frames 1-12; the cat leans over it at x ~ 5..15 of the sprite) | `SC_UNPACK` instead of `drawSparkle` (cat at the bundle position) |
| `kocicka_box.h` `KOCICKABOX` 53x63, 8 fr, cx 23.5 (bottom pad 1..6: legs stretch while walking) | `cat_carry_box_b` / `2c48decf-f0ff-4ec0-bd1f-d99bcdf84a45` (start+end pinned to the box frame of `cat_carry_box` `329128d1-...`, whose first 3 frames had no box: rejected) | walks left carrying a cardboard box in both arms | 1-8 (frame 0 == frame 8), 100 | with reservation: the legs are long/stretchy | `SC_STAGEUP` (cat carries the new furniture in; replaces `CATWALK` + `drawBox`) |
| `cat_openbox.h` `CATOPENBOX` 67x59, 10 fr, cx 34.5 | `cat_open_box` / `ea095886-6dc8-4387-96df-0973bef7e89a` | puts the box down and opens the flaps, looks inside happily | 3-12 (0-2 = cat standing without the box + a translucent box), `--whiten`, 100 | OK (the box is a white shape with dark edges; frames 3-12 start with the box already on the floor, so cut from `KOCICKABOX` to it with the box by code) | `SC_STAGEUP` after the carry: put down + open, then the new furniture appears |
| `cat_spoon.h` `CATSPOON` 50x61, 9 fr, cx 28.5 | `cat_med_spoon_b` / `8013436c-ca15-4348-aabe-1abdd6c60015` (1st try `cat_med_spoon` `b11a0fed-...`: spoon like a racket + dark blob in frame 1: rejected) | holds a small spoon, leans forward and stretches the arm out | 0-8, 120 | OK (the spoon is a thin line with a round end) | `SC_MED`: cat gives the medicine (frames 4..8 hold), then `PEJSEKGRIMACE` |
| `kocicka_sit.h` `KOCICKASIT` 44x47, 13 fr, cx 21.5 | `cat_sit_idle_b` / `c039e62c-e140-4f55-a2da-44df7629fc4a` (start+end pinned to `cat_sleep` raw frame 4 = sitting; the 1st free try `cat_sit_idle` `5fa322e6-...` stood up: rejected) | sitting relaxed, tail sways, blinks, once licks a paw (red tongue -> grey) | 0-12, 120 | OK (sits on invisible chair, thighs forward) | stage 3: cat on the chair in the room (loop 0..12, tail sway), draw the chair outline behind; bottom pad 1 = seat bottom at floor-ish, shift by chair height in `room.cpp` |
| `kocicka_toss.h` `KOCICKATOSS` 67x63, 10 fr, cx 36 | `cat_toss_book_b` / `c0bb0185-de44-4193-adb9-3a3f5b8c1dd0` (1st try `cat_toss_book` `1bfdc496-...`: book appears from nowhere, arms in T pose: rejected) | picks up a book, swings it up and throws it above her head, arms up | 3-12 (0-2 = standing, no book), 100 | with reservation: the book stays in the raised arm (frames 8-12 are a long thin rectangle), it is not released | Vez (cat variant): frames 3..8 = pick up + swing, release the code-drawn book at frame 8 (`HOLD_CAT`) |
| `kocicka_yarn.h` `KOCICKAYARN` 59x62, 14 fr, cx 28 | `cat_yarn_play` / `0bd87b75-d7b1-44f1-94e3-83dcde822a27` | bats a yarn ball with a paw, crouches, wiggles and pounces with both paws | 3-16 (0-2 = standing + a ball flying in from the top-left), 100 | with reservation: the ball is a grey hatched dot (renders as dithering), the middle frames 9-13 are the cat standing with arms folded | reward in Vez (cat) and Klubicko good ending instead of `KOCICKAJUMP` |

Notes for the wiring session:
- Each header is one range; loops/phases are suggestions (frame numbers are indices **inside the header**, i.e. after the `frames` range above was applied).
- `cat_*` bottom pad can be up to 6 px in `KOCICKABOX` (walking legs); the other sprites have the feet on the floor line with pad 1.
- Not done on purpose: wiring (`ANIMS[]`, `scenes.cpp`), build, flash, commit. `src/sprites/dog/dug_*.h` untracked files in the work tree belong to the user's parallel work, not to this batch.

## Kopani "Podzemi" small dog sprites (2026-11-12)
| Header | Source | Command |
|---|---|---|
| `src/sprites/dog/dug_walk.h` (`DUGWALK` 22x19, 8 fr) | `quad_walk/frames_processed` 0..7, scaled x0.4 (box filter) | `python3 tools/sprites/pixellab_to_xbm.py --scale 0.4 assets/animations/quad_walk/frames_processed DUGWALK src/sprites/dog/dug_walk.h 0-7 100` |
| `src/sprites/dog/dug_dig.h` (`DUGDIG` 23x18, 8 fr) | `dig/frames_processed` 0..7, scaled x0.4 | same with `dig/frames_processed DUGDIG src/sprites/dog/dug_dig.h` |
Previews (gif, sheets) in `assets/animations/dug_small/`. Standing pose = walk frame 3.

## Regeneration 2026-11-12 (after the user's review; NOT wired into the firmware)

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

Re-generated clips the user rejected / asked to fix (review page notes), 2+ variants each, as NEW headers `src/sprites/<dir>/<name>_v2.h`, `_v3.h`, ... (the originals are untouched).
Variant numbers = the Pixellab animation name suffix (`bark_v2`, `bark_v3`, ... in the character's animation list) and `assets/animations/<name>_vN/`. Mode: **v3** = `animate_character` v3, **pix** = pixminimax (usually better: it keeps props and outlines, v3 tends to redraw the character); `pinned` = `custom_start_frame_url` / `end_frame_url`.
Cost: ~55 generations (1901 -> 1846). Conversion as before: `.claude/skills/dog-animation/scripts/clean.py <raw> <processed>` (+ `tools/sprites/clean_extra.py --whiten` for cat props / `--keep-largest` for droplets), then `tools/sprites/pixellab_to_xbm.py <processed> <PREFIX> src/sprites/<dir>/<header>.h <frames> <ms>`; `cx` = `header_check.py` suggestion, bottom pad 1..2 unless noted. All sprites face left.
New helper scripts (new files, `tools/`): `shade_conv.py` (box/props rasterised by tone: >=170 lit, 140-170 checkerboard, 115-140 sparse grid; `conv(paths)` -> 1-bit frames), `hdr_io.py` (`save(name, PREFIX, frames, comment)` / `sheet()` header IO), `yarn_reg.py` + `yarn_compose.py` (compose `cat_yarn_v2`).
Animation ids: Pejsek v1 `6ce62cee-...` west, Pejsek 4legs v3 `1049cda2-...` south, Kocicka (state `2c9bfe1e-...`) west; the ids below are `<animation id>` as in the frame URLs.

| Clip | Variant -> header (size, frames, cx, ms) | Pixellab animation (mode) | Frames used / processing | Quality |
|---|---|---|---|---|
| **bark** (v1) | `bark_v3` -> `pejsek_bark_v3.h` `PEJSEKBARK3` 32x62, 12 fr, cx 17, 100 (**best**) | `dc4d90bf-de25-4f60-a434-99ca5c1ad803` (pix) "barking twice: head and snout thrust forward and up, mouth wide, body jerks back, snaps shut" | 0-11 (0,1 and 4-7 = open-mouth barks with teeth + red tongue, 2-3 / 8-11 closed) | OK: reads as two barks |
| | `bark_v2` -> `pejsek_bark_v2.h` `PEJSEKBARK2` 31x64, 12 fr, cx 15, 100 | `fd9fd37b-8bc5-40a9-a7c9-fc2f2188e80b` (v3) | 0-11 | with reservation: head tilts up, mouth open, still looks a bit like a yawn |
| **stretch** (4legs) | `stretch_v3` -> `dog_stretch_v3.h` `DOGSTRETCH3` 54x43, 16 fr, cx 26, 100 (**best**) | `4c2ed6b6-3b66-456b-8a66-5a5b52b94d70` (pix) "front paws slide forward, chest to the ground, rear end high, back arched, wide yawn, stands up" | 0-15: 0-1 start, 2-6 into the play bow, 7-12 held with the yawn (mouth open), 13-15 back up | OK: classic play bow + yawn |
| | `stretch_v2` -> `pejsek_stretch_v2.h` `PEJSEKSTRETCH2` 62x41, 16 fr, cx 30, 100 | `d38ec2b3-0ba9-4375-b138-9083fe37e249` (v3) | 0-15 | with reservation: long low stretch (hips only slightly up), less typical than v3 |
| **roll** (4legs) | `roll_v3` -> `dog_roll_v3.h` `DOGROLL3` 62x40, 16 fr, cx 31, 100 (**best**) | `ac617f1c-83cc-4286-abcc-21841c0e0250` (v3) "flops on its back, rubs on the floor, legs kicking, always on the ground, rolls back and stands" | 0-15; bottom pad 1..6 (lying) | OK: clean, no air tumble |
| | `roll_v2` -> `pejsek_roll_v2.h` `PEJSEKROLL2` 56x43, 16 fr, cx 27, 100 | `11d63d11-e3b2-4eb3-86e0-fae8ee338536` (pix) | 0-15 | with reservation: grey shading becomes a big hatched body; in the lying frames the dog floats ~20 px above the floor line (bottom pad 1..20) - needs a y offset |
| **shake** (4legs) | `shake_v7` -> `pejsek_shake_v7.h` `PEJSEKSHAKE7` 56x43, 12 fr, cx 27, 100 | `cd54e078-5730-4135-b334-d705275a9cb3` (pix, start+end pinned to the rotation `south`) "body shudders left/right, head, ears, cheeks flap" | 0-11; motion dashes around the body in frames 0,1,5,10 | **with reservation** (none of the 7 tries is a real full-body shake): head/ears wobble + motion lines, body only slightly |
| | `shake_v4` -> `pejsek_shake_v4.h` `PEJSEKSHAKE4` 55x42, 16 fr, cx 28 | `a1816064-4b30-4a8d-a248-c8d383b8d96e` (pix) | 0-15, `--keep-largest` (drops water droplets) | with reservation: head tilts + a few droplets |
| | `shake_v2` / `shake_v3` / `shake_v5` -> `pejsek_shake_v2.h` 55x42 cx 28 / `_v3.h` 59x44 cx 28 (`--keep-largest`) / `_v5.h` 63x42 cx 31, 12 fr each | `0f887652-bb05-42b9-a92a-f02b21d6e1fb` / `38da4d03-cae4-4ace-b42d-ccae85c22d37` / `6c97d947-4330-45d8-a76a-7dada66605d9` (all pix) | 0-11 | v2: mild twist; v3: head shake + droplets; v5: the dog turns 3/4 (reads more as turning round than shaking) |
| | not converted: `shake_v6` `8f6684eb-f56c-4045-89f7-9f81559b32c3` (v3: dog scratches a hind leg with water spray), `shake_v8` `5b55e0f2-7957-4384-9af3-cd5a2b1eefb7` (v3 pinned: dog rears up, red/blue sparks) | | | rejected |
| **tailchase** (4legs; the old `pejsek_tailchase.h` stays as the "turn round" clip) | `tailchase_v4` -> `dog_tailchase_v4.h` `DOGTAILCHASE4` 50x44, 16 fr, cx 25, 100 (**best**) | `e0dc6d6b-ece0-4746-b4e9-babdc2d41b17` (pix) "body curls into a C, head turned back to the rump, spins on the spot, paws shuffle" | 0-15 `--keep-largest` | with reservation: curled dog spinning, the tail bite is still not explicit but it reads as chasing the tail |
| | `tailchase_v3` -> `dog_tailchase_v3.h` `DOGTAILCHASE3` 53x47, 16 fr, cx 28 | `7c117b47-6039-4a2f-8e28-cc86cd7eb2e9` (pix) "nose reaches back to the tail, bites at it, then spins" | 0-15 | with reservation: similar, hunched/bear-like in the middle |
| | `tailchase_v2` -> `pejsek_tailchase_v2.h` `PEJSEKTAILCHASE2` 56x42, 16 fr, cx 27 | `328125a4-26c9-43d1-bf95-129b3dace5b9` (pix) | 0-15 | just turns round in place (same as the old clip) |
| **qscratch** (4legs sitting) | **no variant is good** - best guess `qscratch_v4` -> `dog_qscratch_v4.h` `DOGQSCRATCH4` 45x43, 16 fr, cx 22, 100 | `4df41aac-e2dc-4a5f-bec6-5a01b2da8d64` (pix, start pinned to `sit` frame 8) "hind leg raised, hind paw rubs the neck behind the ear" | 0-15 | rejected-ish: the dog sits in 3/4 view with a leg outline reaching up to the neck but frames 1-15 are almost static |
| | `qscratch_v5` -> `pejsek_qscratch_v5.h` `PEJSEKQSCRATCH5` 48x44, 16 fr, cx 24 | `54bb0906-98b8-4a46-a93f-20c68796318f` (v3, start+end pinned to `sit` 8) | 0-15 | a FRONT paw goes to the face (grooming) - exactly what the user disliked |
| | `qscratch_v2` -> `pejsek_qscratch_v2.h` 52x45, 12 fr, cx 28 / `qscratch_v3` -> `pejsek_qscratch_v3.h` 45x38, 10 fr (frames 2-11), cx 21 | `77b4b699-c3b2-4c7e-97ed-81509aa77791` (v3 pinned) / `ecdcb47f-fa27-4bca-a003-39e76c8bafe6` (pix pinned) | | v2: sits and waves a front paw (looks like "paw" trick); v3: sitting 3/4 view, scribbled leg lines, static |
| **grimace** (v1 upright, "bleh") | `med_grimace_v3` -> `pejsek_grimace_v3.h` `PEJSEKGRIMACE3` 30x65, 12 fr, cx 16, 100 (**best**) | `fc050c82-2da0-4918-9d78-56fcf22c76b7` (pix) "mouth stretched wide, very long tongue hanging far out, eyes squeezed shut, head jerks away and shakes" | 0-11 (0 = start, 1-11 = tongue hanging out of the open mouth; in 1-bit a white tongue shape with a dark outline) | OK: clearly visible "bleh" |
| | `med_grimace_v2` -> `pejsek_grimace_v2.h` `PEJSEKGRIMACE2` 46x65, 12 fr, cx 24 | `087d6876-bae3-499f-b703-ee385be148af` (v3) | 0-11 | with reservation: a long curly tongue that looks detached from the mouth |
| **cat wbundle** | `cat_walk_bundle_v3` -> `kocicka_wbundle_v3.h` `KOCICKAWBUNDLE3` 70x60, 8 fr, cx 35 (stick sticks out left, centre by the torso), bottom pad 1..3, 100 | `a763d34c-97db-4f52-a84d-7baa544b6308` (pix) "paw grips a long stick resting on the shoulder, sack hangs at the far end" | 0-7 `--whiten` | OK: the stick and the gripping paw are visible in every frame (thin 1-px line in 1-bit) |
| | `cat_walk_bundle_v4` -> `kocicka_wbundle_v4.h` `KOCICKAWBUNDLE4` 48x60, 8 fr, cx 22, 100 (shorter stick) | `12e763fd-08de-4653-8c52-6362be097e8f` (pix) | 0-7 `--whiten` | OK |
| | not converted: `cat_walk_bundle_v2` `3c68c22b-f79d-4a26-b84c-88ede6ccd002` (v3) | | | rejected: no stick in frames 0-1 |
| **cat toss** | `cat_toss_v3` -> `kocicka_toss_v3.h` `KOCICKATOSS3` 60x63, 10 fr, cx 32, 100 (**best**) | `d1c1a856-ca08-461c-b982-09a96d8bca4f` (pix) | 2-11 `--whiten`: pick up the red book 0-1, hold 2-6, swing up 7 (book above the head), **release: 8-9 paws up and EMPTY** | with reservation: the book is a white block (colour lost); the release is clear |
| | `cat_toss_v2` -> `kocicka_toss_v2.h` `KOCICKATOSS2` 62x62, 11 fr, cx 30, 100 | `185dbbed-686a-4cee-a085-f01ca9802905` (v3) | 1-11 `--whiten`: lifts a box-like book, frame 8-9 above the head, 10-11 empty hands | with reservation: the "book" looks like a box |
| **cat sit** (open eyes, head in profile) | `cat_sit_v2` -> `cat_sit_v2.h` `CATSIT2` 44x47, 12 fr, cx 20, 120 (**best**) | `ffab3be6-ad76-495a-97c7-9142d660c49b` (pix, start+end pinned to `cat_sit_idle_b` 0) "eyes open, tail sways, head stays in profile, tilts, glances, blinks once" | 0-11 | OK: head in profile all the time (eye dot visible, a blink in 5-6), tail sways |
| | `cat_sit_v4` -> `kocicka_sit_v4.h` `KOCICKASIT4` 49x47, 12 fr, cx 21, 120 | `e85f1960-5427-4834-82d8-bf4b79d134f4` (pix pinned) | 0-11 | with reservation: eye is a closed-looking line in every frame |
| | not converted: `cat_sit_v3` `363ef603-aa9e-4d56-8d10-1a08f200639a` (v3 pinned) | | | rejected: turns the face to the viewer in frames 4-9 (the artifacts) |
| **cat box** | `cat_carry_box_v4` -> `cat_box_v4.h` `CATBOX4` 55x61, 8 fr, cx 26, 100 | `16ddd782-1de3-4b90-b0b4-ae9532bebb97` (pix, start+end pinned to v2 frame 5) | 0-7, rasterised with `tools/sprites/shade_conv.py` (box = checkerboard/grid) | OK: normal legs, box held in both arms in front of the chest |
| | `cat_carry_box_v5` -> `cat_box_v5.h` `CATBOX5` 54x61, 8 fr, cx 26, 100 | `cc694fda-4050-4b7b-9e40-125dcdc0dd06` (v3 pinned) | 0-7, same | OK (slightly longer stride) |
| | `cat_carry_box_v2` -> `kocicka_box_v2.h` `KOCICKABOX2` 57x61, 4 fr, cx 29 | `b110a8e7-8927-4527-9124-f8abf68c91e9` (v3) | 4-7 only (frames 0-2 have no box, 3 = box appears) | partial: only 4 frames |
| | not converted: `cat_carry_box_v3` `3276413f-1d94-4917-9a6f-86e9c7b5703b` (pix) | | | rejected: no box at all |
| **cat yarn v2** | `cat_yarn_v2` -> `cat_yarn_v2.h` `CATYARN2` **68x65, 29 fr, cx 31** (the original `KOCICKAYARN` 59x62 cx 27/28: the crop is bigger because the in-betweens reach further; same floor line, bottom pad 1..2), 100 | 14 original frames (`cat_yarn_play` raw 3-16) + in-betweens from short pinned clips (Kocicka, pix 4 fr unless noted, `keep_first_frame=false`, start/end pinned to the neighbouring raw frames): `yarn_t3_4` `611e9ce5-5150-4590-988d-4508f6c50a65` (frames 0,1), `yarn_t7_8` `d566944e-ea18-4403-9c90-c00bed60772d` (0,1), `yarn_t8_9` `e9c11b57-ec5e-4153-9b93-3adc92faf4a0` (0,1), `yarn_t9_10` `e7a1bc78-5cbd-4af8-980d-2ca90e13c1f4` (0,1), `yarn_t13_14` `f2aa7d52-dcab-496d-81b7-e5fdeb0ab0c1` (1,2), `yarn_t14_15_b` `663fd97f-5a0b-4f97-9620-5a45250cd4af` (v3, 8 fr, frames 1,3,5; the pix 4-frame try `yarn_t14_15` `d00d572b-...` only copied the start pose), `yarn_t16_3` `44c1a502-4eb1-4ff8-bae0-d25d09aab8ad` (0,1 = loop closure after raw 16) | `python3 tools/sprites/yarn_compose.py` (aligns every in-between to the floor line of its neighbour: dy = bottom edge, dx = best silhouette overlap) -> `assets/animations/cat_yarn_v2/frames_raw` + `sequence.txt` (frame -> source); `clean.py`, `pixellab_to_xbm.py ... 0-28 100` | OK: silhouette overlap of neighbouring frames now >= 0.40 (was 0.24-0.38), loop closure 0.47 (was 0.24); the ball stays on the floor except in the drop (3->4) and the loop closure (16->3, ball in the paws) |

Not covered: `pejsek_qscratch` and `pejsek_shake` have no variant that satisfies the review (see above); `pejsek_roll_v2` needs a y offset. Frame lists for wiring: `assets/animations/<name>_vN/sheet_1bit.png` (1-bit contact sheet, frame number = index in the header).

### Cat walk with bundle, smooth version (2026-11-13): `kocicka_wbundle_v5.h`

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).
The user likes `kocicka_wbundle_v3` (stick + gripping paw visible) but "it does not look smooth". 8 in-between clips were generated (Kocicka, pix, 4 frames each, `keep_first_frame=false`, start + end pinned to the neighbouring frames of `cat_walk_bundle_v3` `a763d34c-97db-4f52-a84d-7baa544b6308`, 8 generations in total, 1 try each): `wb_t0_1` `aa962aa6-c41a-4871-8299-6f5a9e5139f7`, `wb_t1_2` `31066a01-aaf4-427c-93d5-bc0650da8f38`, `wb_t2_3` `8f28107e-48ce-4ea9-a8a0-183edcd684f8`, `wb_t3_4` `8e868158-ffe0-43c0-8c97-65388c59fea2`, `wb_t4_5` `7cb70ea6-8cbe-429f-ba55-e71f325e53fd`, `wb_t5_6` `21625141-9574-40d6-90e4-98f3b3018c01`, `wb_t6_7` `d2e04e32-56d7-400a-81e6-4a5689575143`, `wb_t7_0` `f479840e-7ca6-4c2d-9eb8-4f20752f42b9` (loop closure 7 -> 0; their canvases are 100-104 px wide).
`python3 tools/sprites/wbundle_compose.py` picks for every transition the generated frame with the best min(IoU to the previous, IoU to the next original frame), registers it to the original (floor line = lowest pixel, dx = best silhouette overlap) and writes `assets/animations/cat_walk_bundle_v5/frames_raw` (16 frames: orig0, inb0_1, orig1, inb1_2, ...) + `sequence.txt` (frame -> source). Then `clean.py`, `clean_extra.py --whiten`, `pixellab_to_xbm.py ... KOCICKAWBUNDLE5 src/kocicka_wbundle_v5.h 0-15 60`.
Header `KOCICKAWBUNDLE5` **70x60, 16 frames, cx 35, bottom pad 1..3** = the same size, crop and cx as `KOCICKAWBUNDLE3`; suggested 60 ms per frame (one cycle ~ 1 s, like v3 at 120 ms).
Silhouette IoU of neighbouring frames: before (v3, 8 fr) 0.81 0.81 0.77 0.70 0.88 0.76 0.76 and **loop 7->0: 0.51** (min 0.51); after (v5, 16 fr) 0.84 0.85 0.90 0.84 0.91 0.83 0.81 0.79 0.92 0.94 0.85 0.83 0.83 0.83 and **loop 0.64 / 0.65** (min 0.64, the loop closure is split into two steps). The stick / sack (coloured pixels in the raw frames) are present in every frame (267-289 px each).

### Round 3 (2026-11-13): grimace v4/v5, bundle walk v6, friendly bark v4/v5, yawn

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).
Cost 35 generations (1838 -> 1803). New helper scripts (new files): `tools/sprites/pin_compose.py` (compose a clip from pinned mini clips, aligned to a reference frame by floor line + lower-body overlap), `tools/sprites/stride_profile.py` (stride width per frame of a side-view walk).
**Key-frame workflow** (grimace, bark): take the neutral standing frame (`bark_v3` raw frame 3, 92x92), edit it with `edit_image_pro_flash` (5 generations each, 92x92, text method) into the key pose, host the result (the no-auth `https://api.pixellab.ai/mcp/images/<job id>/download` URL works as a pinned frame), animate neutral -> key -> neutral with pinned start/end (pix, 4-8 frames per clip) and compose with `pin_compose.py` / a plain copy. Key frames and previews: `assets/animations/grimace_key/` (`key1.png` = grimace seed 1, `key2.png` = grimace seed 7, `bark_key3.png` = bark seed 3, `bark_key11.png` = bark seed 11).

**1) `pejsek_grimace` ("bleh") - why v2/v3 did not work.** Looked at `med_grimace_v2/v3` and the original: (a) the head is only ~12-14 px wide in the 64 px sprite, so the face detail (squeezed eyes, wrinkled nose) vanishes in 1 bit; (b) in v3 the tongue hangs *down along the white chest*, so in 1 bit it is white on white and only a thin outline survives - it does not read as a tongue; in v2 it is a detached curly ribbon; (c) the body does not react (no lean back / head shake), so it reads as "mouth open", not as disgust. Fix: the tongue must stick out **forward / to the left into the empty background** (white shape with a dark outline against black), be as long as the head, and the whole head + body must move.
Prompt for the key frame (edit of the neutral frame): "mouth stretched wide open and a HUGE long pink tongue sticks far out straight forward to the left and curls down in front of the face, clearly away from the chest so the tongue is surrounded by empty background, eyes squeezed shut, nose wrinkled, head tilted slightly back. Keep the same dog, size, pose and style." (v5 key: "very long thick red tongue stretches forward, as long as the whole head, rounded tip, eyes two thin lines, scrunched nose, head thrown back").
Clips (all pix, 8 frames, `keep_first_frame=false`, v1 west): `gr4_a` `0eed41a4-cdd3-42ee-a064-35de01126180` (neutral -> key1: "jerks its head up, mouth wide, very long tongue shoots out forward and curls down, eyes squeeze shut, nose wrinkles, body leans back"), `gr4_h` `677fef25-0c64-4670-86b7-5886eef822cc` (key1 -> key1: "the head shakes quickly from side to side, the body leans back and trembles, the tongue wobbles and swings, legs still"), `gr4_b` `34aaa02a-6f7d-4874-bcf3-8224a90f9ce1` (key1 -> neutral: "pulls the tongue back, closes the mouth, opens the eyes, straightens up"); v5 the same with key2: `gr5_a` `35ea2ad0-b312-42f8-a93b-fc4b7a0fd651`, `gr5_h` `3650dc12-4fd0-44b7-8786-ecac54917d8f`, `gr5_b` `2cb3ac43-4031-4cda-8471-c0729d4c99b2`.
| Header | Size, frames, cx, ms | Frames | Quality |
|---|---|---|---|
| `pejsek_grimace_v4.h` `PEJSEKGRIMACE4` (**best**) | 43x67, 26 fr, cx 24 (the crop is wider than v3 30x65 because the tongue sticks out to the left: the body centre is 8 px further right, same floor line, pad 1..3), 80 | neutral, A 8, H 8, B 8, neutral; `--whiten` (pink tongue -> white shape with the dark outline) | OK: a big white tongue shape sticks out forward / down (about the length of the head), the head shakes, the body leans back and comes back |
| `pejsek_grimace_v5.h` `PEJSEKGRIMACE5` | 37x64, 26 fr, cx 20, 80 | same, `--whiten --lum-max 55` (red tongue) | with reservation: the tongue is a thin white stick, head turns more than it shakes |
Both start and end on the neutral standing pose (bark_v3 frame 3), so they can be chained before / after the idle. Sequence: `assets/animations/med_grimace_v4/sequence.txt`.

**2) `kocicka_wbundle_v6` - the full two-step cycle.** Why v3/v5 felt "half a step missing": `cat_walk_bundle_v3` contains only ONE stride per cycle then standing (stride width per frame 14 17 22 18 **0 0 0** 17, i.e. a single peak and three standing frames); v5 just interpolated that. New clip (a): `wb_full_a` `d1b04ada-17c5-4f16-b31d-afeb52e84e52` (pix, **16 frames**, start AND end pinned to v3 frame 0, 2 generations): "a full walking cycle of two steps seen from the side: first the near leg steps forward, then the far leg steps forward and passes the other leg, both legs swing equally through the whole cycle, the pole with the sack rests on her shoulder and her hand holds the pole, the pole is visible in every frame, loops seamlessly" (the sprite faces left, like all clips; the firmware mirrors it). Variant `wb_full_b` `fc5f16db-e704-417a-be46-ad9457d1f09c` (v3 mode, 3 gen) has four short stride peaks (17 0 0 18 20 0 0 16 17 0 0 18 20 0 0 14) = too jittery, not converted.
`kocicka_wbundle_v6.h` `KOCICKAWBUNDLE6` **68x60, 16 frames, cx 34, bottom pad 1..2** (v3: 70x60 cx 35), 70 ms, `--whiten`, frames 0-15 of `wb_full_a` unchanged (`assets/animations/cat_walk_bundle_v6/`).
Measured with `tools/sprites/stride_profile.py`: v6 = **15 21 22 19 14 0 0 0 | 15 20 20 17 12 0 0 14** = two stride peaks (22 and 20 px) separated by passing frames, i.e. two steps per cycle (v3: one peak 22, then standing). Silhouette IoU of neighbouring frames 0.77-0.91, loop closure 15->0 = 0.89; stick + sack (coloured pixels) present in all 16 frames (251-276 px). Honest limit: in a side silhouette the near and far leg cannot be told apart by this measure, so "left foot then right foot" is inferred from the two equal strides, not proven pixel-wise. Not done: option (b) (hand-built cycle from `cat_walk`) because (a) worked; `kocicka_wbundle_v7` does not exist. Quality: OK (hand, pole and sack visible in every frame; the pole is a thin line in 1 bit).

**3) Friendly bark, `pejsek_bark_v4` / `_v5`.** What looked "very evil" in `bark_v3` (zoom: `assets/animations/bark_v3/zoom.png`): the head is thrown back almost vertically and the mouth gapes with a black interior and a jagged row of teeth, the eye is a squint under a brow line, and the open-mouth head is a different shape (long pointed snout) from the neutral one (blunt snout) - it reads as a roar / snarl. `bark_v2` is the same pose slowly = a yawn.
Fix: friendly puppy bark = head stays level, mouth opens a bit with a pink tongue and NO teeth, eyes wide open, ears perked, body hops. Key frames (edit of neutral `bark_v3` f3, 5 gen each): seed 3 "bark happily like a friendly puppy: head level facing left, mouth open in a small round happy woof with a pink tongue inside, no teeth, eyes wide open round and bright, ears perked up"; seed 11 "says haf cheerfully: snout lifted slightly, wide friendly bark with a small pink tongue, no fangs, big open friendly eyes, eyebrows raised, both ears up". Clips (pix, 4 frames each, pinned): `bark4_open` `9d02f82b-37c2-40bc-b82c-dbf8086a2ef4` / `bark4_close` `8012f79e-4eb1-41fc-b596-be792bb56c27` (key seed 3), `bark5_open` `770cbd82-7590-472c-bc34-a5c4538de2e2` / `bark5_close` `1d8dcc6e-837d-4ecc-94f7-0fdff8377742` (key seed 11); prompts: open "perks up its ears, lifts its head a little (v5: tips its snout up), opens its mouth for a quick cheerful friendly woof, the body hops slightly forward, eyes wide open and bright, no teeth, happy puppy bark", close "closes its mouth after the woof, ears relax, the body settles back from the little hop".
Composition (`tools/sprites/pin_compose.py`): neutral, open, close, open, close, neutral = two barks "haf haf", 18 frames, `--whiten`, 90 ms.
| Header | Size, frames, cx | Quality |
|---|---|---|
| `pejsek_bark_v5.h` `PEJSEKBARK5` (**best**) | 29x67, 18 fr, cx 15 (bark_v3: 32x62 cx 17) | OK: perky ears, mouth opens with the tongue visible, no teeth; friendly. The dog looks slightly different from the original (black nose, pink inner ears) |
| `pejsek_bark_v4.h` `PEJSEKBARK4` | 27x65, 18 fr, cx 13 | with reservation: very small mouth opening, the bark is subtle |
**`dog_yawn.h` `DOGYAWN`** = `bark_v2` unchanged (`fd9fd37b-8bc5-40a9-a7c9-fc2f2188e80b`, 31x64, 12 frames, cx 15, 100 ms; the bitmap is byte-identical to `pejsek_bark_v2.h`, only the prefix differs; previews `assets/animations/bark_v2/yawn_*`): the head tilts up and the mouth opens slowly = **idle yawn** for free behaviour (boredom / sleepy), the morning wake-up (`SC_WAKE`, together with the stretch) and as a hint before the dog goes to sleep. Use it in a short non-looping one-shot.

## Skeleton pilot 2026-11-13

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).
Pilot of Pixellab **skeleton v3** (`animate_character(mode="skeleton-v3")` with `poses`/`move`, and `animate_with_skeleton_v3` with hand-made COCO-18 keypoints). 6 jobs x 3 generations = 18 + 0.2 for 2 `estimate_skeleton` calls (balance 1803 -> ~1785 for this pilot; the account balance dropped further because other jobs ran in parallel). All headers are NEW files, nothing is wired into the firmware. Generated frames are downloaded without auth from `https://api.pixellab.ai/mcp/images/<job id>/download?index=N` (works for character-animation jobs too), then `clean.py` (+ `tools/sprites/clean_extra.py --whiten` where there is a coloured tongue / prop), `tools/sprites/pixellab_to_xbm.py`, `header_check.py`. Folders `assets/animations/<clip>/` (`frames_raw`, `frames_processed`, `preview_color*`, `preview_1bit.gif`, `sheet_1bit.png`, `keypoints.json` = the exact input sent).
Two ways to drive it:
- **(a) `animate_character` skeleton-v3 on the stored character**: no keypoints, the free first call (no `move`/`poses`) returns the pose format; you write `poses` (per frame: `pelvis`, `hips`, `chest`, `lean`, `head [turn, nod]`, hands, feet) or name a `move`. Uses the character's rotation image (64 px canvas, comes back 96x96) as reference. `template_animation_id` (walking...) also exists. The reference is always the *stored* rotation - a prop (stick, bundle) cannot be added -> unsuitable for the cat with the stick.
- **(b) `animate_with_skeleton_v3`**: any reference PNG (<=256 px, upload via `get_upload_url`), `first_frame_keypoints` = `estimate_skeleton` of that PNG (0.1 gen, job + read), `keypoints` = 3-15 frames of all 18 joints (x/y fractions 0-1), `description` (look, incl. props), `action`, `direction`, `view` ("side"), `template_id` (depth, mannequin). Output frame size = reference size (92x92 / 104x88). The reference frame itself is NOT returned (N keypoint frames -> N images).
Keypoint scripts (scratchpad, formulas are in `keypoints.json`): head-thrust offsets applied to NOSE/EYES/EARS/NECK/shoulders per frame (bark_s2, grimace_s2), alternating foot sweep + lift + body bob (wbundle_s1).

| Clip | Header (size, frames, cx, ms) | Job / animation | Input | Result |
|---|---|---|---|---|
| **bark** (a) | `pejsek_bark_s1.h` `PEJSEKBARKS1` 40x62, 12 fr, cx 22, 100 | job `12b33207-ea78-4f7f-b81d-9bff635e898b`, anim `dab68d98-19d5-47d5-98f8-ef29ad40d34e` (`bark_s1`), `assets/animations/bark_s1/` | poses: lean back/forward -10..+16, head nod up -14..-16, pelvis forward 0.04-0.05, two barks (`keypoints.json` = poses) | with reservation: head + mouth open 2x clearly (frames 0-3, 6-8), identity ok (snout, ear, tail) but the model draws its own posture: arms bent in front of the chest (different from the neutral pose), body thicker, strong lean |
| **bark** (b) | `dog_bark_s2.h` `DOGBARKS2` 34x65, 12 fr, cx 18, 100 (drop frame 11 or use 0-10: it ends with the head up and mouth open) | job `948a74db-6127-47d8-bb82-284eed973d01`, `assets/animations/bark_s2/` | reference = `bark_v3` frame 3 (neutral, 92x92), `estimate_skeleton` job `f16264e0-8dad-485b-bd7e-2603b8e7c4d6`, 12 keypoint frames: head thrust factor `H = -0.3 .5 1 .6 0 -.3 .5 1 .6 .1 0 0` (nose dx -0.07 dy -0.05 per unit, neck -0.035, shoulders -0.02), seed 7 | **OK, best**: the body and legs stay frozen exactly as in the reference, the head keeps its shape (blunt snout, ear) and moves forward/up on the keypoints; the model opens the mouth by itself on the peaks (frames 2, 7, 11; frame 6/10 half) but not exactly on the beat |
| **cat walk with bundle** (b) | `kocicka_wbundle_s1.h` `KOCICKAWBUNDLES1` 66x61, 12 fr, cx 32, 70 | job `f68353d8-b94e-4e8c-b331-1e3d8d7a9cc1`, `assets/animations/wbundle_s1/` | reference = `cat_walk_bundle_v6` frame 0 (104x88), `estimate_skeleton` job `2cddbae3-c244-4b29-b0f9-2a47a76f8bd0`, 12 frames of one full cycle: ankles cx +- 0.0745 cos(phi), lift 0.06 on the swinging foot, knees halfway + forward bend, torso bob 0.012 at 2 phi, arms/stick fixed; description names stick, bundle, paw grip; seed 11 | **OK**: stick, gripping paw, sack, curled tail, face and fur are the same in all 12 frames (colours exact), legs follow the keypoints; `stride_profile.py` = `15 15 0 0 0 14 17 16 0 0 0 0` = two stride peaks per cycle (frames 0-1 and 5-7), i.e. two steps (left and right) in one 12-frame loop, frame 11 -> 0 closes. Small flaws: the passing frames 2-4 and 8-11 are less regular than the keypoints (the near/far leg cannot be told apart in the silhouette), stick is a thin 1-px line in 1 bit (as in all bundle clips) |
| **grimace** (a) | `pejsek_grimace_s1.h` `PEJSEKGRIMACES1` 33x62, 12 fr, cx 18, 100 | job `287829a7-8f08-4e07-b022-0c2f22d7bb9b`, `assets/animations/grimace_s1/` | poses: recoil (pelvis back, lean -14), head turn +-30 alternating (shake) on frames 3-8, return; description "recoils and shakes its head, mouth open with tongue out" | with reservation: mouth opens wide with a red tongue (model does it from the description), head tilts back and turns, but the dog again adopts the bent-arms posture of (a); the 1-bit tongue is a white blob inside a dark mouth; the last frames still have the mouth open (no neutral end) |
| **grimace** (b) | `pejsek_grimace_s2.h` `PEJSEKGRIMACES2` 27x63, 12 fr, cx 14, 100 | job `751b4c5c-0a2f-4b8c-9531-a00461cbaaf1`, `assets/animations/grimace_s2/` | reference = `bark_v3` frame 3, keypoints: head back (nose +0.05, -0.025), shoulders up 0.02, neck back 0.03, head shake +-0.035 in x on frames 3-9; description names mouth open + tongue out + eyes shut; seed 5 | OK/with reservation: body stable (exact reference), the dog leans back, long pink tongue out in frames 1-11 (frame 0 = neutral, so it chains before the idle); the head swings sideways only a little; in 1 bit the tongue becomes a small detached white shape (use without `--whiten` or draw it darker if needed); end frame is still "bleh", needs a short closing clip |
| **4-legged walk** (a, test) | NOT converted: `assets/animations/walk4_s1/` (96x96, 8 fr) | job `f01c5d2d-e892-4d4e-a899-77add42f5a8a`, character Pejsek 4legs v3, `move={"name":"walk"}` | the quadruped has its own skeleton ("dog" template; the free call shows `neck/nose/right hand = front right leg wrist`, hind legs = ankles) | poor: identity ok (head, ear, tail, body), but the front legs are drawn as bent "arms", the hind legs as dark grey stumps, steps do not read as a trot (frames 4-7 odd bent limbs) |

### Findings
- **Does it keep the shape of the character?** Yes - clearly better than text-prompted v3/pixminimax. With a neutral standing reference and keypoints (route b) the body, legs, tail and outline stay pixel-stable and the head keeps its shape in every frame (bark_s2, grimace_s2); the cat with stick + bundle keeps all colours and props. Route (a) (stored rotation + `poses`) redraws the character in its own posture (arms in front) and the identity is only "roughly" kept.
- **Does it keep the pose?** Yes for limbs/head: the head/neck offsets arrive 1:1; the cat's legs alternate (two steps per cycle). Timing of what the skeleton cannot control is not exact: the mouth opens on its own (and by the `description`), the tail and the ears are free.
- **Cannot do:** mouth/tongue/eyes (only via `description`, no timing), tail, ears, props that are not in the reference, nothing for quadrupeds that works well with COCO-18 humanoid joints (walk4_s1 poor), `estimate_skeleton` is humanoid-only (fine for the upright Pejsek and the cat).
- **Cost:** 3 generations for 4-14 frames (2 for 3 frames, 4 for 15), +0.1 per `estimate_skeleton`; ~2-5 min per clip, no key-frame editing needed.
- **Recommendation:** use route (b) for all upright full-body/limb motions with a good reference frame: walks (also with props - the best result), stands, small head/neck gestures (bark, shake head, nod, sneeze recoil), carrying a prop. For expressions with the mouth (bark, bleh) it is a good base for the body/head, the mouth comes from the description; combine with a short pix clip or `edit_image_pro_flash` key frame if the mouth must be exact. Not for the quadrupeds (Pejsek 4legs) - stay with pix / v3 there. The keypoint recipe is cheap to write in a script (offsets per joint x factor per frame) and reproducible (seed).

### Grimace round 4 (2026-11-13): `pejsek_grimace_v6` / `_v7` / `_v8` (NOT wired into the firmware)

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).
Goal after the rejection of v4 ("giant tongue") / v5 ("giant tongue even without outlines"): a **middle way** - readable "bleh", but a MEDIUM tongue (about a third to a half of the head length, ~5-7 px in 1 bit, always with the dark outline), the rest of the expression carried by the body and the face. The user does NOT want pixel edits of finished clips (no shortening of the tongue by hand), so everything is newly generated. Cost **38 generations** (balance 1799.8 -> 1746.8 incl. the parallel skeleton pilot, my part 38; 6 key frames x 5 + 6 clips x 1 + one 24-frame clip x 2).
**Analysis** (previous versions compared in `assets/animations/med_grimace_v4/sheet_1bit.png`, `med_grimace_v5/sheet_1bit.png`, keys in `assets/animations/grimace_key/keys.png`): the neutral dog's head is ~14 px long (snout to back of the skull, bark_v3 frame 3, rows 16-30 of the 92x92 canvas). Tongue measured in the raw colour frames (pink / red pixels, bounding box w x h, diagonal): **v4 19 x 10 = 21 px (1.5x the head!), v5 20 x 6 = 21 px thin stick, v6 8 x 4 = 9 px (0.6x), v8 9 x 4 = 10 px**. Lit part in 1 bit is ~2-3 px shorter (outline). Other reasons for v4/v5 failing: the tongue is the only carrier of the expression, the face is lost in 1 bit.
**Key-frame workflow as in round 3** (`edit_image_pro_flash` of the neutral frame `assets/animations/bark_v3/frames_raw/w3.png`, 92x92, 5 generations each, the no-auth URL `https://api.pixellab.ai/mcp/images/<job>/download` is the pinned frame; key images + comparison in `assets/animations/grimace_key/r4_*.png`). 6 keys in 2 rounds, the 3 usable:
- seed 5 (job `830cd67e-f16e-43f8-801f-8663f81ec20b`, **key for v6 and the end of v8's idea**): "Dog tasting something horrible, side view: head tilted back, the visible eye is squeezed shut into a thick black chevron '>' shape, deep wrinkles on the nose, mouth gaping wide open as a dark rectangle and a SHORT broad pink tongue (about a third of the head length, with a dark outline) hangs out forward over the lower lip, ears pressed flat back, shoulders hunched up high, whole body flinching and recoiling. Keep the same dog, same size, white body with black outline, same pixel art style and canvas." Result: squint eye visible, hunched shoulders, tongue ~8 px.
- seed 6 (job `15af0113-d0f2-4009-be70-3f6ecc1d00ef`, **key for v7 "fuj", closed mouth**): "Dog after swallowing bitter medicine, side view: head pulled back, both eyes squeezed shut as thick black lines, deep nose wrinkles, tight closed mouth stretched into a downward curved grimace with the lips pulled back and the cheeks sucked in, a big drop of sweat next to the head, ears flat back, shoulders hunched up to the neck, body shrinking away. No tongue. ..."
- rejected keys: seed 1 `f051f51a-...` (black open mouth, tongue only a small drop down, no eyes, paws up), seed 2 `5e893f00-...` (closed mouth "yuck" without a readable face), seed 3 `8ba08f14-...` (clean head-back bleh, tongue 8 px, but no eye), seed 4 `ef94d783-...` (head tipped too far back, round eye dot).
**Clips** (Pejsek v1, west, **pixminimax**, `keep_first_frame=false`, start AND end pinned; 1 generation per 8-frame clip, 2 for 24 frames):
| Variant | Clips (animation id) | Prompts |
|---|---|---|
| v6 | `gr6_a` `45c0187c-778e-4420-9b4c-f439b70bfe4a` (neutral -> key seed 5), `gr6_h` `c9b8f60f-58fb-4178-8b2d-df70e09d9a5c` (key -> key), `gr6_b` `66301b9c-d6ec-4623-aea1-d4f13030e198` (key -> neutral) | a: "the dog flinches from a bitter taste: it jerks its head back and up, squeezes its eye shut into a squint, the mouth gapes wide open and a short pink tongue sticks out forward, the shoulders hunch up, the body leans back"; h: "the dog shakes its head quickly from side to side two or three times in disgust, the eye stays squeezed shut, the mouth stays wide open with the short tongue out, the shoulders stay hunched up, the whole body shudders slightly, the legs stay still"; b: "the tongue goes back in, the mouth closes, the eye opens, the shoulders drop, the head comes forward and the dog relaxes and straightens up into a normal standing pose" |
| v7 | `gr7_a` `6da5ac62-205b-4c00-85f8-793a559acad8` (neutral -> key seed 6), `gr7_h` `ed2fe8e7-786c-4dc5-819a-614a1ab20c11`, `gr7_b` `725c8a6f-e048-429c-9b93-6ef2e58caa71` | a: "the dog recoils from a bitter taste: the head pulls back, the eyes squeeze shut, the nose wrinkles, the closed mouth pulls into a downward grimace, the shoulders hunch up, the body shrinks away"; h: "... shakes its head quickly from side to side two or three times in disgust with the face scrunched up, the eyes stay shut, the mouth stays closed and grimacing, the shoulders stay hunched, the body shudders, a sweat drop wobbles, the legs stay still"; b: "the face relaxes, the eyes open, the nose smooths out, the shoulders drop, the head comes forward and the dog straightens up into a normal standing pose" |
| v8 | `gr8_full` `0e5fa178-c980-4e45-88d6-a68ab7072c6c` (**one 24-frame clip, no key frame**, start + end = neutral) | "the dog reacts to a bitter medicine in one smooth move: first it gulps, then the head jerks back and the shoulders hunch up, the eye squeezes shut, the mouth opens wide and a short tongue sticks out forward (bleh), then the head and the whole upper body shake side to side two or three times, then the tongue goes in, the shoulders drop and the dog stands up straight again" |
Composition (`tools/sprites/pin_compose.py med_grimace_vN assets/animations/bark_v3/frames_raw/w3.png 92x92 <clips>`): neutral, clips, neutral = **26 frames** (a 8 + h 8 + b 8 for v6/v7; 24 frames of gr8_full for v8), sequences in `assets/animations/med_grimace_vN/sequence.txt`. Processing: `clean.py`, `clean_extra.py --whiten` (v7, v8 also `--keep-largest`: removes the sweat drops / specks, which are only 1-2 px specks in 1 bit), `pixellab_to_xbm.py ... DOGGRIMACEN src/pejsek_grimace_vN.h 0-25 80`.
| Header | Size, frames, cx | Tongue (raw) | Quality |
|---|---|---|---|
| `pejsek_grimace_v6.h` `PEJSEKGRIMACE6` (**best "bleh"**) | 32x62, 26 fr, cx 17, bottom pad 1, 80 ms | 8-9 px, outline kept (white blob with a dark edge, dark open mouth) | OK: head thrown back, mouth gapes as a dark gap, squint eye visible as a dark chevron, shoulders hunched, head shakes 2-3x while the mouth stays open; ends cleanly on the neutral pose. Reservations: frame 1 (first generated frame) leans the whole dog; the tongue in 1 bit is small - it reads as "mouth open, tongue out" |
| `pejsek_grimace_v7.h` `PEJSEKGRIMACE7` ("fuj", closed mouth) | 31x62, 26 fr, cx 16, bottom pad 1, 80 ms | none | with reservation: wrinkled snout, narrowed eyes, face scrunch is readable in 1 bit and the body shrinks away, but it is a subtle "fuj", not an unambiguous bleh; use as the second grimace type (swallow, then bleh) |
| `pejsek_grimace_v8.h` `PEJSEKGRIMACE8` (swallow + bleh in one) | 35x64, 26 fr, cx 19 (suggested by `header_check.py`; the dog wanders ~2 px), bottom pad 1, 80 ms | 9-10 px | with reservation: nice story (gulp with the head bowed in 1-4, bleh 5-18, relax 19-24), but in 1 bit the tongue merges with the white head (`--whiten`), only the dark mouth gap shows; some frames have specks next to the head |
**Not drawn in the clips**: the little "brr" lines. v6/v7 prompts asked for grey shake lines / a sweat drop in the key and the clips, but only v7 produced a drop (removed with `--keep-largest`); recommended to add 2-3 short lit ticks beside the head from code in the firmware (frames 7-17 of v6) - it is a background overlay, not a pixel edit of the clip. `cx` values are body-centre positions as in the other grimace headers (v4 cx 24, v5 cx 20, v3 cx 16). Recommendation: **v6** for the "bleh" scene; optionally v7 first (gulp / "fuj") and v6 after it.

### Skeleton pilot, round 2 (2026-11-13): grimace s3 / s4 (less head shaking, clearer "bleh")

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).
User feedback: `pejsek_grimace_s2` is better than the earlier tries but "too much head shaking"; v6/v7/v8 rejected. Same recipe as s2 (route b: reference = `bark_v3` frame 3 uploaded as `upload:d184b908-...`, keypoints derived from the neutral `estimate_skeleton` result, seed 5, `description` with the tongue length "about a third of the head length"), keypoints in `assets/animations/grimace_s3|s4/keypoints.json` (main clip) and `close_keypoints.json` (closing clip). Generator = scratchpad script (offsets x factor per frame). Cost 4 jobs x 3 = 12 generations + 2 x 0.1 (`estimate_skeleton` of the last frames).
Main clips are 10 frames: recoil 0.5 -> 1.0 (head back by 0.05, slightly DOWN +0.012, shoulders up 0.02), hold at 1.0 for frames 1-6, then back to 0.5. Because the model keeps the mouth as described for every frame, each variant gets a **closing clip** (6 / 5 frames, reference = last main frame, `estimate_skeleton` of it as `first_frame_keypoints`, linear interpolation of the keypoints to the neutral pose, description "calm neutral face with the mouth closed, no tongue").
| Variant | Header (size, frames, cx, ms) | Jobs | Change vs s2 | Quality |
|---|---|---|---|---|
| s3 | `pejsek_grimace_s3.h` `PEJSEKGRIMACES3` 27x62, 14 fr, cx 14, 100 | main `50a30c64-7eed-4e0b-8a49-cee8910481dd` (10 fr), closing `23d5b8f7-9541-4d97-8bb4-2e6b5c999cd4` (6 fr, only frames 0-3 used: the mouth closes in 2-3, in 4-5 the model opens it again); `assets/animations/grimace_s3/` (`sequence.txt`) | one clear recoil + hold (6 fr) with 2 small jitters of amplitude 0.014 (= 40 % of s2's 0.035), head goes back and down, medium tongue, slow return, ends with 2 frames of closed mouth | OK: calm, readable "bleh" (open mouth + short pink tongue in every hold frame); the jitter is hardly visible; frame 0 already has the mouth open (the model draws the description from the first frame), end frames 12-13 closed |
| s4 | `dog_grimace_s4.h` `DOGGRIMACES4` 29x62, 15 fr, cx 15, 100 | main `3e4bb2d4-6fb9-4dc3-bf10-4112a3b1f2e8` (10 fr), closing `e2a9bdce-793b-4b19-b8ac-b3b50dedcd9e` (5 fr, all used); `assets/animations/grimace_s4/` (`sequence.txt`) | no shaking at all; whole body leans back (hips back 0.02 and down 0.012, shoulders back 0.02, knees bent 0.015) + head back/down; then closing clip | OK, best: the knees bend and the body sways back, frames 0 and 9 have the mouth closed, 1-8 open with tongue, closing frames 10-14 all closed and the head straightens (ends in the neutral stance) |
Note: first frame of s4 and last frame of the main clip look like a closed mouth (the model sometimes closes it at the ends); in the 1-bit headers the tongue is a small white shape next to a dark mouth gap. Not wired.

## Mole (game Dig / Pouring, 2026-11-13) - rejected

- Pixellab character **Krtek v2 (Pouring)** `89ac3f12-dc18-4715-b668-455fd7fa23e5` (pro, black, walk template + shake v3), raw data `assets/animations/mole/raw/`. Headers and the conversion script deleted, replaced by the earthworm (below).

## Pouring: 1-bit characters drawn directly for the OLED (2026-11-13)

Pixellab `create_character` mode pro, quadruped, side view, palette `#000000`/`#ffffff` (draws 1 bit directly; pro always has a 32 px canvas, `size` 16/24 does not shrink the drawing, the character is ~30 px). Animations v3 with the same palette (template animations do not support the palette and spoil the drawing: the mole walked backwards, lost its snout).
Conversion: `python3 tools/sprites/pl_char_to_xbm.py assets/animations/<folder>/raw <animation> <PREFIX> src/sprites/<dir>/<file>.h` (lit = light opaque pixel, crop = bbox of the animation, anchor bottom centre); shrinking with `--scale` melts the drawing into a blob, do not use.

| Header | Character (id) | Animation | Use |
|---|---|---|---|
| `src/sprites/dog/dog_small_walk.h` DOGSMALLWALK 32x25, 9 fr | **Pejsek maly K (style I, head H)** `71ebd100-4347-4e9a-9887-b8a19b051946` (style_character_id = I, concept = H west) | `walk2` v3 "dog walking forward ... four long legs stepping" (fr 0 = standing, 1-8 cycle) | the dog in `sand_core.cpp` |

Rejected moles (raw data in `assets/animations/`): `mole_v3` Krtek v3 24px `34b13ef4-c914-4ebd-b266-5ecfded00970` (walk2 + shake, was in the game for a while), `mole_v4` Krtek v4 32px `f287ff21-8b0d-4f30-b5a0-3a2ba597e3f1` (longer snout; walk2 + shake), Krtek v5 16px `5e447cb8-3d4d-4d5b-a22b-0c27c4c1ff20` (same size as v3, no animations). The older black mole `krtek_walk.h`/`krtek_shake.h` (Krtek v2) is no longer used. Size comparison: `assets/animations/mole_v3/size_comparison.png`.
- 2026-11-13: moles rejected ("odd", too big) -> instead of the mole an **earthworm** drawn by code (`tools/sprites/worm_sprite.py` -> `src/games/dig/worm.h`, 18x8, WORMWALK 4 frames of a wave, WORMSHAKE 2 frames with the head raised, preview `assets/animations/worm/worm_sheet.png`). The mole headers (`krtek_*.h`, `krtek3_*.h`) and `tools/mole_to_xbm.py` deleted; the raw mole data stays in `assets/animations/mole*`.
- 2026-11-13 choice of the small dog (review page) from 12 variants A-L: picked **K** `71ebd100-4347-4e9a-9887-b8a19b051946` (`assets/animations/dog_small_k`). The other variants were deleted locally and in Pixellab.

## Idle animations of the dog and the cat (2026-11-13, review)

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

All west, v3 (unless stated), conversion `clean.py` + `tools/sprites/pixellab_to_xbm.py <processed> <PREFIX> src/sprites/<dir>/<h>.h 0-<n-1> 110`. Clips from one run were downloaded from the character's spritesheet (`/mcp/characters/<id>/spritesheet`, cells 96x148 dog / 104x96 cat), so their raw frames have a different canvas from the older ones.

| Header | Folder / Pixellab animation | Firmware use |
|---|---|---|
| `dog_lookback.h` DOGLOOKBACK 29x64, 13 | `idle_look_back` | `LOOKBACK` (cx 14) |
| `dog_wave5.h` DOGWAVE5 32x65, 13 | `idle_wave_v5` (pixminimax, the far paw above the head) | `WAVE` (cx 19) |
| `dog_dance_jig.h` DOGDANCEJIG 35x62, 17 | `idle_dance_jig` | `DANCEJIG` 0..15 (16 ~ 0, a doubled stand when repeating), cx 20 |
| `dog_dance_twist.h` DOGDANCETWIST 34x65, 17 | `idle_dance_twist` | `DANCETWIST` intro 0..5 -> `TWISTLOOP` 6..13 -> `TWISTOUT` 5..0 (the clip ends in a dance pose, 16 -> 0 was a jump), cx 20 |
| `dog_sitfloor.h` DOGSITFLOOR 37x63, 13 | `idle_sit_floor` | `FSITDOWN` / `FSITHOLD` (9..12; 6..8 = settling with the arm forward, jerked on every loop) / `FSITUP` (reversed), cx 20 |
| `dog_read3.h` DOGREAD3 39x47, 13 | `idle_read_book_v3` (pixminimax, start = `idle_sit_floor` frame 12) | `FBOOK` 0..6 / `FBOOKEND` 5..0, `BOOKREAD` 4..6, `BOOKPAGE` 7..12 / `BOOKPAGEB` 12..6 (since 2026-11-17; before 4..7 and 8..12 = the hand jerked), cx 22 (= sitfloor + 2, 1:1 match) |
| `cat_standup.h` CATSTANDUP 56x61, 9 | `cat_chair_standup` (start = `cat_sit_v2` fr 0, end = `cat_idle_read_book` fr 0) | standing up from the chair / sitting down reversed, cx 31, feet from the seat -6 px to the floor |
| `cat_read.h` 51x61, 17 | `cat_idle_read_book` | cat idle, ping-pong, cx 30 |
| `kocicka_dance_ballet.h` 59x66, 17 | `cat_idle_dance_ballet` | cx 31 |
| `cat_dance_twist.h` 45x62, 32 | `cat_idle_dance_twist` frames 0-16,15..1 (ping-pong, ends standing) | cx 24 |
| `cat_stretch3.h` 54x62, 13 | `cat_idle_stretch_v3` | cx 31 |
| `cat_wash3.h` 43x60, 17 | `cat_idle_wash_v3` | cx 25 |
| `cat_sitfloor.h` 48x60, 13 | `cat_idle_sit_floor` + `tools/sprites/head_paste.py <processed> 0 3-12` (head from the standing frame, the eye does not jump) | ping-pong, cx 25 |

Rejected / replaced variants (headers in `src/`, not wired): pejsek_read (1st version), pejsek_read2 (+ `tools/sprites/fix_read_book.py` hand-drawn book), pejsek_read4, pejsek_wave, pejsek_wave2/3/4/6, pejsek_dance, kocicka_dance, kocicka_stretch, kocicka_stretch2, kocicka_wash, kocicka_wash2.

## Idle animations, 2nd batch (2026-11-14, review)

Note: the `frames_raw` folders mentioned in this section were deleted 2026-11-26 (where a sibling `frames_processed` exists); `frames_processed` is the source for regeneration.

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

Pejsek v1 west, v3 (12/16 frames, `keep_first_frame`, some with the end pinned to the `west` rotation), sitting clips pixminimax with start = `idle_sit_floor` frame 12 (like `dog_read3`), the cat pixminimax on the Relaxed idle 2 state with start = `cat_sit_v2` frame 0.
Conversion: `clean.py` (+ `tools/sprites/clean_extra.py --whiten` for `w`) and `tools/sprites/pixellab_to_xbm.py assets/animations/<folder>/frames_processed <PREFIX> src/sprites/<dir>/<h>.h 0-<n-1> 110`.
`cx` = frame 0 matched to `dog_idle` (cx 14) / `dog_read3` (cx 22) / `cat_sit_v2` (cx 20) - they join 1:1.
Cost: 40 generations (including 3 retries), balance 1488.6 -> 1448.6.

| Header | Folder / Pixellab animation | cx | Note |
|---|---|---|---|
| `dog_sneeze.h` 38x63, 13 | `idle_sneeze` `e4f19518-feb2-41d5-a7b4-a88d1bea1b9c` | 22 | sneeze |
| `dog_fly.h` 37x63, 17 | `idle_fly` `e28500ad-2b08-472d-8dd5-849e8255b0f1` | 23 | fly (dots) in the sprite |
| `pejsek_whistle.h` 36x64, 13 | `idle_whistle_tap` `7bbe3a08-3626-4768-9443-65e79fa3bb5f` | 22 | subtle |
| `pejsek_flea.h` 36x62, 17 | `idle_flea` `15252f65-93e1-4b3a-be0d-d12b2432a5f2` | 20 | |
| `pejsek_tiptoe.h` 33x65, 13 | `idle_tiptoe_look_v2` `95c678e5-bd1c-449b-8a6b-e8e3e08d949e` | 19 | 1st try `idle_tiptoe_look` (`cb163b58-...`) barely rose |
| `pejsek_ballplay.h` 31x67, 17 | `idle_ball_play` `597e491b-0d90-4c36-af65-0a24bd022071` (w) | 18 | |
| `pejsek_stick.h` 31x64, 17 | `idle_stick_twirl` `761692d5-6b32-451e-ab66-76d35a899096` (w) | 18 | |
| `dog_rollball.h` 57x62, 13 | `idle_roll_ball` `5626adc1-90eb-47a4-8a5a-2cc1110a1e63` (w) | 43 | the ball rolls off the image to the left |
| `dog_warmpaws.h` 37x62, 13 | `idle_warm_paws` `309ee5c3-d33d-43d5-82a7-b6a933d1fd10` | 23 | |
| `dog_sniffair.h` 39x64, 13 | `idle_sniff_air` `a248b614-155c-4c2e-b92c-6f9c98536b78` | 24 | |
| `dog_pillow.h` 62x62, 17 | `idle_pillow` `b4cbe4f7-b857-44a1-9f7d-9f3514d5291a` | 48 | the pillow flies in from the left |
| `pejsek_joyjump.h` 31x65, 13 | `idle_joy_jump` `e0f54651-65be-44df-9d6d-6b4dc53b4a8b` | 17 | |
| `pejsek_legkick.h` 42x64, 17 | `idle_handstand` `f8fc29b4-c5da-48e6-bf50-f54e75ed1e08` | 23 | a high kick instead of a handstand; somersault `idle_somersault` (`7b3e50c5-...`) rejected (only curls up) |
| `dog_doze.h` 37x50, 17 | `idle_doze_sit_v2` `9f5465a3-6332-430b-a78a-282d41d81fc4` (pix) | 20 | 1st try `idle_doze_sit` (`d773aae6-...`) almost no motion |
| `dog_draw.h` 39x47, 17 | `idle_draw_sit` `d2e0ef33-33c2-480a-a147-2eaf13c89731` (pix, w) | 22 | |
| `cat_sitwave.h` 48x47, 13 | `cat_sit_wave` `fee478b5-06be-4720-baff-de7213f5a753` (pix) | 27 | |
| `cat_sitswat.h` 59x47, 13 | `cat_sit_swat` `4e4b87a1-137d-47fd-9304-dcef2395f3dc` (pix, w) | 36 | |

**Review decisions and wiring (2026-11-14):** approved `dog_rollball`, `dog_doze`, `dog_draw`, `cat_sitwave`, `cat_sitswat`;
fixed without generating: `dog_sneeze` (spit in frame 7 -> 7 dots: `python3 tools/sprites/strip_specks.py dog_sneeze 7 --dots --all`),
`dog_sniffair` (little cloud removed: `tools/sprites/strip_specks.py dog_sniffair 0-12`), `dog_fly` (the fly in frames 1-10 erased by a script in the conversation
history, the code draws it along `FLY_PATH` in `pet_free.cpp` and it flies away after the snap), `dog_rollball` (the ball in frames 7-8 erased, it rolls on by code),
`dog_pillow` (ping-pong PILLOW / PILLOWB, only at the bed), `dog_warmpaws` (only at the stove in stage 2 + heat waves by code).
After converting a header from `frames_processed` these fixes must be repeated (strip_specks rewrites src/sprites/<dir>/<h>.h).
Rejected -> 2nd try (`dog_juggle`, `dog_stick2`, `dog_handstand`, `dog_joyjump2`, `pejsek_flea2`, `dog_tiptoe2`, `dog_whistle2`;
folders `idle_juggle_v2`, `idle_stick_v2`, `idle_handstand_v2` (pixminimax), `idle_joy_jump_v2`, `idle_flea_v2`, `idle_tiptoe_v3`, `idle_whistle_v2`,
frames downloaded from the character ZIP `/mcp/characters/<id>/download`), awaiting review. Cost of the 2nd try 15 generations.
Careful with brown props (stick): `clean.py` turns them into grey 114 (below the 140 threshold = they vanish) - run `clean_extra.py --whiten --lum-max 60`
on a copy of `frames_raw` BEFORE `clean.py` (that is how `dog_stick2` was made; the 1st `pejsek_stick` had an invisible stick because of this).

**2nd review round (2026-11-14):** approved and wired `dog_handstand` (HANDSTAND, cx 26), `dog_joyjump2` (JOYJUMP, cx 24),
`dog_juggle` (JUGGLE, cx 28; without frame 1, where the ball hung in the air: `pixellab_to_xbm.py ... 0,2-16 110`);
adjusted: `dog_stick2` (STICK, cx 37) and `dog_whistle2` (WHISTLE, cx 18) - music notes drawn by code rise from the mouth (`drawNote()`),
so the stick makes sense (he marches and whistles), `dog_tiptoe2` (TIPTOE, cx 21) only under the window (px 94..112).
Flea rejected a second time - dropped (`pejsek_flea*.h` not wired). The 1st tries stay unwired too (`pejsek_ballplay`, `pejsek_stick`,
`pejsek_tiptoe`, `pejsek_whistle`, `pejsek_joyjump`, `pejsek_legkick`).

## Title logo (2026-11-14)

A single title screen instead of two. `assets/logo2/title_text.png` (120x39) = the lettering from `assets/splash/frames/w0.png` (bold_7, rows 11..61)
with repeated rows squeezed out (51 -> 39 px, the letters stayed sharp). Illustration: Pixellab `create_image_pro` 128x84, palette `#000000/#ffffff`,
reference = the `south` rotation of Pejsek v1 and Kocicka, 6 themes x 4 candidates (`assets/logo2/raw/a<theme>_<i>.png`; a1 cottage doorstep, a2 hug with a heart,
a3 both in windows, a4 cake, a5 on a fence at night, a6 big heads with a house), 60 generations. Composition: `python3 tools/sprites/logo_compose.py <raw> <out>`
(illustration from y 30, lettering on top with a black border, 14 px free at the bottom for the (c)) -> `assets/logo2/composed/`. Picked `a5_2` (the dog and the cat on a fence,
moon, house roof); `src/sprites/ui/logo_haf.h` (`LOGO_HAF`, 128x114, drawn at 0,0) = the top 114 rows of `composed/a5_2.png` via `tools/sprites/hdr_io.save`.
2026-11-17: the house on the right was only an outline (user: at least hatching or bricks) -> `python3 tools/sprites/logo_house.py assets/logo2/composed/a5_2.png assets/logo2/composed/a5_2_house.png bricks window --header` draws by code the roofing under the roof line, a brick wall (bricks 7x3, lit joints, offset rows) and a lit window with a cross; it draws only into the black area of the house with a 1 px gap around the fence. Hatching (`hatch`) was tried, it merged into a grey area. `src/sprites/ui/logo_haf.h` was then the top 114 rows of `composed/a5_2_house.png`.
Then 3 rounds of Pixellab `inpaint_image_pro_flash` (source `composed/a5_2.png`, mask `raw/house_mask.png` = only the black inside of the house without 1 px around the fence and the roof, 128x128, 6 generations per image, 90 in total): bricks / window / log cabin / hatching / plaster, then white bricks + one window, then a white wall without bricks + one window. **Picked variant 3 of the last round** (seed 23, "a white house wall, flat white fill, a single small black window near the top below the roof", job `c277f056-f38a-4d80-9fa3-18ca642c085d`): raw output `raw/house_white_pl3.png`, brightness threshold 128 -> `composed/a5_2_house_white.png` (0 changed pixels outside the mask); `src/sprites/ui/logo_haf.h` = its top 114 rows via `tools/sprites/hdr_io.save`. `tools/sprites/logo_house.py` (drawn bricks) stays only as an alternative.

## Fly – interlude in the room (2026-11-14, review)

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

Pejsek v1 west, v3. Conversion `clean.py` + `tools/sprites/pixellab_to_xbm.py assets/animations/<folder>/frames_processed <PREFIX> src/sprites/<dir>/<h>.h <frames> <ms>`.
`cx` = matched to `dog_idle` (FLYLOOK 14), FLYSNAP joins FLYLOOK frame 2 (cx 15), FLYEAT joins the last frame of FLYSNAP (cx 23). Total cost 21 generations.

| Header | Folder / Pixellab animation | Frames | cx | Use |
|---|---|---|---|---|
| `dog_flylook.h` 27x63, 6 | `fly_look` / `fly_look_up` `e3946ad5-c119-41b1-9cca-5bdf50383e2f` | 0-5 | 14 | FLYLOOK: frame by the height of the fly (0 level .. 5 steeply up) |
| `dog_flysnap4a.h` 29x62, 9 | `fly_snap_v3a` `7012f62f-ab79-4906-ab6d-3744cf04ad46`, start = `fly_look_up` frame 2, end = `idle_fly` frame 11 | 0-8 | 15 | FLYSNAP: the snap, the mouth closes in frame 4 (`HUNT_SNAP_AT`) |
| `dog_flyeat3.h` 37x63, 6 | cut from `src/sprites/dog/dog_fly.h` frames 11-16 (`idle_fly`), `tools/sprites/hdr_io.py` load/save | - | 23 | FLYEAT: chews and licks its lips |

2026-11-17, the head follows the fly all the time (also while walking, up and down; approved after review and wired as `FLYLOOK` = DOGLOOK and `HUNTWALK` = DOGWALKLOOK): `fly_look_down_pix` (pixminimax, 8 fr, start = `fly_look_up` frame 0, "only the head moves: it tilts down gradually ... body still") -> `src/sprites/dog/dog_flydown.h` 29x63, 9 fr, cx 14. Rejected at once: `fly_look_down` (v3, the whole body leans forward). Cost 3 generations.
`python3 tools/sprites/walk_look.py [preview.png]` composes `src/sprites/dog/dog_look.h` (DOGLOOK 33x67, 10 head poses: 0..3 = flydown 8,6,4,2, 4 = flylook 0, 5..9 = flylook 1..5; cx 18) and `src/sprites/dog/dog_walklook.h` (DOGWALKLOOK 33x67, 70 fr = pose * 7 + step of `dog_walk`; cx 16): the head area (where the poses differ from the level look + the level head, +1 px, no lower than 8 rows below the neck) is taken from the pose, the rest from the walk aligned by the head to the level look.

Rejected (headers in `src/`, not wired): `pejsek_flysnap` / `flysnap2a` / `flysnap2b` / `flysnap3` / `flysnap4b`, `pejsek_flyjump` / `flyjump2a` / `flyjump2b` (a jumping snap left out for now), `pejsek_flyeat` / `flyeat2a` / `flyeat2b`.

## Idle waving, 10 variants (2026-11-17, review)

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

Pejsek v1 west, downloaded from the character's spritesheet (cells 96x148), `clean.py` + `tools/sprites/pixellab_to_xbm.py assets/animations/idle_wave_<x>/frames_processed DOGWAVE<X> src/sprites/dog/dog_wave_<x>.h 0-<n-1> 110`. Pix = pixminimax with the end pinned to the `west` rotation (ends exactly standing), v3 without pinning. `cx` = frame 0 matched to `dog_idle` (cx 14). Cost 15 generations (1352.6 -> 1337.6).

| Header | Pixellab animation (group) | Mode | Frames | cx | Content |
|---|---|---|---|---|---|
| `pejsek_wave_a.h` 33x64 | `wave_a` `267ecf4e-8837-4347-a0b1-69e444ce943e` | pix | 13 | 19 | the far paw in front of the face above the head |
| `dog_wave_b.h` 34x63 | `wave_b` `2fa2e3ab-0b87-4cea-84f7-9a1a678fda78` | pix | 13 | 20 | the near paw high above the head |
| `dog_wave_c.h` 28x65 | `wave_c` `9fca4a3e-6872-48f3-9554-9c4ff38c077e` | pix | 17 | 15 | both paws up, hopping |
| `dog_wave_d.h` 34x63 | `wave_d` `8118a535-d801-41a8-9d7f-b869a01155df` | v3 | 13 | 21 | turns to the viewer, tongue |
| `pejsek_wave_e.h` 38x62 | `wave_e` `162cd977-bcdc-4e0a-bf74-3cb5d4afe079` | pix | 17 | 21 | a big slow arc with the whole arm |
| `dog_wave_f.h` 31x62 | `wave_f` `28c9cb04-8b21-47a6-83f2-c50b1a4a71ad` | pix | 13 | 18 | shy waving at the chest |
| `pejsek_wave_g.h` 34x65 | `wave_g` `8b4cc6d0-0c80-412c-a989-db4d45b734b3` | v3 | 17 | 21 | palm to the forehead, then waves |
| `pejsek_wave_h.h` 29x63 | `wave_h` `ecd118ad-fc45-47fa-9436-f9a32c7f3834` | pix | 17 | 16 | waves and bobs in the knees |
| `pejsek_wave_i.h` 41x64 | `wave_i` `b7a6b3ef-3198-4f55-bfc5-576402f3e20d` | v3 | 17 | 21 | a hop, then waves |
| `pejsek_wave_j.h` 31x62 | `wave_j` `1d82c5e2-de7c-4353-a2fe-67a990077abf` | pix | 13 | 18 | bye-bye with the paw at the head |

**Review decision (2026-11-17):** approved B, C, D -> wired as `WAVEB` / `WAVEC` / `WAVED` in `pet_free.cpp`, at a stop one of the 4 waves is picked at random (`WAVE` = the original wave5, B, C, D); `WAVED` only once (the end is not exactly standing). **F set aside**: the user likes it, but not as a wave, rather as "tapping on something" (header `dog_wave_f.h` stays, not wired). Rejected A, E, G, H, I, J (headers stay in `src/`, not wired).

## Hens: isometric dog (2026-11-20, review)

The original side view (`DOGSMALLWALK`) next to a yard seen from above looked odd. Pixellab tried in this order: an 8-direction character from the `dog` template (high / low top view, rejected: a different dog), 1-bit images `create_image_pro` 32x32 (straight from above = a beetle, rejected; **isometric "iso 16" approved**, job id `33496d0e-daf4-4c99-addc-a1dd1d6cf06a`, candidate 16), rear views drawn separately (each a different dog, rejected). **What worked:** one v3 character from a straight front template (`create_image_pro`, id `069adbdf-69e4-47a6-95aa-dbd8a3639d44`, candidate 27) with `direction_images.south-east` = iso 16: character `4c86be4e-209f-470d-a54a-90df48c1f36d` ("Pejsek iso (front 27)", v3 quadruped reference, 32x32), all directions keep the same body. Walking with the `walk-8-frames` template in template/v3 mode turned it into a shadow (flattened it), hence a custom walk:

| Header | Direction | Pixellab animation (group) | Mode | Frames | cx |
|---|---|---|---|---|---|
| `dog_iso_se.h` 25x26 | down right | `walk_v3` `787d0ccf-6995-43fa-b22c-8a29b3e3881c`, south-east | v3 custom motion, 8 fr | 0-7 | 13 |
| `dog_iso_ne.h` 23x28 | up right | `walk_v3` (same group), north-east | v3, 8 fr | 0-7 | 11 |
| `dog_iso_s.h` 18x21 | straight down | `walking-c2047b26` `c2047b26-16ca-47cb-adad-6d5c1dc43426` | skeleton-v3 + `walk-8-frames`, stride 1.5 | 0-7 | 8 |
| `dog_iso_n.h` 15x30 | straight up | `walk_pixminimax` `4e304ad0-6c72-48ae-ad19-32268ba2cd08`, north | pixminimax, template `walking` | 0-7 | 7 |

`tools/sprites/pixellab_to_xbm.py assets/animations/hens_dog_<se|ne|s|n>/frames_raw DOGISO<SE|NE|S|N> src/games/hens/dog_iso_<..>.h 0-7 110` (raw frames, preview and sheet are in the asset folders). Left directions = mirrored, switching by `DogView`. Review 2026-11-20: SE and NE approved at once; S and N "the legs do not alternate" (v3 rocks the whole body). **Note:** the different directions were taken from **three different** main animations each, because no single template gave all of them well; when the character changes, generate all 4 directions again right away. Rejected: `iso_legs.py` (alternating the legs by code - "that is not good, let Pixellab generate it"), S: skeleton `walk-8-frames` with the default stride, pixminimax `walking`, v3 custom, v3 template; N: skeleton. Cost of the whole dog 92 generations.

Firmware: `src/games/hens/hens_core.cpp` - `DogView dogView()` picks the header by `dog.face` (8 directions by 45 deg, hysteresis, angle from the dog's velocity), `blitDog(view, frame, cx, by)`; standing = frame 0. The header `dog_small_walk.h` stays for Dig, Tower and others.

### Hen, chick and fox (2026-11-20, same process as the dog, review)

The look was chosen from 1-bit images `create_image_pro` (24-32 px, the isometric dog style as reference, 64 candidates per call, 10 gen.): **hen** `hb` #09 (`b328c74b-a184-46b8-b58c-bac1a9a6c822`, made from #05 of the first round, which had no beak; neither inpaint nor `edit_image` on the 1-bit sprite added a beak), **fox** iso #02 (`062f701a-d662-4c88-817b-641d0ec5a1a5`, the first round looked like a squirrel: big tail and small body, the second round with the description "body like a small dog" ok), **chick** iso #00 (`f844255a-6c41-4e11-bca2-9a6acf926a39`). From each a front view was made (fox `afd0f6cd-c8aa-40f0-846c-fc29372b3f11` #20, chick `5210829d-aaad-4a7f-a68f-e0f9007ed97c` #05, hen `a345f767-e016-4fdf-99ed-02b68825970c` #7, picked by me) and from it a character `create_character` v3 (reference = front view = `south`, `direction_images.south-east` = the approved iso image; the chick needs a 32 px template, hence 2x enlarged, in code `--scale 0.5 --thr 100`):

| Animal | Pixellab character |
|---|---|
| hen | `e5802d8e-f82c-4034-b9a2-7fa6deaf2466` |
| fox | `43d7c736-b5e7-4f7d-aa08-bbf381b4d3d7` |
| chick | `d0dcb93c-a6ef-44f2-8da8-07a262af25fa` |

Walks were generated for 4 directions (se, ne, s, n) in the modes v3 custom motion, pixminimax `template_action="walking"` and (fox S/N) skeleton-v3 `walk-8-frames`. **Picked in the review:** hen SE pixminimax, NE/S/N v3; fox SE v3, NE/S pixminimax, N new (the original pixminimax had no big tail, "the big tail is missing" -> `walk_N_tail_pmm`); chick SE/S/N pixminimax, NE v3. Short loops use the frame range from `loop_check.py` (hen SE 2-6, NE 2-6, S 2-5, N 2-5; fox SE 1-6, NE 0-6, S 2-5, N 0-7; chick 0-3, S 3-6). Hen pecking: `peck_pmm` (pixminimax, 8 fr, down right, left mirrored; not reviewed yet, picked by me; alternative `peck_v3`).

Headers: `python3 tools/sprites/hens_sprites.py <zip hen> <zip fox> <zip chick> <zip fox2> <zip hen2>` (zip = unpacked characters; the selection table is `ITEMS` in the script) -> `src/games/hens/hens_<animal>_<dir>.h` (`HENS<ANIMAL><DIR>`), raw frames, preview and sheet in `assets/animations/hens_<animal>_<dir>/`. Firmware: `src/games/hens/hens_core.cpp`, `SprSet` (4 sprites) + `pick()` chooses the sprite and mirroring by `face`, `faceFrom()` computes the facing direction from the velocity. The fox while running (`fox.anim += 2`) plays the walk faster, the hen it carries is drawn from the SE view.
Cost of the hens, chick and fox ~ 175 generations (images 60 + 4 x selection, characters 3, walks 98, pecking and tail 4).

## Kite: standing dog holds the string (2026-11-20)

A small standing character in Pixellab (pro 32 px, style K and the shrunk dog as reference) did not work: the side came out four-legged / unreadable (characters `3987e0be-da61-463d-be57-021f01ab821d`, `176d3306-a420-465e-84a0-1f0718c8a0f8`, rejected, they stay in Pixellab). Instead animations on **Pejsek v1**:

| Header | Source | Processing | Use |
|---|---|---|---|
| `src/games/kite/dog_kite.h` `DOGKITE` 22x41, 19 fr, 100 ms | standing = `kite_hold` / `8c56814c-eca0-470e-9572-b42e688a736d` (group `ef8aa399-...`) frames 1..3 ("holds a kite string in one front paw ... tugs ..."); walking = `kite_walk` / `53d847b4-0f8c-4b31-9a9a-418449c60040` (group `6a58c6ec-1b46-4fe2-adeb-13569efbd3c2`, 16 fr, Pejsek v1 west; Pixellab drew the legs well, but not the paw in front) | light grey ropes and lone thin lines erased by a script, in the walk the upper half (above the waist) replaced by frame 2 of `kite_hold` (aligned by the head and the back edge of the body), `clean.py`, `pixellab_to_xbm.py --scale 0.65 0-18`; a shared crop so the body does not shift between standing and walking; `assets/animations/kite_hold/`, `assets/animations/kite_walk/` (`frames_raw`, `frames_composed`, `frames_processed`) | Kite: frames 0..2 the dog stands and holds the kite (paw above the ground `PAW_UP[]`), 3..18 walk (1 frame / 3 steps) with the paw in front |

Pixellab drew the string as a light grey line that vanishes in 1 bit: it is drawn by code from the paw.

## Kocicka v2 (Pixellab Pro Flash, 2026-11-20) - all cat graphics regenerated

Note: variant headers mentioned in this section that are no longer in `src/` are marked as deleted (header deleted 2026-11-26, unused); their old names (`pejsek_*`, `kocicka_*`, prefixes `PEJSEK*`, `KOCICKA*`) are kept as history and not renamed. Headers in use have the new names (`dog_*`, `cat_*`, `DOG*`, `CAT*`).

Character `0493e70e-3c19-4b29-9a0a-ba1f0d922757` "Kocicka v2 C (pro flash, dog style)" (64x64, style image = the dog's south
rotation); it replaced Kocicka v1 (`c4abe037-...`, big eyes / angry brows) after the user compared 7 candidates (A-F, see
the local project notes). Animations are v3 (some pixminimax) on a 92x92 canvas, named `n_*` on the character;
sit clips are pinned (start + end) to frame 5 of `n_sleep`. Converted by `tools/sprites/cat_convert.py` (clean -> optional `--whiten` /
`--keep-largest` -> 1-bit -> common crop; every header also gets `PREFIX_CX`, the body centre; `--cx-abs 44` = standing clips,
`50` = sitting clips so everything lines up on the shared canvas; `--mirror` for the game cat facing right). Raw frames +
previews of the used frames: `assets/animations/cat2_<name>/`. The old `cat_*.h` headers were overwritten (git history keeps them).

| Header (prefix) | Clip (animation name / id) | Frames used | Use |
|---|---|---|---|
| `cat_walk.h` CATWALK (mirrored: faces right like the old one) | `n_walk` `3fe48be9-2431-4e58-8742-4e62e2b21e6a` | 2-12 (loop) | walk in/out (intro, sleep, warning) |
| `cat_sad.h` CATSAD | `n_sad` `2a558657-de85-4e33-a1f3-77aa613684f6` | 0-11 (0..5 once, loop 6..11) | warning scene |
| (no header) | bundle clips `n_wbundle*` rejected (stick vanished in 1-bit) | - | the warning scene uses `CATWALK` + code-drawn `carriedBundle()` (PL_BUNDLE sprite); `kocicka_wbundle_v6.h` is the unused rejected `n_wbundle_d` |
| `cat_unpack.h` | `n_unpack` `837f8cfa-fea6-4937-84d6-9bdc72081c36` | 0-15 whiten | unpack the bundle |
| `cat_box_v4.h` / `_v5.h` CATBOX4/5 | `n_box_walk_c` `0e5eebbe-58b9-422c-8ae3-55bfb0af25f7` (pinned to box frame 5 of `n_box_walk_b`) | 0-7 whiten | stage up: carries the box (both headers = same clip) |
| `cat_openbox.h` | `n_openbox` `6b19e88b-81e9-4baa-b1b1-aeb683e29160` | 2-11 whiten | stage up: puts the box down, opens it |
| `cat_spoon.h` | `n_spoon` `c850be80-4112-48ff-990b-0085482970dc` | 0-11 | medicine |
| `cat_nose.h` | `n_nose_side_b` (2026-11-24, v3 side view: pinches her nose and leans back, start pinned to `n_ballet` frame 0; replaced `n_nose_h` (head turned to the viewer, looked like the old model); `n_nose_side_a` rejected) | 0-8 (`CATNOSE_CX`), assets `assets/animations/cat2_nose_side/` | recoils from the smell before the first poop |
| `cat_sweep.h` | `n_sweep_b` `9f47faf5-be60-4d72-8bb4-c15dc430fb2a` | 0-15 | sweeps the poop (`CLEAN_REACH` 30) |
| `cat_sleep.h` | `n_sleep` `c7b789f4-e180-4783-b17e-b816ec97b2c8` | 0-15 | night |
| `cat_sit_v2.h` CATSIT2 | `n_sitchair_b` `44dd37b8-5bf0-4e18-943d-d52516408cbe` | 0-11 | stage 3 chair loop |
| `cat_wave.h` CATWAVE | `n_wave_a` (standing, v3; alt. `n_wave_b`, `n_wave_c`) | 0-11 ping-pong in `CAT_IDLES[]` (last entry) | reaction to the dog's wave: `homeCatWave()` = stands up, waves, sits down (sitting waves `n_sitwave*` failed 7 times; `cat_sitwave.h` unused) |
| `cat_sitswat.h` | `n_sitswat_b` `4d93d644-320c-4e74-90ec-c817817fe9d3` | 0-11 | catches the ball from the chair |
| `cat_standup.h` | `n_standup_b` `67055c67-3222-4bf7-8424-9fd38f10d948` | 0-7 | chair -> standing (`CAT_UP_DX` = 4 px slide) |
| `cat_read.h`, `_dance_ballet.h`, `_dance_twist.h`, `_stretch3.h`, `_wash3.h`, `_sitfloor.h` | `n_read_b` `b26a139b-...`, `n_ballet` `92b02b2b-...`, `n_twist` `204914fd-...`, `n_stretch` `9ecde798-...`, `n_wash` `c79c5a64-...`, `n_sitfloor` `d55a3ce6-...` | all, ping-pong in `CAT_IDLES[]` | room idle clips |
| `cat_ballet_a.h` / `_b.h` / `_d.h` CATBALLETA/B/D (2026-11-24) | `n_ballet2_a` (group `d06ad8ee-1689-4838-92a4-afce0191fe90`, arms arched overhead + passé), `n_ballet2_b` (`14f20254-e804-4a7f-a545-37e699db92b6`, arabesque), `n_ballet2_pix` (`69f2536a-e82b-457b-ae90-c76a2505d02f`, pixminimax, arms overhead + sway); v3 16 fr, start AND end pinned to `n_ballet` frame 0 (standing side view), prompt says empty hands / tail stays behind; `n_ballet2_c` rejected | 0-15 (16 = 0), `cat_convert.py --cx-abs 44 --ms 110`, assets `assets/animations/cat2_ballet2_{a,b,d}/` | room idle ballet (`CAT_IDLES[1]` -> random one of `BALLETS[]` in `home.cpp`), played forward twice, no ping-pong. Replaced `kocicka_dance_ballet.h` (`n_ballet`): in it the cat twirled her own tail like a ribbon (user 2026-11-24) and the ping-pong playback un-twirled it; that header is no longer used, ending clips `n_ballet_end_*` were made for it and dropped |
| `cat_yarn_v2.h` | `n_yarn` `b484f198-cea9-4092-a6b9-8d3c4c50a0d0` | 0-15 whiten | Vez / Klubicko reward |
| `cat_toss_v3b.h` | `n_toss` `1288a4e1-2145-417f-824f-0a7cc4cf78dc` | 0-11 whiten | Vez: releases the book at frame 10 |
| `src/games/tower/cat_tower_down.h` CATTDOWN 40x60, 8 fr, cx 17 (2026-12-04) | `n_tower_down_a` `0ce35331-48f9-4f74-84fc-f20f23d734c5` (v3 8 fr, start pinned to `n_toss` frame 11 = paws up empty, end to `n_ballet` frame 0 = standing); `n_tower_down_b` rejected (a ball falls in frames 2-5) | raw 1-8 -> `assets/animations/cat2_tower_down/`; `python3 tools/sprites/cat_convert.py --cx-abs 44 --ms 100 assets/animations/cat2_tower_down/frames_raw CATTDOWN src/games/tower/cat_tower_down.h 0-7` | Vez: lowers the paws after the toss |
| `src/games/tower/cat_tower_{tail,whiskers,look,rock,tap}.h` CATTTAIL / CATTWHISK / CATTLOOK / CATTROCK / CATTTAP, 12 fr each (2026-12-04) | v3 12 fr, start AND end pinned to `n_ballet` frame 0: `n_tower_idle_tail_b` `d8bd2b07-f9d1-4e07-bc02-269d1fde0f93` (tail sways, head in profile), `n_tower_idle_whiskers` `d4d9ae28-0f0f-427a-bd31-f4b4045f8dfc`, `n_tower_idle_look` `da7fef1d-7542-40b4-b63d-d85d03180396` (looks up, tail curls), `n_tower_idle_rock` `0f654038-2d32-42b3-9546-5ce3553b409b` (paws clasped), `n_tower_idle_tap_b` `941dfc21-9907-4e5a-9fd0-d68fc9afdf5b` (taps a foot). Rejected: `n_tower_idle_tail` and `_glance` (face turns to the viewer), `_tap` (lunges forward), `_ear` (both arms overhead, more a stretch than calm) | raw 0-11 (raw 12 ~ raw 0) -> `assets/animations/cat2_tower_<name>/`; same command with `frames_raw <PREFIX> src/games/tower/cat_tower_<name>.h 0-11` (`--ms` 120 tail / look, 110 the rest) | Vez: frame 0 = rest pose; `catStep()` rests 1.5-4.5 s, then a random idle (never twice in a row) only while a book sways |
| `src/games/tower/cat_tower_{yawn,lick,clap,ears,hips,shoulders}.h` CATTYAWN / CATTLICK / CATTCLAP / CATTEARS / CATTHIPS / CATTSHRUG, 12 fr each (2026-12-04, 2nd round, user approved my picks via the review artifact) | same pinning: `n_tower_idle_yawn` `2727fe79-5670-4e5c-b5e7-f9c0e9f337c8`, `_lick` `e9b72040-c848-4ba0-bf13-0aedd3b77653`, `_clap` `41fac8b9-9ec1-4e07-9622-a0b2829a8460`, `_ears` `962a7c48-33ed-4555-af98-a326507c508b` (head tilt, quietest), `_hips` `c809f633-f8f5-43f1-b327-96514e2e2ff4`, `_shoulders` `839ee2cc-06f8-4abf-ab6c-26a49f07d69e`. Rejected: `_hum` (face turns to the viewer), `_tiptoe` (hops into the air) | raw 0-11 -> `assets/animations/cat2_tower_<name>/`, same command (`--ms` 120 ears, 110 the rest) | Vez: 6 more entries of `CAT_IDLES[]` (11 in all) |
| `cat_eat.h` (mirrored: faces right) | `n_eat` `2e7e1135-e06d-4a32-964f-a49e986cb74d` | 0-11 keep-largest | Dort good ending |
| `cat_hello.h` | `n_hello` `1d479d2f-3fc4-4e9a-a9e3-44f61150622b` (front view) | 0-11 | Dort / Kolicky intro, stage up |
| `cat_h.h` CATH (facing right, mirrored) | composed in `assets/animations/cat2_reach/`: `n_reach_low` 3,4,5 + `n_reach_mid` 1,2 (the first approved one; `_pix`, `_d` looked odd) (paws 96 / 85 / 60) + `n_reach_high_b` 3,4,6 after the rest frame | 10 frames: rest, then 3 per shelf (`REACH_OFS` 1,4,7) | Dort game cat; `HELD_X/Y`, `RAMP_Y0` follow its paw tips |

Celebrations (replace the jumping `pejsek_jump.h` / `kocicka_jump.h`, which are no longer used): `src/room/celebrate.cpp` (`celRoll()` picks
a new pair at the start of an ending / scene, `celDogDraw()` / `celCatDraw()` loop the chosen clip). Dog: `dog_cel_pump.h` (`cel_pump_dog`,
alternate fists), `dog_cel_clap.h` (`cel_clap_dog_b`), `dog_cel_hips.h` (`cel_hips_dog`). Cat (since 2026-11-24 side view `west`, start + end pinned to `n_ballet` frame 0, drawn mirrored = facing the dog on her right; the front-view `n_clap` / `n_armswave` / `n_charleston` looked like the old model and were rejected by the user): `cat_cel_clap.h` (`n_cel_clap_side_pix`, pixminimax), `cat_cel_arms.h` (`n_cel_arms_side_a`, v3); assets `assets/animations/cat2_cel_clap_side/`, `cat2_cel_arms_side/`. Side-view dances `n_cel_dance_side_a/b` rejected, `kocicka_cel_charl.h` no longer used. Rejected: dog twirl (levitates), dog sway / bow, dog arms-wave,
dog charleston, cat pump / sway / twirl / hips / bow. Lesson (user, 2026-11-20): Pixellab front-view (`south`) poses are weak - prefer side views.
Not redone yet: the title-screen logo still shows the old Kocicka.

**Round 2026-12-04** (20 side-view clips, review artifact "Celebration animations"; user kept 4, rejected the rest because they "do not look like celebrating at all" - calm gestures (clap at the chest, giggle, self-hug, pointing, stepping) read as idle play; next clips must be big unmistakable joy). Kept:
| Header (prefix) | Clip | Frames, conversion | Use |
|---|---|---|---|
| `src/sprites/pair/pair_cel_cheer.h` PAIRCELCHEER 74x68, 16 fr | pixminimax job `e7cff274-716c-4eec-99f1-fab4e87ba368` (both throw their arms up and shake them) | first AND last frame pinned to `start_pair.png` (132x92: Kocicka `n_ballet` frame 0 mirrored on the left + Pejsek v1 `sad_idle` frame 0 on the right, 8 px apart, feet at y 86; in `assets/animations/pair_cel_cheer/`), 16 fr, 1 generation | `celPairDraw()` |
| `src/sprites/pair/pair_cel_hug.h` PAIRCELHUG 67x62, 16 fr | pixminimax `bd1d3260-9712-4f00-986b-eee53b575b75` (hug, sway, pat on the back) | same pinning | `celPairDraw()` |
| `src/sprites/pair/pair_cel_sway.h` PAIRCELSWAY 69x63, 16 fr | pixminimax `f684df89-8128-4a03-b456-f688cf40b2c4` (hold both paws, sway) | same pinning | `celPairDraw()` |
| `src/sprites/dog/dog_cel_wave2.h` DOGCELWAVE2 33x64, 12 fr | Pejsek v1 v3 `cel_side_wave2` `b4ad4a29-ea38-4531-918b-fefb183c5ff3` (west, start + end pinned to `sad_idle` frame 0; both paws up, waves) | raw 0-11 (12 = 0) | `DOG[]` in `celebrate.cpp` (side view facing left, not mirrored) |

The pair clips: raw 0-15 (raw 16 = the pinned start), `python3 tools/sprites/cat_convert.py --cx-abs 66 --ms 110 assets/animations/pair_cel_<name>/frames_raw PAIRCEL<NAME> src/sprites/pair/pair_cel_<name>.h 0-15` (`cx` = canvas x 66 = the middle between the two bodies); the dog: `python3 tools/sprites/cat_convert.py --ms 110 assets/animations/dog_cel_wave2/frames_raw DOGCELWAVE2 src/sprites/dog/dog_cel_wave2.h 0-11`. Both regenerate byte-identically. `celRoll()` picks a joint clip in `PAIR_PCT` = 50 % of the rolls; scenes with both characters (Cake / Pegs good ending, `sGreet`) then draw it centred between the cat's and the dog's x instead of the two solo clips (Cake / Pegs: no slide to the middle).
Rejected in this round (on Pixellab, not downloaded to `assets/`): pairs `highfive` (`c7b95da1-...`), `pattycake` (`95f121bb-...`), `bump` (`c64fb262-...`); dog `cel_side_{fist,clap,wiggle,howl,stepdance,laugh}`; cat `n_cel2_{fist,wave,hug,giggle,bounce,victory,disco}`.

**Round 2 (2026-12-04)** (40 clips, review artifact "Oslavy – 2. kolo, znovu", picks stored in its db; all `animate_image_pixminimax`, 132x132 canvas, 16 frames, first AND last frame pinned to the standing pose (uploads, feet at y 124: pair = cat left facing right + dog right facing left 8 px apart, dog alone facing left, cat alone facing left), 1 generation each; prompts asked for big exaggerated joy: jumps, flips, lifts, confetti). The user's key remark on the first try: in most pair clips **the cat turned into a dog** (she got the dog's head, mostly in frames where both did the same arms-up / open-mouth move). Fix: subject_description names both animals with their features ("on the left a slim white CAT ... pointed triangular cat ears, small cat face, long thin curled cat tail, on the right a white DOG ... floppy dog ears, longer snout"), the motion ends with "The cat stays a cat in every frame", and symmetric moves were rewritten so the cat celebrates in her own way (tiptoes, tail, cat leap); every pair clip was then checked frame by frame and 6 regenerated. Kept (13 pairs, 3 dog, 7 cat):
| Header (prefix) | Clip | Use |
|---|---|---|
| `src/sprites/pair/pair_cel_bellybump.h` PAIRCELBELLYBUMP 72x69, 16 fr | pixminimax `9018b20d-f015-4440-96ef-58f3185e963a` (bump bellies in the air) | `PAIR[]` |
| `src/sprites/pair/pair_cel_catch.h` PAIRCELCATCH 103x79, 16 fr | pixminimax `77d71aa7-c15c-4909-b30f-51088bf06c27` (she jumps into his arms, he swings her) | `PAIR[]` |
| `src/sprites/pair/pair_cel_confetti.h` PAIRCELCONFETTI 128x121, 16 fr | pixminimax `9b1607ca-c44c-482e-b8b1-5e6f802a4df7` (he throws confetti, she spins under it) | `PAIR[]` |
| `src/sprites/pair/pair_cel_fists.h` PAIRCELFISTS 76x64, 16 fr | pixminimax `166635a0-417d-4bb6-b37d-30659f69cad2` (he punches the air, she hops and claps) | `PAIR[]` |
| `src/sprites/pair/pair_cel_flipdog.h` PAIRCELFLIPDOG 101x105, 16 fr | pixminimax `097d5031-0453-46b2-9971-cddb5d5d389d` (he does a backflip, she claps overhead) | `PAIR[]` |
| `src/sprites/pair/pair_cel_hugjump.h` PAIRCELHUGJUMP 68x73, 16 fr | pixminimax `b59d8a08-c938-4666-94f7-f7d45de91ae4` (hug and jump) | `PAIR[]` |
| `src/sprites/pair/pair_cel_jump.h` PAIRCELJUMP 74x113, 16 fr | pixminimax `e1251d5c-9aed-4758-9c98-eeef9b02eb5a` (leap one after the other, she leaps like a cat) | `PAIR[]` |
| `src/sprites/pair/pair_cel_leapfrog.h` PAIRCELLEAPFROG 81x116, 16 fr | pixminimax `f72830dd-a1a6-406d-b7fb-f3f2e627e617` (she vaults over his back) | `PAIR[]` |
| `src/sprites/pair/pair_cel_lift.h` PAIRCELLIFT 73x114, 16 fr | pixminimax `a75ca4b5-463d-404b-8bb5-2529d620235a` (he lifts her above his head) | `PAIR[]` |
| `src/sprites/pair/pair_cel_shoulders.h` PAIRCELSHOULDERS 68x66, 16 fr | pixminimax `93d37cd7-fc23-49df-a62d-20c3e98c7d46` (arms round the shoulders, hop and wave) | `PAIR[]` |
| `src/sprites/pair/pair_cel_spin.h` PAIRCELSPIN 97x67, 16 fr | pixminimax `c7bc6fb8-5ef7-48c1-a17c-19a6bb36463c` (she pirouettes, he spins and cheers) | `PAIR[]` |
| `src/sprites/pair/pair_cel_swing.h` PAIRCELSWING 106x63, 16 fr | pixminimax `9d447b4d-3ff0-4b27-b7e2-da3271052061` (he swings her round by the paws) | `PAIR[]` |
| `src/sprites/pair/pair_cel_twirl.h` PAIRCELTWIRL 77x70, 16 fr | pixminimax `5518e7e2-b0be-4e02-8152-adc420c2d060` (she twirls under his raised paw) | `PAIR[]` |
| `src/sprites/dog/dog_cel_bone.h` DOGCELBONE 108x113, 16 fr | pixminimax `46219d53-728b-4791-9ce7-1d258676626c` (tosses a bone, catches it like a trophy) | `DOG[]` |
| `src/sprites/dog/dog_cel_flip.h` DOGCELFLIP 64x115, 16 fr | pixminimax `a02c306b-de59-425b-991d-b099fac10182` (backflip) | `DOG[]` |
| `src/sprites/dog/dog_cel_spin.h` DOGCELSPIN 55x62, 16 fr | pixminimax `c57d08aa-b016-4158-b029-6d9175a6da73` (spins with the arms out) | `DOG[]` |
| `src/sprites/cat/cat_cel_clapbounce.h` CATCELCLAPBOUNCE 48x68, 16 fr | pixminimax `61dbc479-e8f8-4cd2-9319-761ba8cb7aba` (bounces, claps overhead) | `CAT[]` |
| `src/sprites/cat/cat_cel_dance.h` CATCELDANCE 43x61, 16 fr | pixminimax `fdd578a1-e33b-441c-ab0a-66bfae948d97` (wild dance) | `CAT[]` |
| `src/sprites/cat/cat_cel_heels.h` CATCELHEELS 61x88, 16 fr | pixminimax `e400c5e9-acbb-411c-8a4b-9dba53ae38da` (heel click jump (drops to all fours in the middle)) | `CAT[]` |
| `src/sprites/cat/cat_cel_jump.h` CATCELJUMP 72x114, 16 fr | pixminimax `a429a498-acca-4cf6-999c-a916057261d2` (leaps with the arms and the tail up) | `CAT[]` |
| `src/sprites/cat/cat_cel_leap.h` CATCELLEAP 73x101, 16 fr | pixminimax `5e60b35e-d6f8-46e7-b70a-724863341e0b` (ballet split leap) | `CAT[]` |
| `src/sprites/cat/cat_cel_pirouette.h` CATCELPIROUETTE 52x67, 16 fr | pixminimax `44a9e53a-a846-4f19-9d11-00b7710bccba` (pirouette) | `CAT[]` |
| `src/sprites/cat/cat_cel_yarn.h` CATCELYARN 64x113, 16 fr | pixminimax `c1666a31-fea3-486d-9c20-154c1f635940` (tosses the yarn ball, catches it) | `CAT[]` |

Conversion (all): raw 0-15 (raw 16 = the pinned end), `python3 tools/sprites/cat_convert.py --cx-abs 66 --ms 110 assets/animations/<name>/frames_raw <PREFIX> src/sprites/<pair|dog|cat>/<name>.h 0-15`; regenerate byte-identically. Solo cat clips face left like the others (`drawSide()` mirrors them). Some clips are tall (up to 121 px) or wide (confetti 128 px, dog bone 108 px) and get cut at the screen edges in scenes where the character stands near one.
Rejected (on Pixellab only): pairs `bounce` `318a9309-...`, `clapjump` `670fe8c2-...`, `heels` `c657b9bf-...`, `jacks` `f23862ad-...`, `shoulderride` `42949bac-...`, `wild2` `ffbbcc8d-...`, `flipcat` (not rated) `d4b7d55d-...`, the dog-faced cat tries `jump`, `confetti`, `wild`, `fists`, `spin`, `bellybump`; dog `run`, `yes`, `heels`, `wave`, `hips`, `jump`, `jacks`; cat `jacks`, `flip`, `yes`.


## Doll: graphics (2026-11-20, review)

Toys, junk, hiding places and the doll used to be drawn by code; now Pixellab `create_image_pro_flash` 32x32 (wardrobes and the doll 32x48), 1-bit palette, style image = the big mouse from Cake (`7e507699-e8c3-57d5-8467-530d9d14b151`), prompt "<object>, simple 1-bit icon filling the canvas: pure white body with black outline (and black details), only black and white", 5 generations each. Raw PNGs: `assets/doll/raw/`.
`python3 tools/sprites/icons_to_xbm.py --dir assets/doll/raw src/games/doll/doll_items.h DOLLITEM ball blocks top teddy drum pram spider dust sock chest basket bed2 stove boot dresser box chest_open basket_open bed_open stove_open boot_open dresser_open box_open` and `... src/games/doll/doll_tall.h DOLLTALL doll_cry doll_laugh wardrobe wardrobe_open` (then `mv src/games/doll/*_sheet.png assets/doll/`). The first try at the open boot / bed / dresser was weak (`*_old1.png`), replaced by the variants `boot_a`, `bedo_a`, `dres_a`. Bed = `bed2` (second try, "cozy child's bed").
Doll animations (Pixellab `animate_image_pixminimax`, 32x48, first and last frame pinned): `pan_cry` `6e1e21a7-5aab-45f8-ac05-e0244f57bbfc` (8 fr, crying), `sniff` `f0765a81-6093-437f-8f9b-da3390f17760` (12, wipes an eye), `cheer` `7c86313f-5b50-4554-a81b-3ebe72ab99f8` (12, from crying to joy), `laugh` `23a9d86c-ea3c-44dd-af74-f37ad8e3f017` (8, hops). Conversion `python3 tools/sprites/doll_anim.py assets/animations/doll_<n>/frames_raw DOLL<N> src/games/doll/doll_<n>.h 0-8 120` -> `DOLLCRY/SNIFF/CHEER/LAUGH` (`_W/_H/_FRAMES/_CX`). Approved 2026-11-20 and wired (`drawDoll()` in `game_doll.cpp`): cries 3x, then sniffles; on receiving a toy joy (`cheer`) and then laughter; in the intro joy after 62 steps.

## Walk progress paws (2026-11-22)

`assets/walk_paw/paw16.png` / `paw24.png` / `paw32.png` = Pixellab `create_image_pro_flash` ("dog paw print, simple 1-bit icon filling the canvas: one big heart-shaped pad and four round toe pads above it ...", palette 1-bit, 5 generations each; 32 px with the Dort mouse as style image). The 24 px one is used, shrunk to 16x17 (user chose it from 8 variants, 2026-11-22): `python3 tools/sprites/walk_paw_icon.py paw24 16 17 0.45` -> `src/sprites/ui/walk_paw.h` (native size is 21x22; a hand-redrawn 13x13 version was rejected). Drawn as a checkerboard ghost / bottom-up fill / solid by `drawPawIcon()` in `home.cpp`.

## Pinball tables (2026-12-04)

Sprites of the 4 pinball tables (`src/games/pinball/pinball_sprites.h`, `PB_SPR[]`, indices `PBS_*`) generated by
`python3 tools/sprites/pinball_sprites.py` from the candidates in `assets/pinball/cand/<item>/NN.png` (`PICKS` in the script says which
one is used; `<item>/raw/` = as downloaded, the cleaned copy drops what bled in from the neighbouring candidate of the Pixellab sheet;
`<item>_sheet.png` = all 64 as they look on the OLED). Pixellab `create_image_pro`, 1-bit palette `#000000`/`#ffffff`, style image =
`assets/doll/raw/teddy.png`, prompt "<object>, simple 1-bit icon filling the canvas: pure white body with black outline and black details,
only black and white", 64 candidates per call (10 generations each, 12 calls = 120 generations). Picked by me, the user has not reviewed
them yet. Note: when the drawing fills the canvas, the candidates of the sheet are sliced with an offset (bauble from #21 on, lily from #16
on show halves): use the first rows.

| Sprite | Canvas | Pick | Job id | Object |
|---|---|---|---|---|
| `pot` | 20x20 | 27 | `8b9f0117-2f61-4bc9-8391-928736e0f6a3` | cooking pot with a lid and handles (kitchen bumper) |
| `sunflower` | 20x20 | 12 | `8c79942d-b912-46ec-8703-56c209ce796c` | sunflower blossom from the front (garden bumper) |
| `lily` | 20x20 | 5 | `d6925bb8-a93a-4696-ba6e-7ad314b679d2` | lily pad from above with a flower (pond bumper) |
| `frog` | 20x20 | 1 | `82bfd742-6872-4a2e-a388-8abaaf608a93` | sitting frog from the front (pond, hops) |
| `bauble` | 20x20 | 3 | `573afdb8-53c4-4635-9c33-f8e95a97da62` | christmas bauble (winter bumper) |
| `mouse` | 20x16 | 0 | `f03891ee-6199-4721-8d64-c1509b2eb705` | running mouse, faces left (kitchen critter) |
| `hen` | 20x20 | 13 | `67b74ddb-e254-4b2f-b8ba-77d58a7b0a17` | walking hen (garden critter) |
| `duck` | 20x16 | 4 | `80df1aca-073c-43f7-8b0b-cfddc3b9c612` | swimming duck (pond critter) |
| `bird` | 20x16 | 24 | `679572fd-fdcf-4d94-b88b-0b56e06260da` | bullfinch (winter critter) |
| `kennel` | 28x28 | 38 | `2970d18b-6761-4217-abcc-57b78aee7056` | doghouse from the front with a dark entrance (garden kickout) |
| `doghead` | 16x16 | 5 | `961129e0-b0d7-48ec-8164-bfc78fc94770` | puppy head peeking (in the kennel entrance) |
| `ginger` | 16x16 | 0 | `4d9243a5-9db4-4a4d-a1d4-2fc28ff75187` | gingerbread man (winter drop targets) |

Drawn by code: the pinwheel, the garden flower posts, the winter kickback spring and arrow, the water current, the snow, crumbs of a knocked gingerbread man, bones, the cat (as before).
