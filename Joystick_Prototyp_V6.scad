// V6 near-original-height cap switch and adjustable internal tube clamp.
// Units: mm. Original electronics are not included.
$fn = 96;
part = "assembly"; // assembly, body, cap, spring, coupon
travel = 0;        // preview motion, 0 to 1.5
lock_cap = false;  // rotate the cap to the disabled bayonet position
nominal_tube_d = 6.0;
clamp_bore_d = 6.8;
clamp_outer_d = 36.0;
clamp_length = 20.5; // clamp features remain inside the original housing
clamp_gap = 1.8;
bolt_center_y = 10.0;
bolt_center_z = 10.25;
spring_wire_d = 2.1;
spring_mean_d = 5.5;
spring_free_h = 18.8;
spring_turns = 3.0;
spring_count = 4;
spring_circle_r = 12.0;
cap_travel = 1.5;
switch_gap = 1.2;

module original_shell() {
    translate([0,0,4]) import("Original_Joystick.stl", convexity=10);
}
module test_clamp() {
    difference() {
        cylinder(d=clamp_outer_d,h=clamp_length);
        translate([0,0,-0.1]) cylinder(d=clamp_bore_d,h=clamp_length+0.2);
        translate([-clamp_gap/2,0,-0.1]) cube([clamp_gap,22,clamp_length+0.2]);
        translate([-20,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(d=3.4,h=40);
        translate([-18.5,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(d=5.9,h=3.5);
        translate([12,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(r=3.05,h=3.5,$fn=6);
    }
}
module radial_arm(a,r1,r2,w,h,z) {
    rotate([0,0,a]) translate([r1,-w/2,z]) hull() {
        cylinder(d=w,h=h);
        translate([r2-r1,0,0]) cylinder(d=w,h=h);
    }
}
module internal_supports() {
    for (a=[0:90:270]) {
        rotate([0,0,a]) translate([spring_circle_r,0,48]) cylinder(d=8.3,h=1.0);
        radial_arm(a,15.0,17.2,2.5,1.0,48);
    }
    switch_carrier();
}
module switch_carrier() {
    difference() {
        union() {
            translate([-8,-8,57.4]) cube([16,16,1.4]);
            for (a=[45:90:315]) radial_arm(a,8.0,17.2,2.5,1.4,57.4);
            translate([5.95,-3,58.8]) cube([1.2,6,0.65]);
            translate([-7.15,-3,58.8]) cube([1.2,6,0.65]);
        }
        for (x=[-5.2,5.2], y=[-5.2,5.2])
            translate([x-1.6,y-1.6,57.2]) cube([3.2,3.2,2.0]);
    }
}
module bayonet_channels() {
    for (a=[0:90:270]) rotate([0,0,a]) {
        translate([0,0,65.7]) linear_extrude(height=3.1) polygon(points=sector_points(15.5,21.65,-6.8,6.8));
        translate([0,0,66.95]) linear_extrude(height=1.85)
            polygon(points=sector_points(15.5,21.65,-6.8,25.0));
    }
}
function sector_points(ri,ro,a0,a1) = concat(
    [for (a=[a0:0.5:a1]) [ro*cos(a),ro*sin(a)]],
    [for (a=[a1:-0.5:a0]) [ri*cos(a),ri*sin(a)]]
);
module fixed_body() {
    difference() {
        union() { original_shell(); internal_supports(); }
        // The existing lower socket becomes a slit clamp; no bottom extension is added.
        translate([0,0,-0.1]) cylinder(d=clamp_bore_d,h=35);
        translate([-clamp_gap/2,0,-0.1]) cube([clamp_gap,22,clamp_length+0.1]);
        // M3 pinch screw, with a head recess on -X and a captive nut pocket on +X.
        translate([-20,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(d=3.4,h=40);
        translate([-18.5,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(d=5.9,h=3.5);
        translate([12,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(r=3.05,h=3.5,$fn=6);
        bayonet_channels();
    }
}
module spring_seat_band() {
    difference() {
        cylinder(d=31.6,h=1.0);
        translate([0,0,-0.1]) cylinder(d=20,h=1.2);
    }
}
module bayonet_cap() {
    union() {
        translate([0,0,68.6]) cylinder(d=32.4,h=2.0);
        translate([0,0,67.3]) cylinder(d=5.0,h=1.3);
        for (a=[0:90:270]) rotate([0,0,a]) {
            translate([15.7,-1.3,67.2]) cube([5.4,2.6,1.6]);
            translate([18.0,-2.2,67.2]) cube([2.8,4.4,1.6]);
        }
        translate([0,0,67.8]) spring_seat_band();
    }
}
module printed_spring(d=spring_wire_d, mean_d=spring_mean_d, h=spring_free_h, turns=spring_turns) {
    union() {
        translate([0,0,d/2]) linear_extrude(height=h-d, twist=360*turns, slices=360)
            translate([mean_d/2,0]) circle(d=d,$fn=20);
        cylinder(d=mean_d+d+0.4,h=1.2);
        translate([0,0,h-1.2]) cylinder(d=mean_d+d+0.4,h=1.2);
    }
}
module switch_placeholder() {
    translate([-6,-6,58.8]) cube([12,12,4.5]);
    translate([0,0,63.3]) cylinder(d=4,h=2.8);
}
module clamp_bolt_preview() {
    translate([-15.5,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(d=3,h=30);
    translate([-17.3,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(d=5.5,h=1.8);
    translate([12.0,bolt_center_y,bolt_center_z]) rotate([0,90,0]) cylinder(r=2.9,h=2.4,$fn=6);
}
module assembly(travel=0,locked=false) {
    fixed_body();
    for (a=[0:90:270]) rotate([0,0,a])
        translate([spring_circle_r,0,49]) printed_spring();
        translate([0,0,-travel]) rotate([0,0,locked ? 18 : 0]) bayonet_cap();
    switch_placeholder();
    translate([0,0,-15]) cylinder(d=6,h=50);
    clamp_bolt_preview();
}
if (part=="body") fixed_body();
else if (part=="cap") bayonet_cap();
else if (part=="spring") printed_spring();
else if (part=="coupon") test_clamp();
else assembly(travel,lock_cap);
