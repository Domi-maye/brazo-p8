// =====================================================================
//  tolerance_test.scad  —  print this FIRST, on the printer you will use.
//  Three columns = three clearances (1 dot = 0.2, 2 dots = 0.3, 3 dots = 0.4 mm
//  per side). Each column tests every fit the joint module depends on:
//    1. MG90S pocket + slotted tab-screw holes (crosshair marks the
//       expected shaft axis: if the shaft is off the cross, fix sv_shaft_off)
//    2. Pot bushing hole with 4 tab slots (note which slot the pot's tab
//       uses relative to its pins -> set pot_tab_angle)
//    3. M3 clearance hole + M3 pilot hole (screw tapping into PLA)
//    4. Pot-shaft hub with set-screw hole (should slide on, then clamp)
//    5. Servo-horn pocket (horn should press in without play)
//  Pick the clearance where things fit without forcing or wobble and set
//  `clr` in arm_params.scad. Print at the settings you will use for the arm.
// =====================================================================
include <arm_params.scad>

t   = 2.5;          // plate thickness (= pot wall)
col = 44;           // column width
cl  = [0.2, 0.3, 0.4];

module column(c, n) {
    difference() {
        union() {
            cube([col - 2, 114, t]);
            // pot-shaft hub
            translate([11, 76, 0]) cylinder(r = 7, h = 10);
            // horn pocket pad
            translate([21, 86, 0]) cube([18, 26, 5]);
        }
        // ---- 1. servo pocket, shaft axis at (sx, sy)
        sx = (col - 2)/2; sy = 30;
        translate([sx - sv_w/2 - c, sy + sv_y0 - c, -1]) cube([sv_w + 2*c, sv_len + 2*c, t + 2]);
        for (s = [-1, 1]) hull() for (d = [-sv_hole_slot, sv_hole_slot])
            translate([sx, sy + sv_ctr + s*sv_hole_sp/2 + d, -1]) cylinder(d = sv_hole_d, h = t + 2, $fn = 24);
        // crosshair grooves through the shaft axis (outside the pocket)
        translate([1, sy - 0.3, t - 0.5]) cube([col - 4, 0.6, 1]);
        translate([sx - 0.3, sy + sv_y1 + c + 1, t - 0.5]) cube([0.6, 3, 1]);
        // ---- 2. pot bushing hole + 4 tab slots (0/90/180/270 deg, 0 = towards +Y)
        px = 12; py = 52;
        translate([px, py, -1]) cylinder(d = pot_thread_d + 2*c, h = t + 2);
        for (a = [0, 90, 180, 270]) translate([px, py, -1]) rotate([0, 0, -a])
            translate([-pot_tab_w/2 - c, pot_tab_r[0], 0]) cube([pot_tab_w + 2*c, pot_tab_r[1] - pot_tab_r[0], t + 2]);
        // angle marker: small notch at 0 deg
        translate([px - 0.4, py + 11.5, t - 0.5]) cube([0.8, 2.5, 1]);
        // ---- 3. M3 clearance + M3 pilot
        translate([31, 50, -1]) cylinder(d = 3.0 + 2*c, h = t + 2, $fn = 32);
        translate([31, 60, -1]) cylinder(d = m3_pilot, h = t + 2, $fn = 32);   // pilot is fixed
        // ---- 4. hub bore + radial pilot for the set screw
        translate([11, 76, -1]) cylinder(d = pot_shaft_d + 2*c, h = 20);
        translate([11, 76, 6]) rotate([0, 90, 0]) cylinder(d = m3_pilot, h = 10, $fn = 24);
        // ---- 5. horn pocket
        translate([30, 91, 5 - horn_t]) linear_extrude(horn_t + 1)
            hull() { circle(d = horn_hub_d + 2*c); translate([0, horn_len]) circle(d = horn_tip_d + 2*c); }
        translate([30, 91, -1]) cylinder(d = 5.5, h = 10);
        // ---- clearance marker dots
        for (i = [0:n-1]) translate([4 + i*4, 106, t - 0.6]) cylinder(d = 2.2, h = 1, $fn = 16);
    }
}
for (i = [0:2]) translate([i*col, 0, 0]) column(cl[i], i + 1);
