#version 450
layout(set=1,binding=0) uniform Scene {vec4 eye;vec4 forward;vec4 right;vec4 up;vec4 settings;};
layout(set=0,binding=0,std430) readonly buffer Terrain {vec4 data[];};
layout(location=0) out vec3 pos;
layout(location=1) out vec3 normal;
layout(location=2) out float elevation;
layout(location=3) flat out int sky;
void main(){
 int i=gl_VertexIndex-3;
 sky=i<0?1:0;
 if(i<0){
  vec2 p=vec2((gl_VertexIndex<<1)&2,gl_VertexIndex&2)*2.-1.;
  gl_Position=vec4(p,.9999999,1);
  pos=eye.xyz+forward.xyz+right.xyz*p.x*eye.w+up.xyz*p.y*forward.w;
  normal=vec3(0,1,0);elevation=0;
 }else{
  int cell=i/6;
  int corner=int[6](0,1,513,513,1,514)[i%6];
  int index=(cell/512)*513+cell%512+corner;
  vec4 point=data[index];
  elevation=point.x;
  normal=point.yzw;
  pos=vec3(float(index%513-256)*8,max(elevation,settings.x),float(index/513-256)*8);
  vec3 d=pos-eye.xyz;
  float z=dot(d,forward.xyz);
  gl_Position=vec4(dot(d,right.xyz)/eye.w,dot(d,up.xyz)/forward.w,z*1.0001-.8,z);
 }
}
