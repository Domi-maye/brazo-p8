// =====================================================================
//  gripper_module.scad  —  two-jaw gripper (5th DOF) on the wrist yoke.
//
//  Parts:
//    "body"       stem (bolts into the wrist yoke exactly like a joint box:
//                 same screws + pins) + servo plate + idler axle
//    "jaw_drive"  sits on the SG90 horn (horn screw clamps it)
//    "jaw_idle"   turns on the printed axle, geared 1:1 to the drive jaw
//    "washer"     printed washer that holds the idle jaw on its axle
//    "assembly"   preview only
//
//  Coordinates: BOX coordinates of the next joint (wrist axis = X at
//  y = -L, the gripper points +Y). The jaws turn about Z, in front of the
//  servo plate. The SG90 body passes through the plate and sits behind it.
//
//  Teaching: the gripper is NOT back-driven. It stays powered while the
//  arm servos are off; a button records "open"/"close".
// =====================================================================
include <arm_params.scad>
use <base_module.scad>    // gear2d()
use <joint_module.scad>   // servo_arm(), pot_arm() for the preview

part  = "assembly";   // "body" | "jaw_drive" | "jaw_idle" | "washer" | "assembly"
open  = 30;           // jaw angle for the preview (0 = closed, foam touching)

ax_d     = 7;                         // printed idler axle
wash_d   = 12;  wash_t = 1.5;         // printed washer
plate_y1 = gr_yg + 13;                // top edge of the servo plate
plate_x  = gr_x + 8;                  // half width of the servo plate
sg_top   = 7.05;                      // [MEASURED] SG90 body top above the tabs (preview only)

// ---------------------------------------------------------------- body
module gr_body() {
    difference() {
        union() {
            // stem: same outside as a joint box stem, solid
            translate([x_p_out, y_bot, -hz]) cube([x_s_out - x_p_out, gr_stem_top - y_bot, 2*hz]);
            // servo plate
            translate([-plate_x, gr_stem_top - 0.01, gr_zb]) cube([2*plate_x, plate_y1 - gr_stem_top + 0.01, gr_plate_t]);
            // idler boss + axle
            translate([gr_x, gr_yg, gr_zf - 0.01]) {
                cylinder(r = 6, h = gr_z0 - 0.3 - gr_zf + 0.01);
                cylinder(d = ax_d, h = gr_z0 + gr_t + 0.4 - gr_zf + 0.01);
            }
        }
        // arm screws (self-tapping) from both sides, same depths as a joint box
        translate([x_s_out - bite_s, arm_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_pilot, h = bite_s + 1, $fn = 24);
        translate([x_p_out - 1, arm_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_pilot, h = bite_p + 1, $fn = 24);
        // anti-rotation pin holes
        translate([x_s_out - pin_len - 0.5, pin_y, 0]) rotate([0, 90, 0]) cylinder(d = pin_d + 2*clr, h = pin_len + 1.5, $fn = 32);
        translate([x_p_out - 1, pin_y, 0]) rotate([0, 90, 0]) cylinder(d = pin_d + 2*clr, h = pin_len + 1.5, $fn = 32);
        // SG90 body through the plate (long side along Y, shaft on the drive-jaw axis)
        translate([-gr_x - sg_w/2 - clr, sg_y0 - clr, gr_zb - 1]) cube([sg_w + 2*clr, sg_len + 2*clr, gr_plate_t + 2]);
        // slotted pilots for the SG90 tab screws
        for (s = [-1, 1]) hull() for (d = [-sv_hole_slot, sv_hole_slot])
            translate([-gr_x, sg_ctr + s*sg_hole_sp/2 + d, gr_zb - 1]) cylinder(d = sv_hole_d, h = gr_plate_t + 2, $fn = 24);
        // idler axle screw (arm screw, self-tapping), through
        translate([gr_x, gr_yg, gr_zb - 1]) cylinder(d = arm_pilot, h = 60, $fn = 24);
        // cable hole from the SG90 down the stem side (servo cable -> wrist box)
        translate([-gr_x, gr_stem_top - 3, gr_zb - 1]) cylinder(d = 4, h = gr_plate_t + 2, $fn = 24);
    }
}

// ---------------------------------------------------------------- jaws
// one finger, drawn for the drive jaw (pivot at the origin, closing towards +X)
module finger2d() {
    hull() {
        circle(r = 5);
        translate([0, sgh_len]) circle(r = sgh_tip_d/2 + clr + 1.6);
        translate([gr_x - foam_t - finger_w, finger_len - pad_len]) square([finger_w, pad_len]);
    }
}
module jaw_drive() {
    difference() {
        linear_extrude(gr_t) union() { gear2d(gr_m, gr_teeth); finger2d(); }
        // horn pocket on the back face, horn pointing along the finger (+Y)
        translate([0, 0, -0.01]) linear_extrude(sgh_t + 0.01)
            hull() { circle(d = sgh_hub_d + 2*clr); translate([0, sgh_len]) circle(d = sgh_tip_d + 2*clr); }
        // horn screw: thread passes, head clamps a thin ledge
        translate([0, 0, -1]) cylinder(d = sgh_scr_d + 0.4, h = gr_t + 2, $fn = 24);
        translate([0, 0, sgh_t + horn_ledge]) cylinder(d = sgh_scr_head_d + 0.6, h = gr_t, $fn = 32);
    }
}
module jaw_idle() {
    difference() {
        linear_extrude(gr_t) union() { rotate(180/gr_teeth) gear2d(gr_m, gr_teeth); mirror([1, 0]) finger2d(); }
        translate([0, 0, -1]) cylinder(d = ax_d + 2*clr, h = gr_t + 2, $fn = 48);
    }
}
module washer() {
    difference() { cylinder(d = wash_d, h = wash_t); translate([0, 0, -1]) cylinder(d = arm_clear, h = wash_t + 2, $fn = 24); }
}

// jaws in place (a = opening angle)
module jaws_placed(a) {
    translate([-gr_x, gr_yg, gr_z0]) rotate(a) jaw_drive();
    translate([ gr_x, gr_yg, gr_z0]) rotate(-a) jaw_idle();
}

// ---------------------------------------------------------------- preview
module dummy_sg90() {
    color("RoyalBlue") translate([-gr_x, 0, gr_zf]) {
        translate([-sg_w/2, sg_y0, -sg_tab_under]) cube([sg_w, sg_len, sg_tab_under + sg_top]);
        translate([-sg_w/2, sg_ctr - sg_tab_len/2, 0]) cube([sg_w, sg_tab_len, 2.5]);
        translate([0, gr_yg, 0]) cylinder(d = 4.8, h = sg_shaft_top - sg_tab_under);
    }
}
module foam(a) {
    color("Khaki") {
        translate([-gr_x, gr_yg, gr_z0]) rotate(a)
            translate([gr_x - foam_t, finger_len - pad_len, 0]) cube([foam_t, pad_len, gr_t]);
        translate([gr_x, gr_yg, gr_z0]) rotate(-a)
            translate([-gr_x, finger_len - pad_len, 0]) cube([foam_t, pad_len, gr_t]);
    }
}

if (part == "body")      translate([0, 0, -gr_zb]) gr_body();           // back face on the bed
if (part == "jaw_drive") jaw_drive();                                    // horn side on the bed
if (part == "jaw_idle")  jaw_idle();
if (part == "washer")    washer();
if (part == "assembly") {
    color("Gainsboro") gr_body();
    dummy_sg90();
    color("LightSteelBlue") jaws_placed(open);
    foam(open);
    color("Silver") translate([gr_x, gr_yg, gr_z0 + gr_t + 0.4]) washer();
    // wrist yoke arms (they carry this part like the next joint box)
    color("SlateGray", 0.8) translate([0, -L, 0]) { servo_arm(); pot_arm(); }
}
