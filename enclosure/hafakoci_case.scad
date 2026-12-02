// Hafakoci - 3D printed enclosure
// Units: mm. Coordinates: x = width (0 = centre), y = height (0 = bottom outer edge),
// z = depth (0 = outer face of the lid, D = front face with the display).
// Inner coordinates: yi = y - wall (from the inner floor), depth from the front = zf - z.
// Render one part with:  openscad -o front.stl -D 'part="front"' hafakoci_case.scad
//   part = "front" | "back"             parts in model orientation
//          "print_front" | "print_back" parts oriented for printing (as in stl/)
//          "preview" | "inside" | "lid" | "lidbat" | "closed" | "cutaway"   assembly views
//          "c_*"                        single components (for the collision check)

$fn = 48;
part = "preview";

// ---------- general ----------
wall   = 2.0;     // wall thickness
back_t = 2.0;     // lid thickness
R_plan = 8;       // corner radius in plan (inner corner = R_plan - wall = 6)
r_edge = 2.5;     // edge rounding of the front and the lid
hole_m2   = 2.4;  // clearance hole for an M2 screw (printed holes come out smaller)
pilot_m2  = 1.8;  // pilot hole for an M2 screw cutting its own thread (prints as ~1.6)
head_m2   = 4.4;  // counterbore for an M2 cheese head (head 3.8)

// ---------- parts ----------
// OLED SH1107 1.5" (LaskaKit drawing, verified by measuring: PCB height 47, top of the active area 6.25, thickness 4.6)
oled_pcb    = [34, 47, 1.2];
oled_glass  = 1.44;            // glass + polarizer above the PCB
oled_glass_wh = [33.9, 37.3];  // glass size
oled_glass_top = 5.85;         // top edge of the glass from the top edge of the PCB
oled_va     = 28.855;          // visible area, centred horizontally
oled_va_top = 6.251;           // top edge of the visible area from the top edge of the PCB
oled_holes  = [29, 42];        // 2.2 mm holes in the corners
oled_back   = 2.0;             // SMD parts on the back, 2 mm max
oled_hdr_x0 = -6.5; oled_hdr_w = 11;   // factory pin header (position from the drawing, with margin)
oled_hdr_wire = 3;             // soldered wires + bend past the pin ends

// LiPo battery 604050: protection PCB on a short (40 mm) side, leads leave from a corner -> bottom left in the box
bat = [50, 40, 6];

// LaskaKit microESP-C3 (pin headers removed)
esp = [20.5, 25.5];
esp_pcb_t = 1.6;
esp_pcb_z = 3.5;               // PCB underside above the lid: uSup connector ~3.2 + 0.3 (estimated from a photo)
esp_top   = esp_pcb_z + esp_pcb_t + 3.2;   // highest point (USB-C) above the lid
usb_z     = esp_pcb_z + esp_pcb_t + 1.6;   // USB-C axis above the lid
esp_x     = -23;               // left PCB edge

// GY-BMI160 18.2 x 14, two 3 mm holes 13 mm apart along the long side
bmi = [18.2, 14];
bmi_comp = 1.0;                // components above the PCB
bmi_holes = 13;
bmi_hole_e = 4.3;              // hole centres from the long edge (estimated from a photo)
bmi_post_h = 5;                // posts: thread for a nylon M2x5 screw
bmi_head = 1.6;                // screw head + washer

// Buzzer 12 x 9.5, glued into a ring on the lid
buz_d = 12; buz_h = 9.5;

// Tact switches 12x12 (DS1041) + caps (measured: switch base to cap top 12.4, to the top of the cap flange 8.0)
sw_body   = [12, 12, 3.5];
cap_d_top = 11.5;  cap_d_fl = 13;  cap_fl_h = 2;   // measured on the real caps (top part 11.5, flange 13)
btn_H1 = 12.4;  btn_H2 = 8.0;
cap_bottom = btn_H2 - cap_fl_h;
cap_h      = btn_H1 - cap_bottom;
cap_hole   = cap_d_top + 0.7;  // 12.2 in the model, PLA prints it ~0.2 smaller -> ~12.0: 0.25 clearance per side, flange overlaps 0.5
fl_gap     = 0.25;             // gap between the flange and the wall (switch travel is 0.25)
perf_t     = 1.6;
solder_h   = 1.0;              // soldered leads on the back of the board (trimmed)
btn_dx = 6*2.54; btn_dy = 3*2.54;   // spacing on the 2.54 mm grid, "/" diagonal

// Slide switch B144: flange 19.4 x 5.9 x 1.2, M2 holes 15 apart, body 11.4 x 4.8 x 8.4 (incl. leads)
sw_fl = [19.4, 5.9, 1.2]; sw_holes = 15; sw_lever = [3, 3, 6]; sw_travel = 3.2;
sw_body_dim = [11.4, 4.8, 8.4];
sw_wire = 3;                   // room for the wires soldered to the leads
sw_x = 11.5;
sw_z = 6;                      // switch axis above the lid

// ---------- layout (inner coordinates) ----------
Wi = bat[0] + 2*3;             // 3 mm beside the battery for wire routing
btn_y0 = 8 + cap_d_fl/2;       // centre of button 1
btn_c = [for (i = [0:2]) [(i - 1)*btn_dx, btn_y0 + i*btn_dy]];
// board grid: the longer lead pitch (12.7) is vertical -> grid holes at x = k*2.54, y = button 2 + (m + 0.5)*2.54
function grid_pt(k, m) = [k*2.54, btn_c[1][1] + (m + 0.5)*2.54];
perf_posts = [grid_pt(-8, -8), grid_pt(8, -8), grid_pt(8, -2), grid_pt(-8, 3)];
perf_w  = 46;
perf_y0 = 0.5;                                 // bottom edge of the board
perf_y1 = btn_c[2][1] + 6.35 + 1.2;            // top edge: above the leads of button 3
disp_y0 = 40;                                  // bottom edge of the display PCB
bat_y0  = disp_y0 + 0.3;                       // bottom edge of the battery
Hi = disp_y0 + oled_pcb[1] + 4;                // room above the display for wires and the lid screw posts

perf_front = cap_bottom + cap_fl_h + fl_gap;   // inside of the front -> button board (8.25)
Di = 22.5;                                     // inner depth
W = Wi + 2*wall; H = Hi + 2*wall; D = Di + wall + back_t;
zf = D - wall;                                 // inner face of the front
zl = back_t;                                   // inner face of the lid
function iy(y) = wall + y;

bat_zf = zf - oled_glass - oled_pcb[2] - oled_back - 1.0;   // front face of the battery (1 mm behind the display components)
bat_zb = bat_zf - bat[2];                                   // back face of the battery
bat_tape = 0.5;                                // double-sided tape between the supports and the battery
bat_clr  = 0.4;                                // battery clearance in the corner guides
bat_guide = [1.2, 7, 4];                       // corner guide: thickness, arm length, height above the battery back
bat_exit  = 8;                                 // free corner for the battery leads (bottom left)
oled_c = [0, iy(disp_y0 + oled_pcb[1]/2)];
va_c   = [0, iy(disp_y0 + oled_pcb[1] - oled_va_top - oled_va/2)];
esp_pos = [esp_x, iy(0.3)];
bmi_pos = [-bmi[0]/2, iy(bat_y0 + 4)];          // bottom left corner
buz_c = [16.5, iy(22.5)];                       // buzzer on the lid
lid_scr_y = iy(10);  lid_scr_z = zl + 3;        // side screws of the lid
lid_blk = [4.4, 6, 5.5];
top_scr = [for (sx = [-1, 1]) [sx*(Wi/2 - 4), iy(Hi - 4)]];
bat_sup = [[-21, iy(bat_y0 + 5)], [-21, iy(bat_y0 + bat[1] - 5)], [21, iy(bat_y0 + 5)], [21, iy(bat_y0 + bat[1] - 5)]];

echo(str("Outer size: ", W, " x ", H, " x ", D, " mm"));
echo(str("Cap protrudes above the front: ", cap_h - cap_fl_h - wall + fl_gap, " mm"));

// ---------- shapes ----------
module ring(R, r) rotate_extrude() translate([R - r, 0]) circle(r);
module rbox(w, h, d, R, r) hull() for (sx = [-1, 1], yy = [R, h - R], zz = [r, d - r])
  translate([sx*(w/2 - R), yy, zz]) ring(R, r);
module cavity() translate([0, wall, back_t - 1]) rbox(Wi, Hi, Di + 1.01, R_plan - wall, 0.8);

// ---------- front (shell) ----------
module shell() difference() {
  rbox(W, H, D, R_plan, r_edge);
  cavity();
  translate([va_c[0], va_c[1], zf - 0.01]) hull() {              // window with a chamfer
    cube([oled_va + 0.6, oled_va + 0.6, 0.02], center = true);
    translate([0, 0, wall + 0.02]) cube([oled_va + 0.6 + 2*wall, oled_va + 0.6 + 2*wall, 0.02], center = true);
  }
  for (b = btn_c) translate([b[0], iy(b[1]), zf - 1]) cylinder(d = cap_hole, h = wall + 2);
  translate([esp_x + esp[0]/2, -1, zl + usb_z]) {                 // USB-C + pocket for the plug body
    hull() for (sx = [-1, 1]) translate([sx*3.4, 0, 0]) rotate([-90, 0, 0]) cylinder(d = 4.2, h = wall + 2);
    hull() for (sx = [-1, 1]) translate([sx*3.2, 0, 0]) rotate([-90, 0, 0]) cylinder(d = 7.4, h = 1 + wall - 0.8);
  }
  translate([sw_x, -1, zl + sw_z]) {                              // switch: lever slot + 2 holes
    translate([0, wall/2 + 1, 0]) cube([sw_lever[0] + sw_travel + 0.8, wall + 2.2, sw_lever[1] + 0.8], center = true);
    for (sx = [-1, 1]) translate([sx*sw_holes/2, 0, 0]) rotate([-90, 0, 0]) cylinder(d = hole_m2, h = wall + 2);
  }
  for (sx = [-1, 1]) translate([sx*(W/2 + 1), lid_scr_y, lid_scr_z]) rotate([0, sx < 0 ? 90 : -90, 0]) {
    cylinder(d = hole_m2, h = wall + 2); cylinder(d = head_m2, h = 2);   // side screws of the lid, head sunk 1 mm
  }
}
module front_inner() {
  // display: 4 supports with pins (heat-stake them)
  for (sx = [-1, 1], sy = [-1, 1])
    translate([oled_c[0] + sx*oled_holes[0]/2, oled_c[1] + sy*oled_holes[1]/2, zf - oled_glass]) {
      // support under the PCB; the bottom ones are trimmed so they stay clear of the glass
      intersection() {
        cylinder(d = 4.5, h = oled_glass + 0.8);
        if (sy < 0) translate([-5, -5, -1]) cube([10, 5 + (oled_pcb[1] - oled_glass_top - oled_glass_wh[1]) - (oled_pcb[1] - oled_holes[1])/2 - 0.6, 5]);
        else translate([-5, -5, -1]) cube([10, 10, 5]);
      }
      translate([0, 0, -oled_pcb[2] - 1.3]) cylinder(d = 1.9, h = oled_pcb[2] + 1.3 + 0.01);
    }
  // button board: 4 M2 posts on grid holes
  for (p = perf_posts) translate([p[0], iy(p[1]), zf - perf_front])
    difference() { cylinder(d = 5, h = perf_front + 0.8); translate([0, 0, -1]) cylinder(d = pilot_m2, h = perf_front); }
  // top posts for the lid screws
  for (p = top_scr) translate([p[0], p[1], zl])
    difference() { cylinder(d = 6, h = Di + 0.5); translate([0, 0, -1]) cylinder(d = pilot_m2, h = 11); }
}
module front_part() intersection() {
  union() { shell(); front_inner(); }
  translate([-W, -1, back_t]) cube([2*W, H + 2, D]);
}

// ---------- lid ----------
module esp_cradle() {
  for (sx = [0, 1]) translate([esp_pos[0] + sx*(esp[0] + 0.3) - (1 - sx)*1.8, esp_pos[1] + 2, zl - 0.01])
    cube([1.5, esp[1] - 4, esp_pcb_z + esp_pcb_t + 1.2]);                  // side rails
  for (sx = [0, 1]) translate([esp_pos[0] + sx*(esp[0] - 2), esp_pos[1] + 2, zl - 0.01])
    cube([2, esp[1] - 4, esp_pcb_z]);                                      // ledges under the PCB edges
  translate([esp_pos[0] + 3, esp_pos[1] + esp[1] + 0.3, zl - 0.01])
    cube([esp[0] - 6, 2, esp_pcb_z + esp_pcb_t + 1.5]);                    // back stop against the plug force
}
module lid_inner() {
  esp_cradle();
  for (i = [-1, 1]) translate([bmi_pos[0] + bmi[0]/2 + i*bmi_holes/2, bmi_pos[1] + bmi[1] - bmi_hole_e, zl - 0.01])
    difference() { cylinder(d = 5.5, h = bmi_post_h); translate([0, 0, 0.8]) cylinder(d = pilot_m2, h = bmi_post_h); }
  // the battery sits on the lid: 4 supports (tape on top) + 4 L-shaped corner guides
  for (p = bat_sup) translate([p[0], p[1], zl - 0.01]) cylinder(d = 6, h = bat_zb - bat_tape - zl + 0.01);
  for (sx = [-1, 1], sy = [-1, 1]) {
    cx = sx*(bat[0]/2 + bat_clr);                                   // battery corner + clearance
    cy = iy(bat_y0 + bat[1]/2) + sy*(bat[1]/2 + bat_clr);
    hz = bat_zb - zl + bat_guide[2];
    if (sx < 0 && sy < 0) {
      // bottom left: the battery leads leave from this corner (protection PCB on the left short side),
      // so the corner stays free and the arms start bat_exit from it
      translate([cx - bat_guide[0], cy + bat_exit, zl - 0.01]) cube([bat_guide[0], bat_guide[1], hz]);
      translate([cx + bat_exit, cy - bat_guide[0], zl - 0.01]) cube([bat_guide[1], bat_guide[0], hz]);
    } else {
      translate([cx + (sx < 0 ? -bat_guide[0] : 0), cy - (sy < 0 ? bat_guide[0] : bat_guide[1]), zl - 0.01])
        cube([bat_guide[0], bat_guide[1] + bat_guide[0], hz]);         // arm along the short side (incl. the corner)
      translate([cx - (sx < 0 ? 0 : bat_guide[1]) + (sx < 0 ? -0.5 : 0), cy + (sy < 0 ? -bat_guide[0] : 0), zl - 0.01])
        cube([bat_guide[1] + 0.5, bat_guide[0], hz]);                  // arm along the long side (0.5 overlap into the other arm)
    }
  }
  translate([buz_c[0], buz_c[1], zl - 0.01]) difference() {                         // ring for the buzzer
    cylinder(d = buz_d + 0.4 + 2*1.2, h = 4); translate([0, 0, -1]) cylinder(d = buz_d + 0.4, h = 6);
  }
  for (sx = [-1, 1]) translate([sx < 0 ? -Wi/2 + 0.3 : Wi/2 - 0.3 - lid_blk[0], lid_scr_y - lid_blk[1]/2, zl - 0.01])
    cube([lid_blk[0], lid_blk[1], lid_blk[2]]);                                     // blocks for the side screws
}
module back_part() difference() {
  union() {
    intersection() { rbox(W, H, D, R_plan, r_edge); translate([-W, -1, -1]) cube([2*W, H + 2, back_t + 1]); }
    translate([0, wall + 0.3, back_t - 0.01]) difference() {                        // lip
      rbox(Wi - 0.6, Hi - 0.6, 2, R_plan - wall - 0.3, 0.3);
      translate([0, 1.2, -1]) rbox(Wi - 3, Hi - 3, 4, R_plan - wall - 1.5, 0.3);
      for (p = top_scr) translate([p[0], p[1] - wall - 0.3, -1]) cylinder(d = 6.6, h = 5);
      translate([esp_x - 0.5 - 0, -1, -1]) cube([esp[0] + 1, 4, 4]);   // notch under the microESP (uSup connector)
    }
    lid_inner();
  }
  for (p = top_scr) translate([p[0], p[1], -1]) { cylinder(d = hole_m2, h = 10); cylinder(d = head_m2, h = 2.2); }
  for (sx = [-1, 1]) translate([sx*(Wi/2 + 0.1), lid_scr_y, lid_scr_z]) rotate([0, sx < 0 ? 90 : -90, 0])
    cylinder(d = pilot_m2, h = lid_blk[0]);
  for (a = [0:60:359]) translate([buz_c[0] + 3.2*cos(a), buz_c[1] + 3.2*sin(a), -1]) cylinder(d = 1.6, h = 5);
  translate([buz_c[0], buz_c[1], -1]) cylinder(d = 1.6, h = 5);
}

// ---------- components (for previews and the collision check) ----------
module c_oled() {
  translate([oled_c[0] - oled_pcb[0]/2, oled_c[1] - oled_pcb[1]/2, zf - oled_glass - oled_pcb[2]]) difference() {
    cube(oled_pcb);
    for (sx = [-1, 1], sy = [-1, 1]) translate([oled_pcb[0]/2 + sx*oled_holes[0]/2, oled_pcb[1]/2 + sy*oled_holes[1]/2, -1]) cylinder(d = 2.2, h = 4);
  }
  translate([-oled_glass_wh[0]/2, oled_c[1] + oled_pcb[1]/2 - oled_glass_top - oled_glass_wh[1], zf - oled_glass]) cube([oled_glass_wh[0], oled_glass_wh[1], oled_glass - 0.02]);
  translate([-14, oled_c[1] - oled_pcb[1]/2 + 6, zf - oled_glass - oled_pcb[2] - oled_back]) cube([28, 34, oled_back]); // SMD parts on the back
  // factory pin header (4 pins, 2.54 pitch, 1.5 mm from the top edge): plastic 2.54 + pins 6 mm back, wires soldered to the pin ends
  translate([oled_hdr_x0, oled_c[1] + oled_pcb[1]/2 - 1.5 - 1.27 - 0.5, zf - oled_glass - oled_pcb[2] - 2.54]) cube([oled_hdr_w, 2.54 + 1, 2.54]);
  translate([oled_hdr_x0, oled_c[1] + oled_pcb[1]/2 - 1.5 - 1.27 - 0.5, zf - oled_glass - oled_pcb[2] - 2.54 - 6 - oled_hdr_wire]) cube([oled_hdr_w, 2.54 + 1, 6 + oled_hdr_wire]);
}
module c_battery() translate([-bat[0]/2, iy(bat_y0), bat_zb]) cube(bat);
module c_bmi() translate([bmi_pos[0], bmi_pos[1], zl + bmi_post_h]) {
  difference() { cube([bmi[0], bmi[1], 1.6]); for (i = [-1, 1]) translate([bmi[0]/2 + i*bmi_holes/2, bmi[1] - bmi_hole_e, -1]) cylinder(d = 3, h = 4); }
  translate([3, 1, 1.6]) cube([bmi[0] - 6, 6, bmi_comp]);
  for (i = [-1, 1]) translate([bmi[0]/2 + i*bmi_holes/2, bmi[1] - bmi_hole_e, 1.6]) cylinder(d = 5, h = bmi_head);  // screw heads
}
module c_esp() translate([esp_pos[0], esp_pos[1], zl]) {
  translate([0, 0, esp_pcb_z]) cube([esp[0], esp[1], esp_pcb_t]);
  translate([esp[0]/2 - 3, 1, 0.05]) cube([6, 4.2, esp_pcb_z - 0.05]);                   // uSup
  translate([esp[0]/2 - 4.47, -0.2, esp_pcb_z + esp_pcb_t]) cube([8.94, 7.3, 3.2]);       // USB-C
  translate([3, 9, esp_pcb_z + esp_pcb_t]) cube([13.2, 16.6, 2.4]);                       // module
}
module c_board() {
  translate([-perf_w/2, iy(perf_y0), zf - perf_front - perf_t]) cube([perf_w, perf_y1 - perf_y0, perf_t]);
  for (b = btn_c) {
    translate([b[0] - 6, iy(b[1]) - 6, zf - perf_front]) cube(sw_body);
    for (sx = [-1, 1], sy = [-1, 1]) translate([b[0] + sx*2.54, iy(b[1] + sy*6.35), zf - perf_front - perf_t - solder_h]) cylinder(d = 2, h = solder_h);
  }
  for (p = perf_posts) translate([p[0], iy(p[1]), zf - perf_front - perf_t - 1.3]) cylinder(d = 3.8, h = 1.3); // screw heads
}
module c_caps() for (b = btn_c) translate([b[0], iy(b[1]), zf - perf_front + cap_bottom]) {
  cylinder(d = cap_d_fl, h = cap_fl_h); cylinder(d = cap_d_top, h = cap_h);
}
module c_buzzer() translate([buz_c[0], buz_c[1], zl]) cylinder(d = buz_d, h = buz_h);
module c_switch() translate([sw_x, wall, zl + sw_z]) {
  translate([-sw_fl[0]/2, 0, -sw_fl[1]/2]) cube([sw_fl[0], sw_fl[2], sw_fl[1]]);
  translate([-sw_body_dim[0]/2, sw_fl[2], -sw_body_dim[1]/2]) cube([sw_body_dim[0], sw_body_dim[2], sw_body_dim[1]]);
  for (sx = [-1, 1]) translate([sx*sw_holes/2, sw_fl[2], 0]) rotate([-90, 0, 0]) cylinder(d = 4.6, h = 1.6, $fn = 6);  // nuts
}
module c_switch_wires() translate([sw_x - sw_body_dim[0]/2, wall + sw_fl[2] + sw_body_dim[2], zl + sw_z - sw_body_dim[1]/2]) cube([sw_body_dim[0], sw_wire, sw_body_dim[1]]);
module parts() {
  color("darkslategray") c_oled(); color("silver") c_battery(); color("purple") c_bmi();
  color("royalblue") c_esp(); color("burlywood") c_board(); color("orange") c_caps();
  color("gold") c_buzzer(); color("red") c_switch();
}

if (part == "front") front_part();
else if (part == "back") back_part();
else if (part == "print_front") translate([0, H, D]) rotate([180, 0, 0]) front_part();   // front face down
else if (part == "print_back") back_part();                                             // outer face down
else if (part == "c_oled") c_oled();
else if (part == "c_battery") c_battery();
else if (part == "c_bmi") c_bmi();
else if (part == "c_esp") c_esp();
else if (part == "c_board") c_board();
else if (part == "c_caps") c_caps();
else if (part == "c_buzzer") c_buzzer();
else if (part == "c_switch") c_switch();
else if (part == "c_switch_wires") c_switch_wires();
else if (part == "inside") { color("lightsteelblue") front_part(); parts(); }
else if (part == "lid") { color("steelblue") back_part(); color("royalblue") c_esp(); color("purple") c_bmi(); color("gold") c_buzzer(); }
else if (part == "lidbat") { color("steelblue") back_part(); color("royalblue") c_esp(); color("purple") c_bmi(); color("gold") c_buzzer(); color("silver", 0.55) c_battery(); }
else if (part == "closed") { color("lightsteelblue") front_part(); color("steelblue") back_part(); }
else if (part == "cutaway") intersection() {
  union() { color("lightsteelblue") front_part(); color("steelblue") back_part(); parts(); }
  translate([-W, -1, -1]) cube([W - 12, H + 2, D + 2]);
}
else { color("lightsteelblue", 0.35) front_part(); color("steelblue", 0.6) back_part(); parts(); }
