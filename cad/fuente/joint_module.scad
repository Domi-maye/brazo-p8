// =====================================================================
//  joint_module.scad  —  one MG90S joint of the arm (elbow and wrist are
//  identical copies of this module). Geometry lives in joint_core.scad,
//  shared with the MG996R shoulder (shoulder_module.scad).
//
//  Parts:
//    "box"        joint box: holds the MG90S (+X side) and the pot (-X side)
//    "lid"        lid, two self-tapping screws
//    "servo_arm"  driven by the servo horn, bolts to the NEXT box
//    "pot_arm"    clamps the pot shaft, bolts to the NEXT box
//    "assembly"   preview only: two boxes + one yoke, not for printing
//
//  Coordinates: joint axis = X axis. Box top (round end) = +Y.
//  The two arms form a yoke that rotates about the axis and carries the
//  next box at distance L.
//
//  Hardware per joint: 1 MG90S + horn (+ its centre screw), 1 WH148 pot + nut,
//  1 self-tapping arm screw + printed pin per arm, 1 set screw, 2 lid screws.
// =====================================================================
include <arm_params.scad>
include <joint_core.scad>

part = "assembly";   // "box" | "lid" | "servo_arm" | "pot_arm" | "assembly"
angle = 35;          // yoke angle for the assembly preview

// MG90S joint sizes for other files that `use` this one
// (a `use`d function keeps THIS file's values, even inside the shoulder file)
function std_box_faces() = [x_s_out, x_p_out, y_bot];
function std_eng()       = [eng_s, eng_p];     // arm-screw length inside the box per side
module std_box()   box();
module std_lid()   lid();
module std_joint(with_lid = true) joint(with_lid);

if (part == "box")       box();
if (part == "lid")       translate([0, 0, hz]) rotate([180, 0, 0]) lid();   // flat face down (rotate, NOT mirror: mirror swapped the screw holes)
if (part == "servo_arm") rotate([0, 90, 0])  translate([-sv_arm_out, 0, 0]) servo_arm(); // plate down
if (part == "pot_arm")   rotate([0, -90, 0]) translate([-pot_arm_out, 0, 0]) pot_arm();  // plate down
if (part == "assembly") {
    joint(false);
    rotate([angle, 0, 0]) {
        color("LightSteelBlue") servo_arm();
        color("LightSteelBlue") pot_arm();
        translate([0, L, 0]) joint(true);
    }
}
