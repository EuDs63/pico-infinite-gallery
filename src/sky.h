#pragma once
constexpr char skyVS[]=R"(#version 300 es
layout(location=0) in vec3 pos;
uniform mat4 vp;
uniform vec3 eye,right,forward;
out vec3 ray;
void main(){
    ray=pos;
    gl_Position=vp*vec4(eye+41.*(right*pos.x+vec3(0,pos.y,0)-forward*pos.z),1.);
}
)";
constexpr char skyFS[]=R"(#version 300 es
precision highp float;
uniform sampler2D field;
uniform float time,dusk,moon;
uniform vec3 lunar;
in vec3 ray;
out vec4 result;
void main(){
    vec3 d=normalize(ray);
    float alt=smoothstep(-.09,.92,d.y);
    vec3 day=mix(vec3(1.,.84,.686),vec3(.095,.539,.72),pow(alt,.55));
    vec3 night=mix(vec3(.955,.42,.29),vec3(.093,.077,.28),pow(alt,.41));
    vec3 c=mix(day,night,dusk);
    vec2 q=d.xz/(.15+abs(d.y));
    vec2 w=vec2(.004,.001)*time;
    float v=texture(field,q*.13+w).r;
    float tile=texture(field,q*.24-w*.36).r;
    float density=smoothstep(.39,.65,.72*v+.28*tile);
    float fog=smoothstep(.0,.42,-d.y);
    vec3 lit=mix(vec3(1.,.944,.831),vec3(.97,.439,.39),dusk);
    c=mix(c,lit,density*(.36+.37*fog)*(1.-.56*alt));
    c=mix(c,mix(vec3(.78,.79,.78),vec3(.28,.21,.41),dusk),fog*(1.-density*.85));
    c+=dusk*texture(field,vec2(d.x+.12*d.z,d.y+.25*d.z)*1.26).bbb*alt*1.4;
    vec3 m=normalize(lunar);
    float ds=length(d-m);
    c+=vec3(.38,.25,.12)*exp2(-ds*6.)*moon;
    vec3 left=normalize(cross(m,vec3(0,1,0)));
    vec2 uv=vec2(dot(d,left),dot(d,cross(left,m)));
    float r=length(uv)/.146;
    if(dot(d,m)>0. && r<1.26){
        float frac=sqrt(max(0.,1.-r*r));
        float z=texture(field,uv*.87).r;
        float sand=texture(field,uv*1.91).r;
        vec3 rock=mix(vec3(.96,.66,.37),vec3(1.15,1.1,.915),smoothstep(-.15,.48,frac+uv.x*1.8));
        vec3 body=rock*(.82+.19*z+.12*sand);
        c=mix(c,body,moon*(1.-smoothstep(.992,1.004,r)));
        float line=1.-smoothstep(.005,.014,min(abs(r-1.11),abs(r-1.18)));
        c+=line*vec3(.99,.72,.38)*moon;
    }
    result=vec4(c,1.);
}
)";
