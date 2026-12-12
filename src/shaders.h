#pragma once
#include "glow.h"
constexpr char solidVS[]=R"(#version 300 es
layout(location=0) in vec3 p;
layout(location=1) in vec4 color;
layout(location=2) in vec4 packedNormal;
uniform vec3 right,forward,origin,eye;
uniform mat4 vp;
uniform float zoom,dusk;
uniform highp int kind;
out vec3 pigment,coord;
out float emissive,dist;
void main(){
    vec3 pos=origin+(right*p.x+vec3(0,p.y,0)-forward*p.z)*zoom;
    gl_Position=vp*vec4(pos,1.);
    vec3 rel=eye-pos;
    vec3 n=packedNormal.xyz;
    n*=sign(dot(n,vec3(dot(rel,right),rel.y,-dot(rel,forward))));
    vec3 sun=normalize(vec3(-.47,.74,-.48));
    float gold=clamp(dot(n,sun),0.,1.);
    float sky=clamp(n.y*.5+.5,0.,1.);
    vec3 occl=mix(vec3(.35,.41,.52),vec3(.80,.87,.93),sky);
    vec3 day=occl+gold*vec3(.54,.35,.18)+max(0.,-n.x)*vec3(.20,.11,.02);
    vec3 night=vec3(.235,.294,.53)+sky*vec3(.19,.11,.19)+gold*vec3(.81,.31,.22);
    emissive=packedNormal.a;
    vec3 light=mix(day,night,dusk);
    vec3 a=mix(light,vec3(1.),emissive);
    a+=vec3(.024,.016,.008)*max(0.,-n.z);
    pigment=color.bgr*a;
    coord=p;
    dist=length(rel);
}
)";
constexpr char solidFS[]=R"(#version 300 es
precision highp float;
in vec3 pigment,coord;
in float emissive,dist;
uniform float time,dusk;
uniform highp int kind;
out vec4 result;
void main(){
    vec3 c=pigment;
    if(kind==0 && coord.y<-.11 && coord.y>-1.37){
        vec2 p=coord.xz;
        float pillar=abs(fract((p.y-.36*p.x+.48)/1.82)-.5);
        float shadow=smoothstep(.31,.36,pillar)*smoothstep(-2.7,-1.6,p.y);
        float border=1.-smoothstep(.10,.46,abs(abs(p.x)-1.66));
        c*=1.-(1.-emissive)*(.29*shadow+.17*border);
        c+=vec3(.024,.017,.012)*sin(4.*p.x+3.*p.y+sin(p.x*2.));
    }
    vec3 haze=mix(vec3(.94,.81,.73),vec3(.36,.22,.43),dusk);
    float t=1.-exp(-.024*max(0.,dist-3.));
    c=mix(c,haze,t*(1.-.82*emissive));
    result=vec4(c,1.);
}
)";
constexpr char washVS[]=R"(#version 300 es
void main(){gl_Position=vec4(vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.),0.,1.);}
)";
constexpr char washFS[]=R"(#version 300 es
precision mediump float;
uniform float fade;
out vec4 result;
void main(){result=vec4(vec3(1.,.94,.83)*fade,fade);}
)";
