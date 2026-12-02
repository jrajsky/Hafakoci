# Enclosure

A 3D printed box for Hafakoči: a front part with the display window and the three buttons, and a lid that carries
the electronics. Outer size **60 x 95 x 26.5 mm**. Printed in PLA and in use.

<img src="img/overview.png" width="800" alt="Renders of the enclosure: closed, inside of the front part, the lid with the electronics, and a section">

## Files

| File | Contents |
|---|---|
| [`hafakoci_case.scad`](hafakoci_case.scad) | parametric OpenSCAD model, all dimensions and clearances in variables at the top |
| [`stl/hafakoci_v3_front.stl`](stl/hafakoci_v3_front.stl) | front part, already oriented for printing (front face down) |
| [`stl/hafakoci_v3_back.stl`](stl/hafakoci_v3_back.stl) | lid, oriented for printing (outer face down) |
| [`img/dimensions.svg`](img/dimensions.svg) | outer dimensions: front, bottom wall, side, lid |
| [`img/button_board.svg`](img/button_board.svg) | drilling map of the button perfboard |
| [`drawings.py`](drawings.py) | generates the two SVG drawings (`python3 enclosure/drawings.py`) |

![Outer dimensions](img/dimensions.svg)

## Printing

- PLA (the printed box) or PETG (tougher if it gets dropped). The hole clearances work for both.
- 0.4 mm nozzle, 0.2 mm layers, 3-4 perimeters, 20-30 % infill so the screw posts and blocks come out solid.
- No supports. Print both parts as they lie in the STL files. The display window has a 45° chamfer and the small
  holes in the walls bridge fine. Add a brim if the front part lifts at the corners.
- Holes are drawn bigger than the part they take, because printed holes come out about 0.2 mm smaller:
  M2 pilot holes 1.8 mm (the screws cut their own thread), M2 clearance holes 2.4 mm, button holes 12.2 mm for
  caps with an 11.5 mm top.
- PLA softens at about 55-60 °C. Don't leave the toy in a hot car or in the sun.

## Parts and fasteners

| Part | Qty | Notes |
|---|---|---|
| M2 x 6 steel screw, cheese head | 10 | 4 button board, 2 slide switch, 4 lid (2 at the top from the back, 2 from the sides) |
| M2 nut | 2 | slide switch |
| M2 x 5 nylon screw + M2 washer | 2 | BMI160 module (its holes are 3 mm, the washer covers them) |
| Perfboard, 2.54 mm grid (e.g. GME CU-TA 020) | 1 | cut to at most 46 x 36.8 mm, see the drilling map |
| Tact switch 12 x 12 x 7.3 mm (Connfly DS1041) | 3 | with round caps: top 11.5 mm, flange 13 mm |
| Slide switch B144 (panel mount, M2 holes 15 mm apart) | 1 | battery + lead |
| Double-sided tape ~0.5 mm, a bit of foam tape | | battery on its supports, foam on the microESP module |

The model assumes these parts. Other caps or switches need the variables in the `.scad` file changed
(`cap_d_top`, `cap_d_fl`, `btn_H1`, `btn_H2`, `sw_*`).

## Layout and assembly

**Front part** (lay it face down on a soft cloth):

1. **Display**: the SH1107 module keeps its factory pin header; solder the wires straight to the pins. There is
   about 11 mm between the pin ends and the lid, so Dupont connectors don't fit. Lay the module into the front
   part glass towards the window (the glass is larger than the window and rests on the supports behind it); the
   four pins in the front go through its 2.2 mm corner holes. Heat-stake the pins with a soldering iron at
   ~200 °C (or a drop of superglue).
2. **Caps**: drop the three caps into the button holes from the inside, flange inwards.
3. **Button board**: the switches sit on the 2.54 mm grid 6 holes apart horizontally and 3 vertically, longer
   lead pitch vertical. The four board posts in the front stand exactly on grid holes, so just drill those four
   holes out to 2.2 mm (see the drilling map), the drill centres itself.

   ![Button board drilling map](img/button_board.svg)

   Put the board on the posts so the switches go into the caps and fix it with four M2 x 6 screws. The flange of
   each cap ends 0.25 mm below the wall, which is the switch travel. If a switch stays pressed, shim the board
   with a washer.
4. **Slide switch**: from the inside into the slot in the bottom wall, two M2 x 6 screws from the outside, nuts
   inside.

**Lid**:

1. **BMI160** on its two posts (nylon M2 x 5 + washers). Its pin header has to go; solder the wires to the pads.
   It sits under the battery, so it goes in first.
2. **microESP-C3** with both pin headers removed: drop it into the cradle components up, USB-C towards the bottom
   wall. The board rests on two ledges between two rails, and a stop behind it takes the force of the USB plug.
   Put a piece of foam at least 4 mm thick on the module can: there is about 4 mm between the can and the
   back of the button board, which presses on the foam when the box is closed.
3. **Buzzer**: glue it into the ring over the sound holes.
4. **Battery** (604050, 50 x 40 x 6 mm) into the four L-shaped corner guides, on tape on the four supports.
   The leads leave from the bottom-left corner (seen from the front), which is kept free, and go straight down to
   the microESP. The battery does not touch the display: there is 1 mm between them.

**Closing**: leave the wires from the front part about 4 cm longer so the lid can be opened like a book. Put the
lid on, then fit the two side screws and the two top screws. Don't overtighten screws that cut into
plastic.

Inside clearances: 3 mm wire channels beside the battery, 5 mm around the button board, 3.3 mm between the
microESP and the button board, 2.7 mm between the battery and the BMI160.

## Estimated dimensions

Dimensions that were estimated, not measured: the height of the microESP's µŠup connector (sets the cradle ledge
height and the USB-C hole position) and the distance of the BMI160 holes from the module edge.

## Regenerating

```sh
openscad -o enclosure/stl/hafakoci_v3_front.stl -D 'part="print_front"' enclosure/hafakoci_case.scad
openscad -o enclosure/stl/hafakoci_v3_back.stl  -D 'part="print_back"'  enclosure/hafakoci_case.scad
python3 enclosure/drawings.py
```

Other values of `part` render assembly views (`preview`, `inside`, `lid`, `lidbat`, `closed`, `cutaway`) and the
single components (`c_*`) that were used to check every pair of parts for collisions.
