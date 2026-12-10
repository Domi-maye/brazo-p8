// =====================================================================
//  pot_tab_test.scad  —  quick check (a few minutes) of the pot mounting
//  hole + anti-rotation tab slot, using the current arm_params.scad.
//  Same thickness as the box's pot wall, same clearance (clr) as the box.
//  Push the pot through from the back: the body must sit FLUSH on the plate
//  and the nut must still catch at least 2 turns of thread.
//  4 slots so it works however you turn the pot; the notch marks 0 deg.
// =====================================================================
include <arm_params.scad>

s = 2*pot_tab_r[1] + 6;   // plate size

difference() {
    translate([-s/2, -s/2, 0]) cube([s, s, pot_wall]);
    translate([0, 0, -1]) cylinder(d = pot_thread_d + 2*clr, h = pot_wall + 2);
    for (a = [0, 90, 180, 270]) rotate([0, 0, -a])
        translate([-pot_tab_w/2 - clr, pot_tab_r[0], -1])
            cube([pot_tab_w + 2*clr, pot_tab_r[1] - pot_tab_r[0], pot_wall + 2]);
    // 0 deg marker notch on the top face
    translate([-0.4, pot_tab_r[1] + 0.8, pot_wall - 0.5]) cube([0.8, 2, 1]);
}
