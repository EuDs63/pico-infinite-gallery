#pragma once
constexpr char glowVS[]=R"(#version 300 es
layout(location=0) in vec3 pos;
layout(location=1) in float diameter;
layout(location=2) in vec4 color;
layout(location=3) in float opacity;
uniform vec3 right,forward,origin;
uniform mat4 vp;
uniform float scale,zoom;
out vec4 ink;
void main(){
    vec3 p=origin+zoom*(right*pos.x+vec3(0,pos.y,0)-forward*pos.z);
    gl_Position=vp*vec4(p,1.);
    gl_PointSize=clamp(scale*zoom*diameter/max(.12,gl_Position.w),1.75,300.);
    ink=vec4(color.bgr,opacity*smoothstep(.1,.25,gl_Position.w));
}
)";
constexpr char glowFS[]=R"(#version 300 es
precision mediump float;
in vec4 ink;
out vec4 result;
void main(){
    vec2 uv=gl_PointCoord*2.-1.;
    float d=dot(uv,uv);
    float alpha=max(0.,exp2(-7.8*d)-.006)*ink.a;
    result=vec4(ink.rgb*alpha,min(alpha,.93));
}
)";
