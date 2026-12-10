// =====================================================================
//  base_module.scad  —  base + yaw joint (4th DOF) of the arm.
//
//  Parts:
//    "base"       fixed housing; MG90S shaft up in the middle, pot on the -Y side
//    "bottom"     bottom plate of the housing (4 screws)
//    "turntable"  driven by the servo horn; gear teeth around its skirt
//    "pot_gear"   on the pot shaft, meshes with the turntable (reads the yaw)
//    "saddle"     screws onto the turntable; the shoulder box bolts into it
//                 exactly like into a yoke (same screws + pins)
//    "assembly"   preview only
//
//  Coordinates: Z up, yaw axis = Z, origin on the table under the axis.
//  Loads: the arm's tipping load goes into the turntable skirt resting on
//  the top plate (0.4 mm gap, touches only when tipped), not into the
//  servo spline. The pot gear only reads, so printed gears are fine.
// =====================================================================
include <arm_params.scad>
use <joint_module.scad>   // box() for the assembly preview

part  = "assembly";   // "base" | "bottom" | "turntable" | "pot_gear" | "saddle" | "assembly"
yaw   = 30;           // yaw angle for the preview

// base sizes for other files that `use` this one (keeps the MG90S base values)
function base_tt_top() = tt_top;

// ---------------------------------------------------------------- gears
function inv_deg(a) = (tan(a) - a*PI/180) * 180/PI;        // involute function, degrees
module gear2d(m, z, pa = 20, bl = gear_bl) {
    rp = m*z/2;  rb = rp*cos(pa);  ra = rp + m;  rf = rp - 1.25*m;
    psi = 90/z - (bl/2)/rp * 180/PI;                        // half tooth thickness at pitch, deg
    function fa(r) = psi + inv_deg(pa) - inv_deg(acos(min(1, rb/r)));
    r0 = max(rb, rf);
    rs = [for (i = [0:10]) r0 + (ra - r0)*i/10];
    rr = rf - 0.3;
    tooth = concat(
        [[rr*cos(-fa(r0)), rr*sin(-fa(r0))]],
        [for (r = rs) [r*cos(-fa(r)), r*sin(-fa(r))]],
        [for (i = [10:-1:0]) let(r = rs[i]) [r*cos(fa(r)), r*sin(fa(r))]],
        [[rr*cos(fa(r0)), rr*sin(fa(r0))]]);
    union() {
        circle(r = rf, $fn = 2*z);
        for (i = [0:z-1]) rotate(i*360/z) polygon(tooth);
    }
}

// ---------------------------------------------------------------- base housing
module footprint(inset = 0) {
    offset(r = base_r - inset) offset(delta = -base_r)
        translate([-base_x, base_y[0]]) square([2*base_x, base_y[1] - base_y[0]]);
}
bot_scr = [for (sx = [-1, 1], sy = [0, 1])
    [sx*(base_x - base_wall - 4.5), sy == 0 ? base_y[0] + base_wall + 4.5 : base_y[1] - base_wall - 4.5]];

module base() {
    difference() {
        union() {
            difference() {
                linear_extrude(base_h) footprint();
                translate([0, 0, -1]) linear_extrude(base_h - base_top_t + 1) footprint(base_wall);
            }
            // bosses for the bottom-plate screws
            // (flush with the wall bottoms; the bottom plate screws on UNDER the walls)
            for (p = bot_scr) translate([p[0], p[1], 0]) cylinder(r = lid_boss_r + 0.5, h = base_h - 0.01);
        }
        // servo body through the top plate (long axis along X, shaft on the axis)
        translate([sv_y0 - clr, -sv_w/2 - clr, base_h - base_top_t - 1]) cube([sv_len + 2*clr, sv_w + 2*clr, base_top_t + 2]);
        // slotted pilots for the servo's tab screws
        for (s = [-1, 1]) hull() for (d = [-sv_hole_slot, sv_hole_slot])
            translate([sv_ctr + s*sv_hole_sp/2 + d, 0, base_h - base_top_t - 6]) cylinder(d = sv_hole_d, h = 10, $fn = 24);
        // pot bushing + tab slots in all 4 directions (the pot can go in any way round)
        translate([0, -gear_cd, base_h - base_top_t - 1]) {
            cylinder(d = pot_thread_d + 2*clr, h = base_top_t + 2);
            for (a = [0, 90, 180, 270]) rotate(a)
                translate([-pot_tab_w/2 - clr, pot_tab_r[0], 0]) cube([pot_tab_w + 2*clr, pot_tab_r[1] - pot_tab_r[0], base_top_t + 2]);
        }
        // cable entry from the arm
        translate([0, base_cable_y, base_h - base_top_t - 1]) cylinder(d = base_cable_d, h = base_top_t + 2);
        // USB / power notch at the bottom of the +X wall
        translate([base_x - base_wall - 1, -base_usb[0]/2, -1]) cube([base_wall + 2, base_usb[0], base_usb[1] + 1]);
        // bottom-plate screw pilots
        for (p = bot_scr) translate([p[0], p[1], -1]) cylinder(d = lid_pilot, h = 11, $fn = 24);
    }
}

module bottom() {            // full footprint, screwed on under the walls (z = -base_bot_t .. 0)
    translate([0, 0, -base_bot_t]) difference() {
        linear_extrude(base_bot_t) footprint();
        for (p = bot_scr) translate([p[0], p[1], -1]) cylinder(d = lid_clear, h = base_bot_t + 2, $fn = 24);
    }
}

// ---------------------------------------------------------------- turntable
module turntable() {
    difference() {
        translate([0, 0, base_h + skirt_gap]) linear_extrude(tt_top - base_h - skirt_gap) gear2d(gear_m, tt_teeth);
        // inside of the skirt (servo tabs + upper body live here)
        translate([0, 0, base_h]) cylinder(r = skirt_in_r, h = tt_bot - base_h);
        // horn pocket (horn along +X)
        translate([0, 0, tt_bot - 0.01]) linear_extrude(horn_t + 0.01)
            hull() { circle(d = horn_hub_d + 2*clr); translate([horn_len, 0]) circle(d = horn_tip_d + 2*clr); }
        // horn screw: thread through, head clamps on a thin ledge, screwed in from the top
        translate([0, 0, tt_bot]) cylinder(d = horn_scr_d + 0.4, h = tt_t + 1, $fn = 24);
        translate([0, 0, tt_bot + horn_t + horn_ledge]) cylinder(d = horn_scr_head_d + 0.6, h = tt_t, $fn = 32);
        // cable channel on the top face, from the centre to the edge (+Y)
        translate([-ch_w/2, 0, tt_top - ch_d]) cube([ch_w, tt_rp + 5, ch_d + 1]);
        // saddle screw pilots
        for (sx = [-1, 1], sy = [-1, 1]) translate([sx*sad_scr[0], sy*sad_scr[1], tt_top - 6.5]) cylinder(d = lid_pilot, h = 7, $fn = 24);
    }
}

// ---------------------------------------------------------------- pot gear
module pot_gear() {           // built with its bottom at z = 0
    sz = pot_top - pg_z0 - set_scr_d/2 - 1;       // set-screw height, kept on the shaft
    hub_h = max(sz + set_scr_d/2 + 2, pg_t + 3);
    difference() {
        union() {
            linear_extrude(pg_t) gear2d(gear_m, pg_teeth);
            cylinder(r = pg_hub_r, h = hub_h);
        }
        translate([0, 0, -1]) cylinder(d = pot_shaft_d + clr, h = hub_h + 2);
        translate([0, 0, sz]) rotate([90, 0, 0]) cylinder(d = set_pilot, h = pg_hub_r + 1, $fn = 24);
    }
}

// ---------------------------------------------------------------- saddle (shoulder box mount)
// drawn in BOX coordinates (joint axis X, stem down -Y), like the yoke arms
module saddle_box() {
    cheek_top = pin_y + pin_d/2 + 2;
    difference() {
        union() {
            translate([pot_arm_out, y_bot - sad_t, -sad_w/2]) cube([sv_arm_out - pot_arm_out, sad_t, sad_w]);
            translate([x_s_out, y_bot - 0.01, -arm_w/2]) cube([sv_arm_out - x_s_out, cheek_top - y_bot, arm_w]);
            translate([pot_arm_out, y_bot - 0.01, -arm_w/2]) cube([x_p_out - pot_arm_out, cheek_top - y_bot, arm_w]);
            // anti-rotation pins into the box walls (same as the arms)
            translate([x_s_out - pin_len, pin_y, 0]) rotate([0, 90, 0]) cylinder(d1 = pin_d - 0.5, d2 = pin_d, h = pin_len + 0.01, $fn = 32);
            translate([x_p_out - 0.01, pin_y, 0]) rotate([0, 90, 0]) cylinder(d1 = pin_d, d2 = pin_d - 0.5, h = pin_len + 0.01, $fn = 32);
        }
        // arm screws (one per side, same screws as the yoke)
        translate([-60, arm_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_clear, h = 120, $fn = 24);
        // cables: box stem hole -> saddle -> channel in the turntable
        translate([0, y_bot - sad_t - 1, 0]) rotate([-90, 0, 0]) cylinder(d = 10, h = sad_t + 2);
        // saddle -> turntable screws (base X = box X, base Y = -box Z)
        for (sx = [-1, 1], sz = [-1, 1]) translate([sx*sad_scr[0], y_bot - sad_t - 1, sz*sad_scr[1]])
            rotate([-90, 0, 0]) cylinder(d = lid_clear, h = sad_t + 2, $fn = 24);
    }
}
// box coordinates -> base coordinates (box stem bottom sits on the saddle plate)
module on_saddle() { translate([0, 0, tt_top + sad_t - y_bot]) rotate([90, 0, 0]) children(); }
module saddle() { on_saddle() saddle_box(); }

// ---------------------------------------------------------------- preview
module dummy_servo_base() {
    color("RoyalBlue") {
        translate([sv_y0, -sv_w/2, base_h - sv_tab_under]) cube([sv_len, sv_w, sv_tab_under + 7.4]);
        translate([sv_ctr - sv_tab_len/2, -sv_w/2, base_h]) cube([sv_tab_len, sv_w, 2.5]);
        translate([0, 0, base_h]) cylinder(d = 5, h = sv_shaft_top - sv_tab_under);
    }
}
module dummy_pot_base() {
    color("Gold") translate([0, -gear_cd, 0]) {
        translate([0, 0, base_h - base_top_t - pot_body_t]) cylinder(d = 16, h = pot_body_t);
        translate([0, 0, base_h - base_top_t]) cylinder(d = pot_thread_d, h = pot_thread_len);
        translate([0, 0, base_h - base_top_t]) cylinder(d = pot_shaft_d, h = pot_shaft_len);
    }
}

if (part == "base")      rotate([180, 0, 0]) translate([0, 0, -base_h]) base();       // top plate on the bed
if (part == "bottom")    translate([0, 0, base_bot_t]) bottom();
if (part == "turntable") rotate([180, 0, 0]) translate([0, 0, -tt_top]) turntable(); // top face on the bed
if (part == "pot_gear")  pot_gear();
if (part == "saddle")    translate([0, 0, -tt_top]) saddle();                         // plate on the bed
if (part == "assembly") {
    color("DimGray") base();
    color("Gray") bottom();
    dummy_servo_base();
    dummy_pot_base();
    color("SteelBlue") translate([0, -gear_cd, pg_z0]) rotate(-yaw * yaw_ratio) pot_gear();
    rotate(yaw) {
        color("LightSteelBlue") turntable();
        color("SlateGray") saddle();
        color("Gainsboro", 0.9) on_saddle() box();
    }
}
