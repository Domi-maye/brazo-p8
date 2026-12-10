// =====================================================================
//  shoulder_module.scad  —  shoulder joint with an MG945 (the MG90S could
//  not lift the arm). Same box / lid / yoke design as joint_module.scad
//  (joint_core.scad), re-sized for the MG945. The yoke arms bolt to the
//  normal MG90S elbow box; the box bolts into its own saddle on the SAME
//  turntable (same 4 screw holes, no reprint of the base).
//
//  Parts:
//    "box" | "lid" | "servo_arm" | "pot_arm" | "saddle" | "assembly"
//
//  Only the MG945 + its horn change here: every value marked [MEASURE]
//  is a datasheet nominal. Measure yours and edit them below.
//  (Rendering this file also prints the base/gripper checks from
//  arm_params with MG945 numbers: ignore those, they are for other files.)
// =====================================================================
include <arm_params.scad>
use <joint_module.scad>   // std_box_faces(), std_eng(), std_joint(): the MG90S elbow box
use <base_module.scad>    // base_tt_top() + base parts for the preview

part  = "assembly";   // "box" | "lid" | "servo_arm" | "pot_arm" | "saddle" | "assembly"
angle = 35;           // shoulder angle for the preview

// ---------------------------------------------------------------- MG945  [MEASURE]
// (these REPLACE the MG90S values inside this file only; measured with calipers 2026-12-07)
sv_len        = 40.18;   // [MEASURED 2026-12-07] 1  body length (along the tabs)
sv_w          = 20.00;   // [MEASURED 2026-12-07] 2  body width
sv_tab_under  = 27.81;   // [MEASURED 2026-12-07] 3  body bottom -> underside of the tabs
sv_shaft_top  = 47.0;   // [MEASURED 2026-12-07] 4  body bottom -> top of the output shaft
sv_tab_len    = 54.11;   // [MEASURED 2026-12-07] 5  tab tip to tab tip
sv_shaft_off  = 10.0;   // [MEASURED 2026-12-07] 6  shaft axis -> nearest short end
sv_hole_sp    = 49.0;   // [MEASURED 2026-12-07] 7  tab hole centre distance
sv_above_tab  = 11.5;   // [MEASURED 2026-12-07] 8  tab underside -> top of the body (not the shaft)
sv_hole_d     = 2.42;   // [MEASURED 2026-12-07] 9  pilot = 0.8 x tab screw thread (3.03)
// DOUBLE-arm horn from the MG945 bag (the straight one; measured: both sides 19 mm).
// If one side is ever longer, the SHORT side must point to the elbow (+Y): a long one blocks the arm screw.
// (ends as functions: an override is evaluated where arm_params first defines the name)
function horn_end_short() = 19.0;   // [MEASURED 2026-12-07] 12 hub centre -> very end of the side toward the elbow
function horn_end_long() = 19.0;   // [MEASURED 2026-12-07] 13 hub centre -> very end of the other side
horn_hub_d    = 11.92;   // [MEASURED 2026-12-07] 10 width of the horn arm right next to the hub
horn_tip_d    = 5.0;   // [MEASURED 2026-12-07] 11 width at the very tips
horn_len      = horn_end_short() - horn_tip_d/2;   // to the tip centres
horn_len2     = horn_end_long()  - horn_tip_d/2;
horn_t        = 2.3;   // [MEASURED 2026-12-07] 14 flat arm thickness (hub collar is 5.51 total, it hangs on the servo side)
horn_scr_d    = 2.96;   // [MEASURED 2026-12-07] 15 horn centre screw: thread
horn_scr_head_d = 5.88;   // [MEASURED 2026-12-07] 16 horn centre screw: head
// the round plate around the axis must hold the long side of the horn
arm_hub_r     = horn_len2 + horn_tip_d/2 + clr + 2.5;

// ---------------------------------------------------------------- shoulder sizes
arm_t     = 5.0;       // thicker servo-arm plate (about 6x the torque of the MG90S)
L         = 64;        // shoulder -> elbow (+4 mm: the bigger box needs the room to swing)
// the round top must clear the corners of the servo body at the shaft end
hz_in     = max(sv_w/2, pot_body_d/2, norm([sv_shaft_off, sv_w/2])) + clr + 0.5;
// this box's own stem: pin + screw go BELOW the servo tabs (they would hit the servo).
// (functions, because an override is evaluated where arm_params first defines the name)
function sh_pin_y() = (2*sv_shaft_off - sv_len)/2 - sv_tab_len/2 - pin_d/2 - 3;
own_pin_y = sh_pin_y();
own_scr_y = sh_pin_y() - 6;
y_bot     = sh_pin_y() - 12;
lid_boss  = [[-6, sh_pin_y() + 2], [6, sh_pin_y() + 2]];
// the yoke arms bolt to the normal MG90S elbow box
nx_s_out  = std_box_faces()[0];
nx_p_out  = std_box_faces()[1];
// long servo-side block: counterbore the screw head so it bites as deep as in a normal joint
arm_cb    = max(0, (sv_arm_out - nx_s_out) - (arm_scr_len - std_eng()[0]));
// saddle: servo-side cheek sized so the arm screw bites as deep into the box as in a yoke
sh_cheek  = arm_scr_len - std_eng()[0];
eng_s     = std_eng()[0];
sad_t     = 6;         // thicker saddle plate: the turntable-screw heads sit in counterbores
sad_w     = 2*hz;

eng_pot_next = arm_scr_len - (nx_p_out - pot_arm_out);
echo(str("Shoulder box: ", box_len, " x ", 2*hz, " x ", hz - y_bot, " mm; yoke width ", sv_arm_out - pot_arm_out, " mm"));
echo(str("Shoulder arm screws into the elbow box: servo side ", arm_scr_len - (sv_arm_out - arm_cb - nx_s_out), " mm (counterbore ", arm_cb, " mm), pot side ", eng_pot_next, " mm"));
if (eng_pot_next < 6) echo("WARNING: shoulder pot-arm screw too short for the elbow box");
if (L + std_box_faces()[2] < hz*sqrt(2) + 1) echo("WARNING: elbow box hits the shoulder box when it swings, raise L");

// ---------------------------------------------------------------- geometry (shared)
include <joint_core.scad>

// ---------------------------------------------------------------- saddle
// box coordinates (joint axis X, stem down -Y); same idea as the base saddle
module sh_saddle_box() {
    cheek_top = own_pin_y + pin_d/2 + 2;
    xs = x_s_out + sh_cheek;
    xp = pot_arm_out;
    difference() {
        union() {
            translate([xp, y_bot - sad_t, -sad_w/2]) cube([xs - xp, sad_t, sad_w]);
            translate([x_s_out, y_bot - 0.01, -arm_w/2]) cube([sh_cheek, cheek_top - y_bot, arm_w]);
            translate([xp, y_bot - 0.01, -arm_w/2]) cube([x_p_out - xp, cheek_top - y_bot, arm_w]);
            translate([x_s_out - pin_len, own_pin_y, 0]) rotate([0, 90, 0]) cylinder(d1 = pin_d - 0.5, d2 = pin_d, h = pin_len + 0.01, $fn = 32);
            translate([x_p_out - 0.01, own_pin_y, 0]) rotate([0, 90, 0]) cylinder(d1 = pin_d, d2 = pin_d - 0.5, h = pin_len + 0.01, $fn = 32);
        }
        translate([-80, own_scr_y, 0]) rotate([0, 90, 0]) cylinder(d = arm_clear, h = 160, $fn = 24);
        // cables: box stem hole -> saddle -> channel in the turntable
        translate([0, y_bot - sad_t - 1, 0]) rotate([-90, 0, 0]) cylinder(d = 10, h = sad_t + 2);
        // saddle -> turntable screws (same holes as the MG90S saddle); heads sunk in counterbores
        for (sx = [-1, 1], sz = [-1, 1]) translate([sx*sad_scr[0], y_bot - sad_t - 1, sz*sad_scr[1]]) rotate([-90, 0, 0]) {
            cylinder(d = lid_clear, h = sad_t + 2, $fn = 24);
            translate([0, 0, sad_t + 1 - 2.5]) cylinder(d = lid_scr_head_d + 1, h = 5, $fn = 32);
        }
    }
}
module on_sh_saddle() { translate([0, 0, base_tt_top() + sad_t - y_bot]) rotate([90, 0, 0]) children(); }
module sh_saddle() on_sh_saddle() sh_saddle_box();

// ---------------------------------------------------------------- output
if (part == "box")       box();
if (part == "lid")       translate([0, 0, hz]) rotate([180, 0, 0]) lid();
if (part == "servo_arm") rotate([0, 90, 0])  translate([-sv_arm_out, 0, 0]) servo_arm();
if (part == "pot_arm")   rotate([0, -90, 0]) translate([-pot_arm_out, 0, 0]) pot_arm();
if (part == "saddle")    translate([0, 0, -base_tt_top()]) sh_saddle();       // plate on the bed
if (part == "assembly") {
    color("DimGray") base();
    color("Gray") bottom();
    color("LightSteelBlue") turntable();
    color("SlateGray") sh_saddle();
    on_sh_saddle() {
        joint(true);
        rotate([angle, 0, 0]) {
            color("LightSteelBlue") servo_arm();
            color("LightSteelBlue") pot_arm();
            translate([0, L, 0]) std_joint(true);
        }
    }
}
