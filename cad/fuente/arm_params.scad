// =====================================================================
//  arm_params.scad  —  shared parameters for the 4-DOF teach-and-repeat arm
//  Project 8, Biomechanics of Gait (Yachay Tech)
//  Based on the element14 Presents Ep. 628 "Affordable DIY Robot Arm"
//  (joint-box concept: servo on one side, potentiometer on the other).
//  All dimensions in mm.  Values marked [MEASURE] are datasheet nominals:
//  check them with calipers and edit here; every part updates.
// =====================================================================

$fn = 64;

// ---------- print fit ----------
clr = 0.3;            // clearance PER SIDE for fitted parts. Set from tolerance_test.

// ---------- MG90S servo (datasheet nominal) ----------
sv_len        = 22.8; // [MEASURE] body length (along the tabs)
sv_w          = 12.4; // [MEASURE] body width
sv_tab_under  = 18.5; // [MEASURE] body bottom -> underside of mounting tabs
sv_shaft_top  = 32.1; // [MEASURE] body bottom -> top of output shaft
sv_tab_len    = 32.5; // [MEASURE] tab tip to tab tip
sv_shaft_off  = 6.0;  // [MEASURE] shaft axis -> nearest short end of the body
sv_hole_sp    = 27.8; // [MEASURE] centre distance between the two tab holes
sv_hole_d     = 1.8;  // pilot for the self-tapping screws supplied with the servo
sv_hole_slot  = 0.6;  // holes are slotted +/- this much to absorb clone variation
sv_above_tab  = 9.9;  // body top above the tab underside (preview / collision checks only)

// ---------- servo horn (single-arm horn supplied with the MG90S) ----------
horn_hub_d    = 7.2;  // [MEASURE] hub diameter
horn_tip_d    = 4.0;  // [MEASURE] width at the tip of the arm
horn_len      = 16.0; // [MEASURE] hub centre -> tip centre
horn_len2     = 0;    // double-arm horn: hub centre -> tip centre of the OTHER side (0 = single-arm horn)
horn_t        = 2.0;  // [MEASURE] thickness of the horn arm
horn_scr_d    = 2.36;  // [MEASURED] horn centre screw: thread diameter
horn_scr_head_d = 4.17;// [MEASURED] horn centre screw: head diameter
horn_ledge    = 1.0;  // thin plastic layer the horn-screw head clamps (must be < arm_t - horn_t)

// ---------- WH148 B10K potentiometer (16 mm body) ----------
pot_body_d    = 17.0; // [MEASURE] body diameter (16 mm nominal + margin)
pot_body_t    = 7.5;  // [MEASURE] body thickness, behind the mounting face
pot_thread_d  = 7.0;  // M7 x 0.75 bushing
pot_thread_len= 6.35; // [MEASURE] threaded bushing length
pot_shaft_d   = 6.0;  // shaft diameter
pot_shaft_len = 15.0; // [MEASURE] mounting face -> shaft tip (15 or 20 mm versions)
pot_tab_angle = 270;  // anti-rotation tab: LEFT of the pins, seen from the shaft (checked on tolerance_test)
pot_tab_w     = 2.4;  // tab slot width (was 1.6: tab did not seat even at clr 0.4)
pot_tab_r     = [3.5, 10.5]; // radial range of the slot; starts at the bushing hole so the tab's radius doesn't matter

// ---------- structure ----------
L           = 60;   // joint-to-joint distance (link length)
wall        = 2.0;  // general wall
servo_wall  = 3.0;  // wall the servo tabs screw into
pot_wall    = 2.5;  // wall the pot nut clamps (must be < pot_thread_len - nut)
r_clear     = 22;   // stem bottom of the next box sits this far from the joint axis
arm_t       = 4.0;  // servo-arm plate thickness
pot_arm_t   = 5.0;  // pot-arm plate thickness
arm_w       = 16;   // width of the arm plates / bolting blocks
arm_hub_r   = 9;    // radius of the arm plates around the joint axis
m3_clear    = 3.3;  // (tolerance_test only)
m3_pilot    = 2.8;  // (tolerance_test only)

// ---------- screws actually used (all self-tapping, pointed) ----------
arm_scr_d      = 3.54;  // [MEASURED] arm -> next box screw: thread diameter (1 per arm)
arm_scr_len    = 25.06;   // [MEASURED] length under the head
arm_scr_head_d = 6.71;  // [MEASURED] head diameter
lid_scr_d      = 2.92;  // [MEASURED] lid screws: thread diameter
lid_scr_head_d = 5.21;  // [MEASURED] head diameter
set_scr_d      = 2.80;  // [MEASURED] pot-arm set screw: thread diameter
set_scr_len    = 12.75;   // [MEASURED] length under the head
scr_pilot_k    = 0.8;  // pilot hole = 0.8 x thread diameter (self-tapping into PLA)
scr_clear_add  = 0.5;  // clearance hole = thread diameter + this

// one screw + one printed pin per arm (pin stops the next box pivoting on the screw)
arm_scr_y   = -32.5;   // screw position on the stem, box coordinates
pin_y       = -26.5;   // pin position on the stem, box coordinates
pin_d       = 4.0;     // printed pin diameter (hole in the box gets + 2*clr)
pin_len     = 2.0;     // pin length (must be < pot_wall)
lid_boss    = [[-6, -23], [6, -23]];   // symmetric: the lid fits either way round

// ---------- derived (do not edit) ----------
box_in_len  = sv_tab_under + 2 + pot_body_t + 1.5;  // inside length along the axis
box_len     = pot_wall + box_in_len + servo_wall;
x_s_out     =  box_len/2;                 // outer face, servo side
x_s_in      =  x_s_out - servo_wall;
x_p_out     = -box_len/2;                 // outer face, pot side
x_p_in      =  x_p_out + pot_wall;
hz_in       = max(sv_w/2, pot_body_d/2) + clr + 0.5;   // half inner thickness
hz          = hz_in + wall;                             // half outer thickness
y_bot       = -(L - r_clear);             // stem bottom (box coordinates)
sv_y0       = -(sv_len - sv_shaft_off);   // servo body extent along Y
sv_y1       =  sv_shaft_off;
sv_ctr      = (sv_y0 + sv_y1)/2;
// servo arm plate: sits on the horn
sv_arm_in   = x_s_out + (sv_shaft_top - sv_tab_under) + 0.5 - horn_t;
sv_arm_out  = sv_arm_in + arm_t;
// pot arm plate: clamps the shaft beyond the nut
pot_hub_in  = x_p_out - (pot_thread_len - pot_wall) - 0.65;
pot_arm_out = x_p_out - (pot_shaft_len - pot_wall);
pot_arm_in  = pot_arm_out + pot_arm_t;
blk_y       = [L + arm_scr_y - max(3, arm_scr_head_d/2 + 1), L + pin_y + pin_d/2 + 2];   // bolting block span (arm coords)
// screws
arm_clear   = arm_scr_d + scr_clear_add;
arm_pilot   = arm_scr_d * scr_pilot_k;
arm_boss_r  = max(4.5, arm_pilot/2 + 2.5);
eng_s       = arm_scr_len - (sv_arm_out - x_s_out);   // screw length left inside the box, servo side
eng_p       = arm_scr_len - (x_p_out - pot_arm_out);  // same, pot side
bite_s      = min(max(eng_s + 1, servo_wall + 2), x_s_out - 1);  // boss depth from the outer face
bite_p      = min(max(eng_p + 1, pot_wall + 2), -x_p_out - 1);
lid_clear   = lid_scr_d + scr_clear_add;
lid_pilot   = lid_scr_d * scr_pilot_k;
lid_boss_r  = max(3, lid_pilot/2 + 1.8);
set_pilot   = set_scr_d * scr_pilot_k;
set_face    = pot_shaft_d/2 + set_scr_len - 1;   // set-screw boss face: head lands ~1 mm after the tip touches
// pot arm: plate + hub span along X (the set screw sits in the middle of both)
pot_blk_x   = [pot_arm_out, pot_hub_in];
// hooks for joint_core.scad (the MG996R shoulder overrides these; see shoulder_module.scad)
own_scr_y   = arm_scr_y;   // where THIS box's stem takes its screw ...
own_pin_y   = pin_y;       // ... and its pin
nx_s_out    = x_s_out;     // side faces of the NEXT box the arms bolt to
nx_p_out    = x_p_out;
arm_cb      = 0;           // counterbore depth for the arm screw head (0 = none)

echo(str("Arm screw inside the box: servo side ", eng_s, " mm, pot side ", eng_p, " mm"));
if (eng_s < 5 || eng_p < 5) echo("WARNING: arm screw too short, it barely reaches the box");
if (eng_s + eng_p > box_len) echo("WARNING: the two arm screws meet inside the box");

echo(str("Box: ", box_len, " x ", hz*2, " x ", -y_bot + hz, " mm"));
echo(str("Yoke width: ", sv_arm_out - pot_arm_out, " mm"));

// =====================================================================
//  BASE (yaw joint)  —  used by base_module.scad
//  Servo shaft up, driving the turntable directly through its horn.
//  The pot reads the turntable through a printed gear pair.
// =====================================================================
base_h       = 30;     // table -> top of the base's top plate
base_top_t   = 3.0;    // top plate: servo tabs screw into it, pot nut clamps it
base_wall    = 2.4;
base_bot_t   = 2.5;    // bottom plate (separate part)
base_x       = 60;     // half width of the footprint
base_y       = [-80, 60];   // footprint along Y (the pot sits on the -Y side)
base_r       = 10;     // footprint corner radius
base_cable_d = 12;     // hole where the arm's cables enter the base
base_cable_y = 45;
base_usb     = [16, 10];    // notch at the bottom of the +X wall for USB / power

gear_m       = 1.25;   // gear module (tooth size); 1.25 prints well with a 0.4 nozzle
tt_teeth     = 50;     // turntable gear
pg_teeth     = 36;     // pot gear  -> pot turns tt_teeth/pg_teeth x the yaw angle
gear_bl      = 0.15;   // backlash per gear
gear_cd_add  = 0.2;    // extra centre distance so printed gears don't bind
pg_t         = 4;      // pot gear thickness

yaw_range    = 180;    // total yaw travel (+-90)
tt_t         = 7;      // turntable top thickness
skirt_gap    = 0.4;    // turntable skirt -> top plate (touches only when the arm tips it)
skirt_in_r   = 24.5;   // skirt inner radius (must clear the servo tabs)
ch_w         = 9;      // cable channel in the turntable top
ch_d         = 3;
sad_t        = 4;      // saddle plate under the shoulder box
sad_w        = 30;     // saddle plate width
sad_scr      = [24, 11.5];  // saddle -> turntable screws at (+-x, +-y), use the lid screws

// ---------- base: derived (do not edit) ----------
tt_rp      = gear_m * tt_teeth / 2;
pg_rp      = gear_m * pg_teeth / 2;
gear_cd    = tt_rp + pg_rp + gear_cd_add;
yaw_ratio  = tt_teeth / pg_teeth;
tt_bot     = base_h + (sv_shaft_top - sv_tab_under) + 0.5 - horn_t;   // underside of the turntable top (horn face)
tt_top     = tt_bot + tt_t;
pot_top    = base_h + pot_shaft_len - base_top_t;                     // pot shaft tip
pg_z0      = base_h + (pot_thread_len - base_top_t) + 0.7;            // pot gear sits above the bushing + nut
pg_hub_r   = max(7, set_face);
sv_tab_rad = sqrt(pow(max(abs(sv_ctr - sv_tab_len/2), abs(sv_ctr + sv_tab_len/2)), 2) + pow(sv_w/2, 2));

echo(str("Base: pot turns ", yaw_ratio * yaw_range, " deg for ", yaw_range, " deg of yaw (WH148 ~ 300 max)"));
if (yaw_ratio * yaw_range > 280) echo("WARNING: pot gear ratio too high for the yaw range");
if (skirt_in_r < sv_tab_rad + 1) echo("WARNING: turntable skirt hits the servo tabs");
if (pot_thread_len - base_top_t < 2) echo("WARNING: not enough pot thread for the nut on the base top plate");

// =====================================================================
//  GRIPPER  —  used by gripper_module.scad
//  SG90 drives one jaw through its horn; the two jaw gears mesh, so both
//  jaws open/close together. Bolts to the wrist yoke like a joint box.
// =====================================================================
// ---------- SG90 (datasheet nominal: MEASURE like the MG90S, see medidas_servo_horn.png)
sg_len        = 23.2;   // [MEASURED 2026-12-03] body length (along the tabs)
sg_w          = 12.26;   // [MEASURED 2026-12-03] body width
sg_tab_under  = 24.2 - 7.05;   // [MEASURED 2026-12-03] body bottom -> underside of the tabs (whole body 24.2 minus 7.05 above the tabs)
sg_shaft_top  = 33.91;   // [MEASURED 2026-12-03] body bottom -> top of the output shaft
sg_tab_len    = 32.36;   // [MEASURED 2026-12-03] tab tip to tab tip
sg_shaft_off  = 5.05;   // [MEASURED 2026-12-03] shaft axis -> nearest short end
sg_hole_sp    = 25.08;   // [MEASURED 2026-12-03] tab hole centre distance
sgh_hub_d     = 7.25;   // [MEASURED 2026-12-03] horn hub diameter
sgh_tip_d     = 4.85;   // [MEASURED 2026-12-03] horn width at the tip
sgh_len       = 15.5;   // [MEASURED 2026-12-03] horn hub centre -> tip centre
sgh_t         = 2.0;   // [MEASURED 2026-12-03] horn arm thickness at the tip (hub is 5.61 tall)
sgh_scr_d     = 1.6;   // [MEASURED 2026-12-03] horn screw thread
sgh_scr_head_d= 3.04;   // [MEASURED 2026-12-03] horn screw head

// ---------- jaws
gr_m        = 1.25;    // gear module (same as the base gears)
gr_teeth    = 20;      // each jaw gear
gr_t        = 6;       // jaw + gear thickness
gr_plate_t  = 3;       // servo plate (servo tabs screw into it)
gr_yg       = 4;       // gear axes height above this part's origin (box coords)
finger_len  = 40;      // pivot -> fingertip along the gripper axis
finger_w    = 6;       // fingertip width
pad_len     = 15;      // flat pad area at the tip (foam goes here)
foam_t      = 2;       // foam thickness per pad (closed jaws touch foam-to-foam)
gr_stem_top = pin_y + pin_d/2 + 4;   // top of the solid stem the wrist yoke bolts to

// ---------- gripper: derived (do not edit)
gr_cd     = gr_m * gr_teeth + 0.2;           // gear centre distance (+0.2 for printed gears)
gr_x      = gr_cd / 2;                       // jaw pivots at x = -gr_x (driven) and +gr_x (idler)
gr_zb     = -hz;                             // back face of the servo plate (= back of the stem)
gr_zf     = gr_zb + gr_plate_t;              // front face (servo tabs sit here)
gr_z0     = gr_zf + (sg_shaft_top - sg_tab_under) + 0.5 - sgh_t;   // jaws' back face (horn face)
sg_y0     = gr_yg - (sg_len - sg_shaft_off); // servo body extent along Y
sg_ctr    = gr_yg + (2*sg_shaft_off - sg_len)/2;
gr_tip_r  = sqrt(pow(gr_x - foam_t - finger_w/2, 2) + pow(finger_len - pad_len/2, 2));
if (sg_ctr - sg_tab_len/2 < gr_stem_top + 1) echo("WARNING: SG90 tabs hit the gripper stem, raise gr_yg");
echo(str("Gripper: jaw opening per 10 deg of servo ~ ", 2*gr_tip_r*sin(10), " mm; total length ", gr_yg + finger_len - y_bot, " mm"));
