// V5 compact cap-switch and adjustable 6 mm mounting clamp.
// Units: mm. Original electronics are not included.
$fn = 96;
part = "assembly"; // assembly, body, cap, spring, coupon
travel = 0;        // preview motion, 0 to 1.5
lock_cap = false;  // rotate the cap to the disabled bayonet position
nominal_tube_d = 6.0;
clamp_bore_d = 6.8;
clamp_outer_d = 24.0;
clamp_length = 20.5;
clamp_gap = 1.8;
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
module cap_clamp() {
    difference() {
        union() {
            translate([0,0,-clamp_length]) cylinder(d=clamp_outer_d,h=clamp_length+0.5);
            translate([7.5,0.5,-18]) cube([8,7,8]);
            translate([7.5,-7.5,-18]) cube([8,7,8]);
        }
        translate([0,0,-clamp_length-0.1]) cylinder(d=clamp_bore_d,h=clamp_length+0.7);
        translate([0,-clamp_gap/2,-clamp_length-0.1]) cube([14,clamp_gap,clamp_length+0.7]);
        translate([12,-9,-14]) rotate([-90,0,0]) cylinder(d=3.4,h=18);
        translate([12,-7.5,-14]) rotate([-90,0,0]) cylinder(r=3.05,h=2.8,$fn=6);
    }
}
module test_clamp() {
    difference() {
        union() {
            translate([0,0,-12]) cylinder(d=clamp_outer_d,h=12);
            translate([7.5,0.5,-9.5]) cube([8,7,7]);
            translate([7.5,-7.5,-9.5]) cube([8,7,7]);
        }
        translate([0,0,-12.1]) cylinder(d=clamp_bore_d,h=12.2);
        translate([0,-clamp_gap/2,-12.1]) cube([14,clamp_gap,12.2]);
        translate([12,-9,-6]) rotate([-90,0,0]) cylinder(d=3.4,h=18);
        translate([12,-7.5,-6]) rotate([-90,0,0]) cylinder(r=3.05,h=2.8,$fn=6);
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
        union() { original_shell(); cap_clamp(); internal_supports(); }
        translate([0,0,-20.1]) cylinder(d=clamp_bore_d,h=56);
        translate([0,-clamp_gap/2,-20.1]) cube([14,clamp_gap,20.7]);
        translate([12,-9,-14]) rotate([-90,0,0]) cylinder(d=3.4,h=18);
        translate([12,-7.5,-14]) rotate([-90,0,0]) cylinder(r=3.05,h=2.8,$fn=6);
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
    translate([12,-9,-14]) rotate([-90,0,0]) cylinder(d=3,h=18);
    translate([12,7.2,-14]) rotate([-90,0,0]) cylinder(d=5.5,h=1.8);
}
module assembly(travel=0,locked=false) {
    fixed_body();
    for (a=[0:90:270]) rotate([0,0,a])
        translate([spring_circle_r,0,49]) printed_spring();
        translate([0,0,-travel]) rotate([0,0,locked ? 18 : 0]) bayonet_cap();
    switch_placeholder();
    translate([0,0,-20.5]) cylinder(d=6,h=55);
    clamp_bolt_preview();
}
if (part=="body") fixed_body();
else if (part=="cap") bayonet_cap();
else if (part=="spring") printed_spring();
else if (part=="coupon") test_clamp();
else assembly(travel,lock_cap);
