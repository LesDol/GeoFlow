#version 450
layout(set=3,binding=0) uniform Scene {vec4 eye;vec4 forward;vec4 right;vec4 up;vec4 settings;};
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in float elevation;
layout(location=3) flat in int sky;
layout(location=0) out vec4 pixel;
float hash(vec2 p){
 vec3 q=fract(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);
}
float noise(vec2 p){
 vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
 return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
void main(){
 vec3 ray=normalize(pos-eye.xyz),sun=normalize(vec3(-.72,settings.y,.68));
 vec3 mist=vec3(.86,.87,.82);
 float light=max(dot(ray,sun),0.);
 vec3 color=mix(mist,vec3(.18,.44,.67),pow(clamp(ray.y,0.,1.),.51));
 color+=vec3(1,.75,.42)*(.45*pow(light,14.)+pow(light,700.));
 if(sky==1 && ray.y>.01){
  vec2 uv=ray.xz/(ray.y+.05)*2.;
  float cloud=noise(uv)*.6+noise(uv*3.)*.27+noise(uv*9.)*.13;
  color=mix(color,vec3(1,.98,.90),smoothstep(.52,.78,cloud)*smoothstep(0.,.28,ray.y)*.65);
 }
 if(sky==0){
  vec3 n=normalize(normal);
  vec2 p=pos.xz;
  float grain=noise(p*.06)*.14+noise(p*.35)*.07+noise(p*.009)*.22;
  float h=elevation+grain*100.-20.;
  vec3 grass=mix(vec3(.18,.34,.23),vec3(.61,.65,.32),smoothstep(40.,280.,h));
  vec3 rock=mix(vec3(.27,.26,.25),vec3(.59,.53,.45),grain*2.);
  float cliff=smoothstep(.22,.62,1.-n.y+grain*.42);
  vec3 base=mix(grass,rock,max(cliff,smoothstep(245.,385.,h)));
  base=mix(base,vec3(.95,.96,.96),smoothstep(378.,465.,h-130.*cliff));
  base=mix(vec3(.79,.70,.52),base,smoothstep(1.,13.,elevation-settings.x));
  color=base*(.79+grain)*(.41+.85*max(dot(n,sun),0.))+vec3(.05,.075,.105)*(1.-max(dot(n,sun),0.));
  if(elevation<settings.x){
   float ripple=noise(p*vec2(.055,.48)+up.w*.38);
   vec3 wave=normalize(vec3(.04*(noise(p*.1)-.5),1.,.09*(ripple-.5)));
   float fres=pow(1.-abs(dot(wave,ray)),4.);
   color=mix(vec3(.22,.66,.59),vec3(.035,.255,.32),smoothstep(0.,26.,settings.x-elevation));
   color=mix(color,mist,.64*fres)+.07*ripple+vec3(1.,.83,.54)*pow(max(dot(reflect(ray,wave),sun),0.),200.);
  }else if(settings.z>0.){
   float v=elevation/25.;
   color*=1.-.45*(1.-smoothstep(0.,max(.01,fwidth(v)),abs(fract(v+.5)-.5)));
  }
  float dist=length(pos-eye.xyz);
  color=mix(color,mist,1.-exp(-settings.w*dist*dist/3500000.));
 }
 pixel=vec4(color,1.);
}
