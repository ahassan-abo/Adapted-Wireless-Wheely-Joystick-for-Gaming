// V4 vertical printed helical springs, mm. Experimental, validate a coupon first.
// part: 0 assembly, 1 body, 2 base, 3 spring (print 3), 4 cradle, 5 spacer (print 3), 6 shim, 7 mounting test coupon
part=0; shim_height=0.2; $fn=96;
spring_mean_diameter=10.0;
spring_wire_diameter=3.0;
spring_nominal_active_turns=3.0;
spring_geometric_turns=3.5;
spring_free_height=22.0;
spring_pad_radius=7.0;
spring_pad_height=1.4;
spring_circle_radius=24.0;
spring_seat_z=40.0;
body_bottom_z=65.0;
moving_plate_radius=33.0;
moving_plate_bottom_z=60.6;
base_flange_radius=33.0;
travel=3.0;
switch_seat_z=37.0;
switch_body_xy=12.0;
switch_pocket_clearance=0.4;
switch_body_height=4.5;
switch_total_height=7.3;
switch_contact_gap=2.7;
guide_inner_radius=12.0;
guide_outer_radius=13.5;
guide_radial_clearance=0.3;
moving_guide_outer_radius=15.3;
moving_guide_bottom_z=44.0;
fixed_guide_top_z=56.0;
stop_radius=23.5;
stop_pillar_radius=3.5;
retainer_spacer_height=7.6;
retainer_spacer_radius=2.5;
retainer_hole_radius=2.8;
assumed_modulus_MPa=2000.0;
assumed_poisson_ratio=0.38;
mesh_steps_per_turn=96;
mesh_wire_sections=24;

seat=spring_seat_z; plate_z=moving_plate_bottom_z;
stop_z=plate_z-travel; clear=switch_body_xy+switch_pocket_clearance;
module cy(r,h,x=0,y=0,z=0){translate([x,y,z])cylinder(h=h,r=r);}
module box(x,y,h,cx=0,cy=0,z=0){translate([cx-x/2,cy-y/2,z])cube([x,y,h]);}
module ring(ro,ri,h,z=0){difference(){cy(ro,h,z=z);cy(ri,h+2,z=z-1);}}
module original(){translate([0,0,4])import("Original_Joystick.stl",convexity=10);}
module socket(){difference(){cy(4.1,35);original();}}
function pos(r,a)=[r*cos(a),r*sin(a)];
function ix(i,j,s)=i*s+(j%s);
function helixpoint(i,j,steps,sides,d,delta)=let(
  t=360*spring_geometric_turns*i/steps,
  R=spring_mean_diameter/2,r=d/2,
  rise=spring_free_height-d-delta,
  raw=[-R*sin(t),R*cos(t),rise/(2*PI*spring_geometric_turns)],
  tangent=raw/norm(raw),radial=[cos(t),sin(t),0],binormal=cross(tangent,radial),
  b=360*j/sides,c=[R*cos(t),R*sin(t),r+rise*i/steps]
)c+r*(cos(b)*radial+sin(b)*binormal);
module spring(d=spring_wire_diameter,delta=0){
 steps=round(spring_geometric_turns*mesh_steps_per_turn); sides=mesh_wire_sections;
 finish=360*spring_geometric_turns;
 points=concat([for(i=[0:steps],j=[0:sides-1])helixpoint(i,j,steps,sides,d,delta)],[[spring_mean_diameter/2,0,d/2],[spring_mean_diameter/2*cos(finish),spring_mean_diameter/2*sin(finish),spring_free_height-d/2-delta]]);
 faces=concat([for(i=[0:steps-1],j=[0:sides-1],w=[0,1])
   w==0?[ix(i,j,sides),ix(i,j+1,sides),ix(i+1,j+1,sides)]:[ix(i,j,sides),ix(i+1,j+1,sides),ix(i+1,j,sides)]],
   [for(j=[0:sides-1])[(steps+1)*sides,ix(0,j+1,sides),ix(0,j,sides)]],
   [for(j=[0:sides-1])[(steps+1)*sides+1,ix(steps,j,sides),ix(steps,j+1,sides)]]);
 union(){
  polyhedron(points=points,faces=faces,convexity=10);
  cy(spring_pad_radius,spring_pad_height);
  cy(spring_pad_radius,spring_pad_height,z=spring_free_height-spring_pad_height-delta);
 }
}
module cradle(){
 difference(){
  union(){
   difference(){box(clear+4,clear+4,.6,z=switch_seat_z-.6);box(5,5,2,z=switch_seat_z-1);}
   for(x=[-clear/2-1,clear/2+1],y=[-clear/2-1,clear/2+1])box(2,2,3,x,y,switch_seat_z-.1);
  }
  for(a=[0:90:270],y=[-2.5,2.5])rotate([0,0,a])box(3,2.8,2,clear/2+1,y,switch_seat_z-1);
 }
}
module base_shell(){
 difference(){
  union(){
   cy(14.5,4);cy(13,37);cy(mount_housing_radius,mount_flex_space_height);
   translate([0,0,16])cylinder(h=21,r1=13,r2=base_flange_radius);
   difference(){cy(base_flange_radius,3,z=37);cy(guide_inner_radius,5,z=36.9);}
   ring(guide_outer_radius,guide_inner_radius,fixed_guide_top_z-37,37);
   for(a=[90,210,330]){v=pos(spring_circle_radius,a);translate([v[0],v[1],0])ring(8.4,spring_pad_radius+.25,1.6,seat);}
   for(a=[30,150,270]){v=pos(stop_radius,a);cy(stop_pillar_radius,stop_z-seat,v[0],v[1],seat);}
   for(a=[0,120,240])rotate([0,0,a])box(2.2,2,15.5,13.4,0,40.5);
  }
  for(a=[30,150,270]){v=pos(stop_radius,a);cy(1.25,13,v[0],v[1],stop_z-12.5);}
  cy(mount_flex_space_radius,mount_flex_space_height);
  cy(mount_clear_bore_diameter/2,mount_insertion_depth);
  translate([0,0,mount_flex_space_height])cylinder(h=mount_flex_space_radius-mount_clear_bore_diameter/2,r1=mount_flex_space_radius,r2=mount_clear_bore_diameter/2);
  rotate([0,0,45])box(6,4,2.5,12.75,0,38);
  box(clear+4.4,clear+4.4,.65,z=switch_seat_z-.65);
  for(a=[0:90:270],y=[-2.5,2.5])rotate([0,0,a])box(3.4,3.2,4,clear/2+1,y,switch_seat_z-4);
 }
}
mount_nominal_diameter=6.0;
mount_target_min_diameter=5.8;
mount_target_max_diameter=6.2;
mount_free_grip_diameter=5.4;
mount_clear_bore_diameter=6.8;
mount_insertion_depth=34.65;
mount_housing_radius=16.0;
mount_flex_space_radius=10.5;
mount_flex_space_height=27.0;
mount_flex_height=27.0;
mount_flex_radius=8.0;
mount_flex_radial_thickness=2.5;
mount_contact_radius=8.0;
mount_contact_half_angle_deg=9.0;
mount_root_width=4.5;

module mt_capsule(a,b,w,h){hull(){cy(w/2,h,a[0],a[1]);cy(w/2,h,b[0],b[1]);}}
module mt_sector(ri,ro,amin,amax,h){
 pts=concat([for(i=[0:96])let(a=amin+(amax-amin)*i/96)[ro*cos(a),ro*sin(a)]],[for(i=[96:-1:0])let(a=amin+(amax-amin)*i/96)[ri*cos(a),ri*sin(a)]]);
 linear_extrude(h)polygon(pts);
}
module mount_flex(){
 difference(){
  union(){for(a=[0,120,240])rotate([0,0,a]){
   mt_sector(mount_flex_radius-mount_flex_radial_thickness/2,mount_flex_radius+mount_flex_radial_thickness/2,0,90,mount_flex_height);
   mt_capsule([mount_flex_radius,0],[mount_housing_radius-3,0],mount_root_width,mount_flex_height);
   mt_capsule([0,3.8],[0,mount_flex_radius],2,mount_flex_height);
   rotate([0,0,90])translate([-(mount_contact_radius-mount_free_grip_diameter/2),0,0])mt_sector(mount_contact_radius,mount_contact_radius+1.2,-mount_contact_half_angle_deg,mount_contact_half_angle_deg,mount_flex_height);
  }}
  cylinder(h=3,r1=3.45,r2=mount_free_grip_diameter/2);
 }
}
module base(){union(){base_shell();mount_flex();}}

module body(){
 difference(){
  union(){
   translate([0,0,body_bottom_z])union(){original();socket();}
   cy(moving_plate_radius,body_bottom_z-plate_z,z=plate_z);
   ring(moving_guide_outer_radius,guide_outer_radius+guide_radial_clearance,body_bottom_z-moving_guide_bottom_z+.1,moving_guide_bottom_z);
   tip=switch_seat_z+switch_total_height+switch_contact_gap;
   cy(3,body_bottom_z-tip+.1,z=tip);
  }
  for(a=[0,120,240])rotate([0,0,a])box(2.6,2.6,plate_z-moving_guide_bottom_z+.1,14.4,0,moving_guide_bottom_z-.1);
  for(a=[90,210,330]){v=pos(spring_circle_radius,a);cy(spring_pad_radius+.25,1.5,v[0],v[1],plate_z-.1);}
  for(a=[30,150,270]){v=pos(stop_radius,a);cy(retainer_hole_radius,body_bottom_z-plate_z+2,v[0],v[1],plate_z-1);}
  box(6.5,11.5,body_bottom_z-plate_z+.2,-10.75,.75,plate_z-.1);
  box(8.5,15.5,body_bottom_z-plate_z+.2,8.739,.157,plate_z-.1);
  translate([0,0,body_bottom_z])union(){
   difference(){box(7,12,48,-10.75,.75);original();}
   difference(){box(9,16.2,48,8.7,.1);original();}
  }
 }
}
module spacer(){ring(retainer_spacer_radius,1.65,retainer_spacer_height);}
module shim(){difference(){box(clear-.2,clear-.2,shim_height);box(5,5,shim_height+2,z=-1);}}
if(part==0){
 color("LightSlateGray")base();color("CadetBlue")body();color("IndianRed")cradle();
 for(a=[90,210,330]){v=pos(spring_circle_radius,a);color("Goldenrod")translate([v[0],v[1],seat])spring();}
 for(a=[30,150,270]){v=pos(stop_radius,a);color("Tan")translate([v[0],v[1],stop_z])spacer();}
}else if(part==1)translate([0,0,-moving_guide_bottom_z])body();
else if(part==2)base();
else if(part==3)spring();
else if(part==4)translate([0,0,-switch_seat_z+.6])cradle();
else if(part==5)spacer();
else if(part==6)shim();

if(part==7)intersection(){base();cy(17,mount_insertion_depth+1);}
