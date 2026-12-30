// Millimeters. Shell exports face-down, rear flat.
part = "shell"; // [assembly,shell,rear,fit_panel,message_insert,kickstand_mount,kickstand_leg,kickstand_feet,kickstand_open,kickstand_folded,wedge,wedge_assembly,wedge_fit]
layout = "row"; // [row,stacked]
// Select matching 85C1 meters after checking physical samples.
meter_style = "mixed"; // [mixed,matching_85c1]
stand = "wedge"; // [wedge,legacy_kickstand,none]
wedge_angle = 7.5; // [0,7.5,15]
wedge_count = 2; // [2,3]
slot_clearance = 0.4;
// Leave empty for a blank face. Export shell and message_insert together for two colors.
message = "";
message_depth = 0.6;
$fn = 96;
eps = 0.02;
W = layout=="row" ? 242 : 174;
H = layout=="row" ? 104 : 134;
D = 130;
wall = 3;
panel = 3;
clearance = 0.5; // Added to measured body diameters.
volt_d = 68.5;
volt_fit_allowance = 0.5; // Extra diametral clearance after physical fit test.
amp_d = 50;
amp_h = 56;
amp_screw_pitch = 52;
amp_screw_drop = 14.5;
amp_screw_d = 3.4;
volt_center = [52,H/2];
amp_centers = layout=="row" ? [[133,52],[202,52]] : [[132,101],[132,39]];
// Add measured screw centers in face coordinates before exporting, or
// transfer them from the physical meters and drill the printed panel.
meter_screws = []; // Each entry is [x, y, finished hole diameter].

corners = [[7,7],[W-7,7],[7,H-7],[W-7,H-7]];
module rounded_rect(w, h, r) {
    hull() for (x=[r,w-r], y=[r,h-r]) translate([x,y]) circle(r=r);
}

module outline() { rounded_rect(W,H,5); }

// Reflect face-view X into face-down print coordinates.
module face_view() { translate([W,0,0]) mirror([1,0,0]) children(); }

module meter_openings() face_view() {
    if (meter_style=="mixed") translate([volt_center[0],volt_center[1],-eps])
        cylinder(h=panel+2*eps,d=volt_d+clearance+volt_fit_allowance);
    for (p=concat(meter_style=="matching_85c1" ? [volt_center] : [],amp_centers)) {
        translate([p[0],p[1],-eps]) cylinder(h=panel+2*eps,d=amp_d+clearance);
        for (dx=[-amp_screw_pitch/2,amp_screw_pitch/2])
            translate([p[0]+dx,p[1]-amp_screw_drop,-eps])
                cylinder(h=panel+2*eps,d=amp_screw_d);
    }
    for (p=meter_screws)
        translate([p[0],p[1],-eps]) cylinder(h=panel+2*eps,d=p[2]);
}

module message_shape(depth) {
    if (message != "") {
        font_size = min(6, (W-32)/(0.65*len(message)));
        face_view()
            translate([W/2,8,0])
                linear_extrude(depth)
                    text(message, size=font_size, font="Liberation Mono:style=Bold",
                         halign="center", valign="center");
    }
}

module fit_panel() {
    difference() {
        linear_extrude(panel) outline();
        meter_openings();
        translate([0,0,-eps]) message_shape(message_depth+eps);
    }
}

// Three pairs of blind sockets on the underside. They are recessed into
// interior bosses, not through the wall; two outer wedge rails support the
// loaded clock, with an optional third identical rail at the center.
wedge_start = 10;
wedge_end = D-panel-10;
wedge_length = wedge_end-wedge_start;
wedge_width = 22;
wedge_rear_height = 5;
tab_width = 7;
tab_length = 12;
tab_height = 4;
socket_depth = tab_height+0.4;
socket_centers = [wedge_start+15,wedge_end-15];
socket_x = [24,W/2,W-24];
module socket_bosses() {
    for (x=socket_x,z=socket_centers)
        translate([x-7,wall-eps,z-9]) cube([14,socket_depth+2-wall+eps,18]);
}
module wedge_sockets() {
    for (x=socket_x,z=socket_centers)
        translate([x-(tab_width+slot_clearance)/2,-eps,z-(tab_length+slot_clearance)/2])
            cube([tab_width+slot_clearance,socket_depth+eps,tab_length+slot_clearance]);
}
module shell() {
    difference() {
        union() {
            difference() {
                linear_extrude(D-panel) outline();
                translate([wall,wall,panel])
                    linear_extrude(D-panel) rounded_rect(W-2*wall,H-2*wall,2);
            }
            if (stand=="wedge") socket_bosses();
        }
        if (stand=="wedge") wedge_sockets();
        meter_openings();
        translate([0,0,-eps]) message_shape(message_depth+eps);
    }
    // Full-height, bed-supported corner rails with open axial pilot bores.
    for (p=corners)
        translate([p[0]-5,p[1]-5,panel-eps])
            difference() {
                cube([10,10,D-2*panel+eps]);
                translate([5,5,eps]) cylinder(h=D,d=2.5);
            }
}

module rear() {
    difference() {
        linear_extrude(panel) outline();
        for (p=corners)
            translate([p[0],p[1],-eps]) cylinder(h=panel+2*eps,d=3.4);
        translate([W/2-8,12,-eps])
            linear_extrude(panel+2*eps) rounded_rect(16,10,2);
    }
}

// In shell coordinates: +Z rearward, +Y upward, X across the face.
// The sloped foot runs the entire depth so the rear needs no separate feet.
function wedge_front_height(a) = wedge_rear_height+wedge_length*tan(a);
module wedge_rail(a) {
    assert(a>=0 && a<=20,"prototype wedge angle must be 0–20 degrees");
    h=wedge_front_height(a);
    // Extrude the side profile across X (local polygon axes Z and Y).
    translate([wedge_width/2,0,0]) rotate([0,-90,0])
        linear_extrude(wedge_width)
            polygon([[0,0],[wedge_length,0],[wedge_length,-wedge_rear_height],[0,-h]]);
    // Two positive locating keys; small overlap joins them to the foot.
    for (z=socket_centers)
        translate([-tab_width/2,-eps,z-wedge_start-tab_length/2])
            cube([tab_width,tab_height+eps,tab_length]);
}
module printable_wedge(a) {
    // Rotate sloped foot onto the print bed; no supports required for foot.
    translate([wedge_width/2,wedge_length,-0+wedge_front_height(a)*cos(a)])
        rotate([90+a,0,0]) wedge_rail(a);
}
module wedge_fit_coupon() {
    // Print the same pocket orientation as the shell with a small perimeter.
    difference() {
        cube([14,socket_depth+2,18]);
        translate([(14-tab_width-slot_clearance)/2,-eps,(18-tab_length-slot_clearance)/2])
            cube([tab_width+slot_clearance,socket_depth+eps,tab_length+slot_clearance]);
    }
}

// Mount coordinates: Y points rearward and Z points down from the shell.
leg_w = 44;
leg_length = 32;
leg_thickness = 8;
pin_y = 9;
pin_z = 9;
lug_gap = 0.4;
lug_w = 7;
mount_t = 3;
deploy_angle = 42;
heel = (pin_z-mount_t-leg_thickness/2*cos(deploy_angle))/sin(deploy_angle);
mount_depth = 16;

module hinge_bore(length) {
    rotate([0,90,0])
        linear_extrude(length)
            rotate([0,0,45]) square(3.5,center=true);
}

module stand_mount() {
    difference() {
        union() {
            translate([-39,0,0]) cube([78,mount_depth,mount_t]);
            for (x=[-leg_w/2-lug_gap-lug_w,leg_w/2+lug_gap])
                translate([x,pin_y-5,mount_t-eps])
                    cube([lug_w,10,14-mount_t+eps]);
        }
        translate([-39-eps,pin_y,pin_z]) hinge_bore(78+2*eps);
        for (x=[-34,34])
            translate([x,8,-eps]) cylinder(h=mount_t+2*eps,d=3.4);
    }
}

module stand_leg() {
    difference() {
        translate([-leg_w/2,-heel,-leg_thickness/2])
            cube([leg_w,leg_length+heel,leg_thickness]);
        translate([-leg_w/2-eps,0,0]) hinge_bore(leg_w+2*eps);
    }
}

module stand_foot() { cube([18,14,14]); }

module under_shell() {
    translate([W/2,0,9]) rotate([90,0,0]) children();
}

if (part=="wedge") printable_wedge(wedge_angle);
if (part=="wedge_fit") wedge_fit_coupon();
if (part=="shell") shell();
if (part=="rear") rear();
if (part=="fit_panel") fit_panel();
if (part=="message_insert") message_shape(message_depth);
if (part=="kickstand_mount") translate([39,0,0]) stand_mount();
if (part=="kickstand_leg")
    translate([leg_w/2,heel,leg_thickness/2]) stand_leg();
if (part=="kickstand_feet")
    for (x=[0,23]) translate([x,0,0]) stand_foot();

if (part=="assembly" || part=="wedge_assembly" || part=="kickstand_open" || part=="kickstand_folded") {
    color("#465464") shell();
    color("#f0ba66") message_shape(message_depth);
    if (part=="assembly" || part=="wedge_assembly") color("#728295") translate([0,0,D-panel]) rear();
    if (part=="wedge_assembly" || (part=="assembly" && stand=="wedge")) {
        for (x=wedge_count==3 ? socket_x : [socket_x[0],socket_x[2]])
            color("#d2854c") translate([x,0,wedge_start]) wedge_rail(wedge_angle);
    }
    if (part=="kickstand_open" || part=="kickstand_folded") {
        under_shell() {
            color("#728295") stand_mount();
            color("#d2854c") translate([0,pin_y,pin_z])
                rotate([part=="kickstand_open" ? deploy_angle : 0,0,0]) stand_leg();
        }
        for (x=[18,W-36])
            color("#728295") translate([x,0,109]) rotate([90,0,0]) stand_foot();
    }
}
