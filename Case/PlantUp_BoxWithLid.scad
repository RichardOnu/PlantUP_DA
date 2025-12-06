// === PlantUp Enclosure with Side Wall Tube Port (Ø6mm Stainless Steel Tube) ===
// Adds a side wall hole for a 6mm tube, adjustable height position.

// ---------------------------
// 📦 Dimensions & Parameters
// ---------------------------
pcb_x = 87;
pcb_y = 49;
pcb_z = 1.6;

wall = 2;
clearance = 10;

standoff_h = 6;
standoff_r = 3;
hole_r = 1.6;              // M3 clearance radius (~3.2mm)
mount_offset = 3;
wall_height_extra = 20;
lid_thickness = 3;
corner_r = 4;

screw_r = 1.6;
boss_r = 3.8;
boss_height = 8;

// 🌿 Tube parameters
tube_diameter = 6;          // stainless steel tube Ø6mm
tube_wall_offset = 2;       // inset from outer surface (kept for future use)
tube_height = 25;           // <--- adjustable height (center from bottom)
tube_side = "right";        // "left" or "right"

// 🌿 Soil Moisture Probe Slits (LM393 fork sensor)
slit_width   = 2.2;         // fork (PCB) thickness (+ tolerance) — along Y
slit_spacing = 17;          // distance between probe legs (center-to-center)
slit_length  = 60;          // vertical (Z) slot length
slit_depth   = wall + 1;    // cut depth through wall
slits_height = 20;          // vertical center of slits from bottom
slits_side   = "right";     // "left" or "right"

// ---------------------------
// ⚙️ Box Dimensions
// ---------------------------
inner_x = pcb_x + clearance;
inner_y = pcb_y + clearance;
inner_z = pcb_z + clearance + standoff_h + wall_height_extra;

outer_x = inner_x + 2 * wall;
outer_y = inner_y + 2 * wall;
outer_z = inner_z + wall;

// Corner screw boss coordinates
corner_positions = [
    [boss_r + wall, boss_r + wall],
    [outer_x - boss_r - wall, boss_r + wall],
    [boss_r + wall, outer_y - boss_r - wall],
    [outer_x - boss_r - wall, outer_y - boss_r - wall]
];

// ---------------------------
// 🔧 Helpers
// ---------------------------
function wall_x(side) = (side == "right") ? (outer_x - wall) : 0;
function center_y()   = outer_y / 2;

// ---------------------------
// 🧱 Bottom Box with Tube Hole & Slits
// ---------------------------
module bottom_box() {
    difference() {
        // --- Outer rounded shell ---
        color([0.0, 1.0, 1.0, 0.25])
        hull() {
            for (x = [0, outer_x - corner_r * 2])
                for (y = [0, outer_y - corner_r * 2])
                    translate([x + corner_r, y + corner_r, 0])
                        cylinder(h = outer_z, r = corner_r, $fn = 60);
        }

        // --- Inner hollow space ---
        translate([wall, wall, wall])
            cube([inner_x, inner_y, inner_z]);

        // --- 6mm tube hole in selected wall ---
        translate([wall_x(tube_side), center_y(), tube_height])
            rotate([0, 90, 0])
                cylinder(h = wall + 1, r = tube_diameter / 2, $fn = 80);

        // --- Rectangular probe slits (two slots), centered by slit_spacing ---
        // NOTE: slit_width along Y, slit_length along Z
        // Upper slot (higher Y)
        translate([wall_x(slits_side),
                   center_y() + (slit_spacing/2) - (slit_width/2),
                   slits_height - (slit_length/2)])
            rotate([0, 90, 0])
                cube([slit_depth, slit_width, slit_length]);

        // Lower slot (lower Y)
        translate([wall_x(slits_side),
                   center_y() - (slit_spacing/2) - (slit_width/2),
                   slits_height - (slit_length/2)])
            rotate([0, 90, 0])
                cube([slit_depth, slit_width, slit_length]);
    }

    // === Screw bosses (dark blue) ===
    color([0.0, 0.0, 0.5, 0.3])
    for (pos = corner_positions)
        translate([pos[0], pos[1], outer_z - boss_height])
        difference() {
            cylinder(h = boss_height, r = boss_r, $fn = 50);
            cylinder(h = boss_height + 1, r = screw_r, $fn = 40);
        }

    // === PCB standoffs (yellow) ===
    color([1.0, 1.0, 0.0, 0.8])
    for (h = [
        [mount_offset, mount_offset],
        [pcb_x - mount_offset, mount_offset],
        [mount_offset, pcb_y - mount_offset],
        [pcb_x - mount_offset, pcb_y - mount_offset]
    ])
        translate([
            wall + (inner_x - pcb_x) / 2 + h[0],
            wall + (inner_y - pcb_y) / 2 + h[1],
            wall
        ])
        difference() {
            cylinder(h = standoff_h, r = standoff_r, $fn = 40);
            translate([0, 0, -1])
                cylinder(h = standoff_h + 2, r = hole_r, $fn = 40);
        }

    // === PCB reference (light red) ===
    //color([1.0, 0.0, 0.0, 0.2])
    //translate([
    //    wall + (inner_x - pcb_x) / 2,
    //    wall + (inner_y - pcb_y) / 2,
    //    wall + standoff_h
    //])
    //difference() {
    //    cube([pcb_x, pcb_y, pcb_z]);
    //    for (h = [
    //       [mount_offset, mount_offset],
    //        [pcb_x - mount_offset, mount_offset],
    //        [mount_offset, pcb_y - mount_offset],
    //        [pcb_x - mount_offset, pcb_y - mount_offset]
    //    ])
    //        translate([h[0], h[1], 0])
    //            cylinder(h = pcb_z + 0.2, d = 3.2, $fn = 40);
    //}
}

// ---------------------------
// 🔩 Top Lid (no holes except screws)
// ---------------------------
module top_lid() {
    color([0.6, 1.0, 0.6, 0.4])
    difference() {
        hull() {
            for (x = [0, outer_x - corner_r * 2])
                for (y = [0, outer_y - corner_r * 2])
                    translate([x + corner_r, y + corner_r, 0])
                        cylinder(h = lid_thickness, r = corner_r, $fn = 60);
        }

        // Screw holes
        for (pos = corner_positions)
            translate([pos[0], pos[1], 0])
                cylinder(h = lid_thickness + 1, r = screw_r, $fn = 40);
    }
}

// ---------------------------
// 🧩 Assembly Preview
// ---------------------------
translate([0, 0, 0]) bottom_box();
translate([0, 80, 0]) top_lid();
