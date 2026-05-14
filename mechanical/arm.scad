// arm.scad — 3D printable 3-DOF robot arm for ESP32 Imitation Arm Demo
// 
// Print settings:
//   Material: PLA or PETG
//   Layer height: 0.2mm
//   Infill: 20%
//   Supports: None needed (designed to print flat)
//   Perimeters: 3
//
// Parts to print (5 total):
//   1. base_plate    — sits on table, holds base servo
//   2. turntable     — rotates on base servo horn
//   3. lower_arm     — vertical arm, holds shoulder servo
//   4. upper_arm     — horizontal reach, holds gripper servo  
//   5. gripper_left + gripper_right — parallel jaw

// ═══════════════════════════════════════════
// Parameters — adjust these for your servos
// ═══════════════════════════════════════════

SERVO_BODY_W = 23.5;  // SG90 body width
SERVO_BODY_H = 12.5;  // SG90 body height
SERVO_BODY_D = 22.0;  // SG90 body depth
SERVO_FLANGE_W = 32.0; // with mounting tabs
SERVO_HORN_R = 8.0;   // servo horn radius

WALL = 2.5;    // wall thickness
CLEARANCE = 0.3; // gap for moving parts

ARM_LENGTH = 80;  // lower arm length
REACH = 60;       // upper arm reach

// ═══════════════════════════════════════════
// Modules
// ═══════════════════════════════════════════

module servo_cavity() {
    // Cutout for SG90 servo body
    cube([SERVO_BODY_W + CLEARANCE, 
          SERVO_BODY_H + CLEARANCE, 
          SERVO_BODY_D + CLEARANCE], center=true);
    
    // Cable notch
    translate([0, SERVO_BODY_H/2, SERVO_BODY_D/2 - 3])
        cube([8, 8, 8], center=true);
}

module servo_mount_holes() {
    // M2 screw holes for servo mounting tabs
    for (x = [-SERVO_FLANGE_W/2 + 2, SERVO_FLANGE_W/2 - 2]) {
        translate([x, 0, 0])
            cylinder(d=2.2, h=20, center=true, $fn=16);
    }
}

// ═══════════════════════════════════════════
// Part 1: Base Plate
// ═══════════════════════════════════════════

module base_plate() {
    difference() {
        union() {
            // Main plate
            cylinder(d=80, h=WALL, $fn=64);
            
            // Raised servo housing
            translate([0, 0, WALL])
                difference() {
                    cube([SERVO_FLANGE_W + WALL*2, 
                          SERVO_BODY_D + WALL*2, 
                          SERVO_BODY_H + WALL*2], center=true);
                    // Servo body goes in from the side
                    translate([0, 0, 0])
                        cube([SERVO_BODY_W + CLEARANCE, 
                              SERVO_BODY_D + CLEARANCE + 10, 
                              SERVO_BODY_H + CLEARANCE], center=true);
                }
            
            // Non-slip feet
            for (a = [0, 120, 240]) {
                rotate([0, 0, a])
                    translate([30, 0, 0])
                        cylinder(d=8, h=WALL+1, $fn=32);
            }
        }
        
        // Servo mounting holes (M2 from bottom)
        translate([0, 0, WALL])
            rotate([0, 90, 0])
                servo_mount_holes();
        
        // Wire routing channel
        translate([0, 0, WALL/2])
            cube([6, 40, WALL], center=true);
    }
}

// ═══════════════════════════════════════════
// Part 2: Turntable
// ═══════════════════════════════════════════

module turntable() {
    difference() {
        union() {
            // Disc
            cylinder(d=50, h=WALL, $fn=48);
            
            // Raised rim for bearing surface
            translate([0, 0, WALL])
                difference() {
                    cylinder(d=50, h=3, $fn=48);
                    cylinder(d=44, h=3, $fn=48);
                }
            
            // Servo horn mount (attaches to base servo)
            translate([0, 0, -4])
                cylinder(d=16, h=4, $fn=32);
            
            // Upright for shoulder servo
            translate([0, -10, WALL])
                cube([SERVO_FLANGE_W + WALL*2, 20, ARM_LENGTH/2]);
        }
        
        // Hole for servo horn screw
        translate([0, 0, -5])
            cylinder(d=3, h=10, $fn=16);
        
        // Horn cutout pattern (match SG90 horn)
        for (a = [0, 90, 180, 270]) {
            rotate([0, 0, a])
                translate([4.5, 0, -4])
                    cylinder(d=2, h=4, $fn=16);
        }
    }
}

// ═══════════════════════════════════════════
// Part 3: Lower Arm
// ═══════════════════════════════════════════

module lower_arm() {
    difference() {
        union() {
            // Main arm beam
            translate([0, 0, ARM_LENGTH/4])
                cube([15, 10, ARM_LENGTH/2], center=true);
            
            // Shoulder servo housing (bottom)
            translate([0, 0, 0])
                cube([SERVO_FLANGE_W + WALL*2, 
                      SERVO_BODY_D + WALL*2, 
                      SERVO_BODY_H + WALL*2], center=true);
            
            // Top servo housing (for upper arm)
            translate([0, 0, ARM_LENGTH])
                cube([SERVO_FLANGE_W + WALL*2, 
                      SERVO_BODY_D + WALL*2, 
                      SERVO_BODY_H + WALL*2], center=true);
        }
        
        // Bottom servo cavity
        servo_cavity();
        
        // Top servo cavity
        translate([0, 0, ARM_LENGTH])
            servo_cavity();
        
        // Mount holes (bottom)
        rotate([0, 90, 0])
            servo_mount_holes();
        
        // Mount holes (top)
        translate([0, 0, ARM_LENGTH])
            rotate([0, 90, 0])
                servo_mount_holes();
        
        // Lightening holes
        for (z = [ARM_LENGTH/4, ARM_LENGTH/2, 3*ARM_LENGTH/4]) {
            translate([0, 0, z])
                rotate([90, 0, 0])
                    cylinder(d=8, h=12, center=true, $fn=24);
        }
    }
}

// ═══════════════════════════════════════════
// Part 4: Upper Arm (with gripper mount)
// ═══════════════════════════════════════════

module upper_arm() {
    difference() {
        union() {
            // Arm beam
            translate([REACH/4, 0, 0])
                cube([REACH/2, 10, 15], center=true);
            
            // Pivot housing (attaches to shoulder servo)
            translate([0, 0, 0])
                rotate([0, 0, 0])
                    cube([SERVO_BODY_D + WALL*2,
                          SERVO_FLANGE_W + WALL*2,
                          SERVO_BODY_H + WALL*2], center=true);
            
            // Gripper servo housing
            translate([REACH, 0, 0])
                cube([SERVO_BODY_D + WALL*2,
                      SERVO_FLANGE_W + WALL*2,
                      SERVO_BODY_H + WALL*2], center=true);
        }
        
        // Pivot servo cavity
        translate([0, 0, 0])
            rotate([0, 90, 0])
                servo_cavity();
        
        // Gripper servo cavity
        translate([REACH, 0, 0])
            rotate([0, 90, 0])
                servo_cavity();
    }
}

// ═══════════════════════════════════════════
// Part 5a: Gripper Left
// ═══════════════════════════════════════════

module gripper_left() {
    difference() {
        union() {
            // Base plate
            cube([25, 8, WALL]);
            
            // Finger
            translate([25, -3, 0])
                cube([WALL, 14, 30]);
            
            // Mounting hub
            translate([8, 4, WALL])
                cylinder(d=12, h=5, $fn=24);
        }
        
        // Mount hole
        translate([8, 4, WALL])
            cylinder(d=3.2, h=10, $fn=16);
    }
}

// ═══════════════════════════════════════════
// Part 5b: Gripper Right (mirror)
// ═══════════════════════════════════════════

module gripper_right() {
    mirror([0, 1, 0]) gripper_left();
}

// ═══════════════════════════════════════════
// Part 6: IMU Glove Clip
// ═══════════════════════════════════════════

module imu_clip() {
    difference() {
        union() {
            // MPU6050 holder
            cube([22, 18, 3]);
            
            // Elastic band slots
            translate([-5, 9, 0])
                cube([32, 4, 3]);
            
            translate([-5, 5, 0])
                cube([32, 4, 3]);
        }
        
        // MPU6050 recess
        translate([2, 2, 1])
            cube([18, 14, 3]);
        
        // Pin header clearance
        translate([4, 16, 1])
            cube([14, 4, 3]);
    }
}

// ═══════════════════════════════════════════
// Preview (comment out for individual export)
// ═══════════════════════════════════════════

// Uncomment the part you want to export:

// base_plate();
// turntable();
// lower_arm();
// upper_arm();
// gripper_left();
// gripper_right();
// imu_clip();

// Assembly view
module assembly() {
    // Base
    base_plate();
    
    // Turntable on base
    translate([0, 0, WALL + 3])
        turntable();
    
    // Lower arm
    translate([0, 0, WALL + 3 + 5])
        lower_arm();
    
    // Upper arm
    translate([0, 0, WALL + 3 + 5 + ARM_LENGTH])
        rotate([0, 0, 0])
            upper_arm();
}

// Show assembly
assembly();
