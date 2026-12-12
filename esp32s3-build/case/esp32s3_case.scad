// Wireless Peripheral Bridge - ESP32-S3 case (base + lid)
// OpenSCAD (free, openscad.org). Measure your board, adjust the numbers below, press F6, then File > Export > STL.
// Command line:  openscad -D 'part="base"' -o base.stl esp32s3_case.scad   (part = "base" | "lid" | "assembly")
// Print: PLA/PETG, 0.2 mm layers, 3 walls, 20% infill, no supports (lid prints top-face down).

part = "assembly";

/* [Your parts - measure with a ruler or calipers] */
board_l   = 70;     // ESP32-S3 board length incl. USB connectors (official DevKitC-1: 62.7, most clones: 69)
board_w   = 25.6;   // board width (25.4 + clearance)
pcb_t     = 1.6;
pcb_z     = 14;     // height of the board's underside above the floor: room for the header pins + soldered wires
                    // (raise to ~22 if you use plug-on Dupont jumper wires instead of soldering)
port_slot = [27, 8];      // width x height of the opening for the two USB-C (or micro-USB) plugs
usba_cut  = [13.8, 6.4];  // USB-A socket opening (standard socket shell is 13.1 x 5.7)
usba_shelf_h = 8;         // height of the shelf the USB-A breakout PCB sits on
usba_pcb_t   = 1.6;

/* [Case] */
wall = 2.4;  floor_t = 2.0;  lid_t = 2.0;
in_l = 102;  in_w = 40;  in_h = 26;      // inside size
boss_d = 6.5;  pilot_d = 2.5;  screw_d = 3.4;  head_d = 6.2;   // M3 x 8-10 mm self-tapping screws
lip_h = 3;  lip_t = 1.2;  fit = 0.25;
$fn = 48;

out_l = in_l + 2 * wall;  out_w = in_w + 2 * wall;  base_h = floor_t + in_h;
bo = wall + boss_d / 2 - 0.6;         // boss centre: sunk 0.6 mm into the walls so they fuse solidly
corner = [[bo, bo], [out_l - bo, bo], [bo, out_w - bo], [out_l - bo, out_w - bo]];
cy = out_w / 2;                       // centre line (board and USB-A are centred across the width)
pcb_top = floor_t + pcb_z + pcb_t;    // height of the board's top surface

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
      for (c = corner) translate([c[0], c[1], 0]) cylinder(d = boss_d, h = base_h);       // lid screw bosses
      translate([wall, cy - 5, 0]) cube([board_l - 4, 10, floor_t + pcb_z]);                // rib the board rests on
      translate([wall + board_l + 2, cy - 1.5, 0]) cube([2, 3, floor_t + pcb_z + 4]);       // end stop for the board
      translate([out_l - wall - 22, cy - 12, 0]) cube([22, 24, floor_t + usba_shelf_h]);   // USB-A breakout shelf
    }
    for (c = corner) translate([c[0], c[1], floor_t + 2]) cylinder(d = pilot_d, h = base_h);
    // power / COM port opening (both USB ports of the board)
    translate([-1, cy - port_slot[0] / 2, pcb_top - 1]) cube([wall + 2, port_slot[0], port_slot[1]]);
    // USB-A socket opening
    usba_z = floor_t + usba_shelf_h + usba_pcb_t + 5.7 / 2;
    translate([out_l - wall - 1, cy - usba_cut[0] / 2, usba_z - usba_cut[1] / 2]) cube([wall + 2, usba_cut[0], usba_cut[1]]);
    // engraved labels on the end walls
    translate([0.6, cy, pcb_top - 4]) rotate([90, 0, -90]) linear_extrude(1)
      text("POWER", size = 3.2, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
    translate([out_l - 0.6, cy, floor_t + usba_shelf_h + 12]) rotate([90, 0, 90]) linear_extrude(1)
      text("DEVICES", size = 3.2, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
  }
}

module lid() {
  // modelled upside down (top face on the print bed)
  difference() {
    union() {
      rounded_box([out_l, out_w, lid_t]);
      translate([wall + fit, wall + fit, lid_t]) difference() {
        cube([in_l - 2 * fit, in_w - 2 * fit, lip_h]);
        translate([lip_t, lip_t, -1]) cube([in_l - 2 * fit - 2 * lip_t, in_w - 2 * fit - 2 * lip_t, lip_h + 2]);
      }
    }
    for (c = corner) {
      translate([c[0], c[1], -1]) cylinder(d = screw_d, h = lid_t + lip_h + 2);
      translate([c[0], c[1], -0.01]) cylinder(d1 = head_d, d2 = screw_d, h = 1.6);      // countersink
      translate([c[0], c[1], lid_t - 0.01]) cylinder(d = boss_d + 1, h = lip_h + 1);     // clear the bosses
    }
    // thin window over the status LED end: print the lid in white/natural PLA and the LED shines through
    translate([wall + 4, cy - 10, 0.8]) cube([16, 20, lid_t]);
    // engraved title (mirrored because the lid prints upside down; flip it over its long edge)
    translate([out_l / 2 + 6, cy - 4, -0.01]) mirror([0, 1, 0]) linear_extrude(0.6)
      text("WIRELESS BRIDGE", size = 5, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
    translate([out_l / 2 + 6, cy + 5, -0.01]) mirror([0, 1, 0]) linear_extrude(0.6)
      text("Bluetooth  ·  WiFi", size = 3.4, halign = "center", valign = "center", font = "Liberation Sans");
  }
}

module dummy_parts() {   // only for the assembly preview
  color("#1d3b5a") translate([wall, cy - 25.4 / 2, floor_t + pcb_z]) cube([board_l - 1, 25.4, pcb_t]);
  color("#c9ccd1") translate([wall + 30, cy - 9, pcb_top]) cube([25, 18, 3.1]);
  color("#bfc3c8") for (dy = [-6.5, 6.5]) translate([wall, cy + dy - 4.5, pcb_top]) cube([7.5, 9, 3.2]);
  color("#2b2b2b") translate([out_l - wall - 21, cy - 9, floor_t + usba_shelf_h]) cube([20, 18, usba_pcb_t]);
  color("#c8c8c8") translate([out_l - wall - 14, cy - 6.55, floor_t + usba_shelf_h + usba_pcb_t]) cube([14, 13.1, 5.7]);
}

if (part == "base") base();
else if (part == "lid") lid();
else {
  base();
  dummy_parts();
  color("white", 0.35) translate([0, out_w, base_h + lid_t + 25]) rotate([180, 0, 0]) lid();
}
