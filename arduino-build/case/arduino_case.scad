// Wireless Peripheral Bridge - Arduino Uno + USB Host Shield + RN-42 case (base + lid)
// OpenSCAD (free, openscad.org). Check the numbers below against your boards, press F6, then File > Export > STL.
// Command line:  openscad -D 'part="base"' -o base.stl arduino_case.scad   (part = "base" | "lid" | "assembly")
// Print: PLA/PETG, 0.2 mm layers, 3 walls, 20% infill, no supports (lid prints top-face down).
// The Uno is held by 4 M3 x 6 mm screws (or self-tapping M2.5) into the standoffs.

part = "assembly";

/* [Arduino Uno R3 - standard layout, origin = board's lower-left corner, USB on the left edge] */
uno = [68.6, 53.3];
uno_holes = [[13.97, 2.54], [15.24, 50.8], [66.04, 7.62], [66.04, 35.56]];
usbb_y = [38.1, 50.2];   usbb_h = 11.5;    // USB-B socket span along the left edge, height above the PCB
jack_y = [3.3, 12.3];    jack_h = 11.5;    // barrel jack
standoff_h = 4;

/* [USB Host Shield - clones differ, so the USB-A opening is a long slot] */
shield_gap = 11;          // Uno PCB top to shield PCB bottom (stacking header height)
usba_slot_y = [6, 47];    // slot span along the left edge
usba_slot_h = 9;          // slot height above the shield PCB (a USB-A plug body is ~8 mm)

/* [Bluetooth module bay (right of the Uno)] */
bay_l = 26;               // room for an RN-42 adapter or HC-05 breakout (~16 x 37 mm) on double-sided tape

/* [Case] */
wall = 2.4;  floor_t = 2.0;  lid_t = 2.0;  pcb_t = 1.6;
uno_x = 4.2;              // Uno edge to inner left wall: puts the USB-B face flush with the outside
in_l = uno_x + uno[0] + 3 + bay_l;  in_w = uno[1] + 2.6;
in_h = standoff_h + pcb_t + shield_gap + pcb_t + usba_slot_h + 4;
boss_d = 6.5;  pilot_d = 2.5;  screw_d = 3.4;  head_d = 6.2;
lip_h = 3;  lip_t = 1.2;  fit = 0.25;
$fn = 48;

out_l = in_l + 2 * wall;  out_w = in_w + 2 * wall;  base_h = floor_t + in_h;
uno_o = [wall + uno_x, wall + 1.3];                 // where the Uno's origin sits in the case
uno_top = floor_t + standoff_h + pcb_t;
shield_top = uno_top + shield_gap + pcb_t;
bo = wall + boss_d / 2 - 0.6;
bosses = [[out_l - bo, bo], [out_l - bo, out_w - bo]];   // lid screws at the bay end; the lip holds the other end

module rounded_box(size, r = 3) {
  hull() for (x = [r, size[0] - r], y = [r, size[1] - r]) translate([x, y, 0]) cylinder(r = r, h = size[2]);
}

module base() {
  difference() {
    union() {
      difference() {
        rounded_box([out_l, out_w, base_h]);
        translate([wall, wall, floor_t]) cube([in_l, in_w, in_h + 1]);
      }
      for (h = uno_holes) translate([uno_o[0] + h[0], uno_o[1] + h[1], 0]) cylinder(d = 6, h = floor_t + standoff_h);
      for (b = bosses) translate([b[0], b[1], 0]) cylinder(d = boss_d, h = base_h);
      translate([uno_o[0] + uno[0] + 1.5, wall, 0]) cube([1.6, in_w, floor_t + 6]);   // low wall: Uno | BT bay
    }
    for (h = uno_holes) translate([uno_o[0] + h[0], uno_o[1] + h[1], 1]) cylinder(d = pilot_d, h = 20);
    for (b = bosses) translate([b[0], b[1], floor_t + 2]) cylinder(d = pilot_d, h = base_h);
    // left wall: USB-B, barrel jack, shield USB-A slot
    translate([-1, uno_o[1] + usbb_y[0] - 0.6, uno_top - 0.5]) cube([wall + 2, usbb_y[1] - usbb_y[0] + 1.2, usbb_h + 0.5]);
    translate([-1, uno_o[1] + jack_y[0] - 1, uno_top - 0.5]) cube([wall + 2, jack_y[1] - jack_y[0] + 2, jack_h + 0.5]);
    translate([-1, uno_o[1] + usba_slot_y[0], shield_top - 0.5]) cube([wall + 2, usba_slot_y[1] - usba_slot_y[0], usba_slot_h]);
    // labels on the left wall
    translate([0.6, uno_o[1] + (usbb_y[0] + usbb_y[1]) / 2, uno_top - 3.2]) rotate([90, 0, -90]) linear_extrude(1)
      text("POWER", size = 2.8, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
    translate([0.6, uno_o[1] + 26.5, shield_top + usba_slot_h + 2.4]) rotate([90, 0, -90]) linear_extrude(1)
      text("KEYBOARD / MOUSE", size = 2.8, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
  }
}

module lid() {
  difference() {
    union() {
      rounded_box([out_l, out_w, lid_t]);
      translate([wall + fit, wall + fit, lid_t]) difference() {
        cube([in_l - 2 * fit, in_w - 2 * fit, lip_h]);
        translate([lip_t, lip_t, -1]) cube([in_l - 2 * fit - 2 * lip_t, in_w - 2 * fit - 2 * lip_t, lip_h + 2]);
      }
    }
    for (b = bosses) {
      translate([b[0], b[1], -1]) cylinder(d = screw_d, h = lid_t + lip_h + 2);
      translate([b[0], b[1], -0.01]) cylinder(d1 = head_d, d2 = screw_d, h = 1.6);
      translate([b[0], b[1], lid_t - 0.01]) cylinder(d = boss_d + 1, h = lip_h + 1);
    }
    translate([out_l / 2, out_w / 2 - 5, -0.01]) mirror([0, 1, 0]) linear_extrude(0.6)
      text("WIRELESS BRIDGE", size = 6, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
    translate([out_l / 2, out_w / 2 + 6, -0.01]) mirror([0, 1, 0]) linear_extrude(0.6)
      text("Arduino  ·  Bluetooth", size = 3.8, halign = "center", valign = "center", font = "Liberation Sans");
  }
}

module dummy_parts() {   // only for the assembly preview
  color("#16697a") translate([uno_o[0], uno_o[1], uno_top - pcb_t]) cube([uno[0], uno[1], pcb_t]);
  color("#c8c8c8") translate([uno_o[0] - 6.3, uno_o[1] + usbb_y[0], uno_top]) cube([16, usbb_y[1] - usbb_y[0], 10.9]);
  color("#222") translate([uno_o[0] - 1.8, uno_o[1] + jack_y[0], uno_top]) cube([13.5, jack_y[1] - jack_y[0], 11]);
  color("#0e4f86") translate([uno_o[0], uno_o[1], shield_top - pcb_t]) cube([uno[0], uno[1], pcb_t]);
  color("#c8c8c8") translate([uno_o[0], uno_o[1] + 20, shield_top]) cube([14, 13.1, 5.7]);
  color("#111") translate([uno_o[0] + uno[0] + 6, wall + 9, floor_t]) cube([16, 37, 5]);
}

if (part == "base") base();
else if (part == "lid") lid();
else {
  base();
  dummy_parts();
  color("white", 0.35) translate([0, out_w, base_h + lid_t + 25]) rotate([180, 0, 0]) lid();
}
