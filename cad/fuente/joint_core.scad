// =====================================================================
//  joint_core.scad  —  the joint-box geometry, shared by
//    joint_module.scad     (MG90S joints: elbow, wrist)
//    shoulder_module.scad  (MG945 shoulder)
//  No parameters and no parts here: include it AFTER arm_params.scad
//  (and after any overrides). Do not open it on its own.
//
//  Hooks the shoulder overrides (defaults in arm_params.scad):
//    own_scr_y, own_pin_y  where THIS box's stem takes its screw + pin
//    nx_s_out, nx_p_out    side faces of the NEXT box the arms bolt to
//    arm_cb                counterbore for the arm screw head (long blocks)
// =====================================================================

// ---------------------------------------------------------------- shapes
module rounded_box(h, x0, x1, yb) {
    // rounded top (lid side) around the joint axis + rectangular stem below
    hull() {
        translate([x0, 0, 0]) rotate([0, 90, 0]) cylinder(r = h, h = x1 - x0);
        translate([x0, yb, -h]) cube([x1 - x0, -yb, 2*h]);
        translate([x0, 0, -h]) cube([x1 - x0, h, h]);   // flat underside: prints without supports
    }
}
module outer_shape() { rounded_box(hz, x_p_out, x_s_out, y_bot); }
module inner_shape(shrink = 0) {
    rounded_box(hz_in - shrink, x_p_in + shrink, x_s_in - shrink, y_bot + wall + shrink);
}
module opening(s) { offset(delta = -s) projection(cut = true) translate([0, 0, -(hz_in - 0.05)]) inner_shape(); }
module slab(z0, z1) { translate([-100, -100, z0]) cube([200, 200, z1 - z0]); }

// ---------------------------------------------------------------- box
module box() {
    difference() {
        union() {
            difference() { outer_shape(); inner_shape(); }
            // solid bosses the arm screws tap into (one per side)
            translate([x_s_out - bite_s, own_scr_y, 0]) rotate([0, 90, 0]) cylinder(r = arm_boss_r, h = bite_s - servo_wall + 0.01);
            translate([x_p_in - 0.01, own_scr_y, 0]) rotate([0, 90, 0]) cylinder(r = arm_boss_r, h = bite_p - pot_wall + 0.01);
            // lid screw bosses
            intersection() {
                inner_shape(-0.01);
                for (p = lid_boss) translate([p[0], p[1], -hz]) cylinder(r = lid_boss_r, h = 2*hz);
            }
        }
        // open top (lid side)
        slab(hz_in, 50);
        // servo body through the servo wall
        translate([x_s_in - 1, sv_y0 - clr, -sv_w/2 - clr])
            cube([servo_wall + 2, sv_len + 2*clr, sv_w + 2*clr]);
        // slotted pilot holes for the servo tab screws
        for (s = [-1, 1]) hull() for (d = [-sv_hole_slot, sv_hole_slot])
            translate([x_s_in - 6, sv_ctr + s*sv_hole_sp/2 + d, 0])
                rotate([0, 90, 0]) cylinder(d = sv_hole_d, h = servo_wall + 7, $fn = 24);
        // pot bushing hole + anti-rotation tab slot
        translate([x_p_out - 1, 0, 0]) rotate([0, 90, 0]) cylinder(d = pot_thread_d + 2*clr, h = pot_wall + 2);
        translate([x_p_out - 1, 0, 0]) rotate([pot_tab_angle, 0, 0])
            translate([0, pot_tab_r[0], -pot_tab_w/2 - clr]) cube([pot_wall + 2, pot_tab_r[1] - pot_tab_r[0], pot_tab_w + 2*clr]);
        // arm screw pilots (self-tapping, no nuts)
        translate([x_s_out - bite_s - 0.5, own_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_pilot, h = bite_s + 1.5, $fn = 24);
        translate([x_p_out - 1, own_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_pilot, h = bite_p + 1.5, $fn = 24);
        // holes for the arms' anti-rotation pins
        translate([x_s_in - 0.5, own_pin_y, 0]) rotate([0, 90, 0]) cylinder(d = pin_d + 2*clr, h = servo_wall + 1.5, $fn = 32);
        translate([x_p_out - 1, own_pin_y, 0]) rotate([0, 90, 0]) cylinder(d = pin_d + 2*clr, h = pot_wall + 1.5, $fn = 32);
        // lid screw pilots
        for (p = lid_boss) translate([p[0], p[1], -hz_in + 1]) cylinder(d = lid_pilot, h = 30, $fn = 24);
        // cable exit through the stem bottom
        translate([0, y_bot - 1, 0]) rotate([-90, 0, 0]) cylinder(d = 9, h = wall + 2);
    }
}

// ---------------------------------------------------------------- lid
module lid() {
    difference() {
        union() {
            intersection() { outer_shape(); slab(hz_in, hz); }
            // locating lip that drops inside the box: outline of the box opening at the
            // top rim (its narrowest), shrunk by clr; attached to the lid plate
            translate([0, 0, hz_in - 1.5]) linear_extrude(1.5 + 0.01)
                difference() { opening(clr); opening(clr + 1.2); }
        }
        for (p = lid_boss) {
            translate([p[0], p[1], 0]) cylinder(d = lid_clear, h = 50, $fn = 24);
            // keep the lip clear of the bosses
            translate([p[0], p[1], hz_in - 2]) cylinder(r = lid_boss_r + clr, h = 2.01);
        }
    }
}

// ---------------------------------------------------------------- arms
module arm_profile() {
    hull() {
        circle(r = arm_hub_r);
        translate([blk_y[0], -arm_w/2]) square([blk_y[1] - blk_y[0], arm_w]);
    }
}
// profile is drawn in (Y, Z); this places it in a plate normal to X
module plate(x0, x1) {
    translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) arm_profile();
}
module bolt_block(x0, x1) {
    translate([x0, blk_y[0], -arm_w/2]) cube([x1 - x0, blk_y[1] - blk_y[0], arm_w]);
}
module arm_screw() {
    translate([-60, L + arm_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_clear, h = 120, $fn = 24);
}

module servo_arm() {
    difference() {
        union() {
            plate(sv_arm_in, sv_arm_out); bolt_block(nx_s_out, sv_arm_in);
            // anti-rotation pin into the next box's servo wall (slightly tapered tip)
            translate([nx_s_out - pin_len, L + pin_y, 0]) rotate([0, 90, 0])
                cylinder(d1 = pin_d - 0.5, d2 = pin_d, h = pin_len + 0.01, $fn = 32);
        }
        // horn pocket (horn points along +Y, towards the next box)
        translate([sv_arm_in - 0.01, 0, 0]) rotate([90, 0, 90]) linear_extrude(horn_t + 0.01)
            hull() {
                circle(d = horn_hub_d + 2*clr);
                translate([horn_len, 0]) circle(d = horn_tip_d + 2*clr);
                if (horn_len2 > 0) translate([-horn_len2, 0]) circle(d = horn_tip_d + 2*clr);   // double-arm horn
            }
        // horn screw: thread passes, the head clamps the arm on a thin ledge
        translate([sv_arm_in - 1, 0, 0]) rotate([0, 90, 0]) cylinder(d = horn_scr_d + 0.4, h = 20, $fn = 24);
        translate([sv_arm_in + horn_t + horn_ledge, 0, 0]) rotate([0, 90, 0]) cylinder(d = horn_scr_head_d + 0.6, h = 20, $fn = 32);
        arm_screw();
        // counterbore so the arm screw still reaches the next box (long blocks only)
        if (arm_cb > 0) translate([sv_arm_out - arm_cb, L + arm_scr_y, 0]) rotate([0, 90, 0])
            cylinder(d = arm_scr_head_d + 1, h = arm_cb + 1, $fn = 32);
    }
}

module pot_arm() {
    sx = (pot_blk_x[0] + pot_blk_x[1])/2;          // set-screw position along the shaft
    sw = max(8, set_scr_d + 5);                     // set-screw boss width
    difference() {
        union() {
            plate(pot_arm_out, pot_arm_in);
            // hub that reaches towards the pot nut
            translate([pot_arm_in - 0.01, 0, 0]) rotate([0, 90, 0]) cylinder(r = 7, h = pot_hub_in - pot_arm_in + 0.01);
            bolt_block(pot_arm_in, nx_p_out);
            // set-screw boss, long enough that the screw doesn't stick out
            translate([pot_blk_x[0], -set_face, -sw/2]) cube([pot_blk_x[1] - pot_blk_x[0], set_face, sw]);
            // anti-rotation pin into the next box's pot wall
            translate([nx_p_out - 0.01, L + pin_y, 0]) rotate([0, 90, 0])
                cylinder(d1 = pin_d, d2 = pin_d - 0.5, h = pin_len + 0.01, $fn = 32);
        }
        // shaft bore (through, so a longer shaft also fits)
        translate([pot_arm_out - 1, 0, 0]) rotate([0, 90, 0]) cylinder(d = pot_shaft_d + 2*clr*0.5, h = 30);
        // radial set screw (self-tapping), pointing away from the next box (-Y)
        translate([sx, 0, 0]) rotate([90, 0, 0]) cylinder(d = set_pilot, h = set_face + 1, $fn = 24);
        arm_screw();
    }
}

// ---------------------------------------------------------------- preview
module dummy_servo() {
    color("RoyalBlue") {
        translate([x_s_out - sv_tab_under, sv_y0, -sv_w/2]) cube([sv_tab_under + sv_above_tab, sv_len, sv_w]);
        translate([x_s_out, sv_ctr - sv_tab_len/2, -sv_w/2]) cube([2.5, sv_tab_len, sv_w]);
        translate([x_s_out, 0, 0]) rotate([0, 90, 0]) cylinder(d = 5, h = sv_shaft_top - sv_tab_under);
    }
}
module dummy_pot() {
    color("Gold") {
        translate([x_p_in, 0, 0]) rotate([0, 90, 0]) cylinder(d = 16, h = pot_body_t);
        translate([x_p_in + 0.01, 0, 0]) rotate([0, -90, 0]) cylinder(d = pot_thread_d, h = pot_thread_len);
        translate([x_p_in, 0, 0]) rotate([0, -90, 0]) cylinder(d = pot_shaft_d, h = pot_shaft_len);
    }
}
module joint(with_lid = true) {
    color("Gainsboro") box();
    if (with_lid) color("Silver", 0.9) lid();
    dummy_servo(); dummy_pot();
}
