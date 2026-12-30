// Units: mm. Select one part, render (F6), then export STL.
// Mounting positions marked provisional must be measured before final printing.
part = "assembly"; // [assembly,shell,front,rear,fit_panel]
$fn = 96;
W = 180; H = 104; D = 130; // AIO Zeus: 204 x 153 x 145 mm build volume.
wall = 3; panel = 3;
clearance = 0.5; // Added to measured hole DIAMETERS; tune with fit_panel.
volt_od = 88.9; volt_hole = 69.85;
amp_w = 63.5; amp_h = 57.15; amp_hole = 25.4;
amp_protrusion_allowance = 12.6; // Measured rear envelope: 38 mm including bumps.
volt_x = 50; amp_x = 130; meter_y = H/2;
// PROVISIONAL: distance from ammeter bezel bottom to mounting circle center.
amp_circle_from_bottom = 12.7;
amp_y = meter_y - amp_h/2 + amp_circle_from_bottom;
// Meter screw holes intentionally absent: transfer actual positions to fit panel.
fastener_d = 3.4; pilot_d = 2.5; boss = 9;
corners = [[7,7],[W-7,7],[7,H-7],[W-7,H-7]];
usb_w = 16; usb_h = 10; usb_r = 2;
usb_x = W/2; usb_y = 20; // Rear cable pass-through center, above bottom.

module outline() {
    hull() for (x=[4,W-4],y=[4,H-4]) translate([x,y]) circle(r=4);
}
module cover() {
    difference() {
        linear_extrude(panel) outline();
        for(p=corners) translate([p[0],p[1],-1]) cylinder(h=panel+2,d=fastener_d);
    }
}
module openings() {
    translate([volt_x,meter_y,-1]) cylinder(h=panel+2,d=volt_hole+clearance);
    translate([amp_x,amp_y,-1]) cylinder(h=panel+2,d=amp_hole+amp_protrusion_allowance+clearance);
}
module front() { difference() { cover(); openings(); } }
module rear() {
    difference() {
        cover();
        // Rounded cable pass-through; check against actual molded plug size.
        translate([usb_x,usb_y,-1]) linear_extrude(panel+2)
            hull() for(x=[-usb_w/2+usb_r,usb_w/2-usb_r],
                       y=[-usb_h/2+usb_r,usb_h/2-usb_r])
                translate([x,y]) circle(r=usb_r);
    }
}
module shell() {
    difference() {
        union() {
            difference() {
                linear_extrude(D-2*panel) outline();
                translate([wall,wall,-1]) cube([W-2*wall,H-2*wall,D]);
            }
            // Continuous corner rails allow front and rear screws into plastic.
            for(p=corners) translate([p[0]-boss/2,p[1]-boss/2,0])
                cube([boss,boss,D-2*panel]);
        }
        for(p=corners) {
            translate([p[0],p[1],-1]) cylinder(h=12,d=pilot_d);
            translate([p[0],p[1],D-2*panel-11]) cylinder(h=12,d=pilot_d);
        }
    }
}
module bezel_guides() {
    color("silver",0.4) {
        translate([volt_x,meter_y,-2]) cylinder(h=2,d=volt_od);
        translate([amp_x-amp_w/2,meter_y-amp_h/2,-2]) cube([amp_w,amp_h,2]);
    }
}
if(part=="shell") shell();
if(part=="front" || part=="fit_panel") front();
if(part=="rear") rear();
if(part=="assembly") {
    color("#334455") translate([0,0,panel]) shell();
    color("#ccccbb") front();
    color("#334455") translate([0,0,D-panel]) rear();
    %bezel_guides();
}
