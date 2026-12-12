#pragma once
#include "lettering.h"

constexpr char lineVS[]=R"(#version 300 es
out vec2 uv;
uniform vec3 centre,right;
uniform mat4 vp;
void main(){
    vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1)-.5;
    uv=vec2(p.x+.5,.5-p.y);
    vec3 pos=centre+.98*right*p.x+vec3(0.,.09188*p.y,0.);
    gl_Position=vp*vec4(pos,1.);
}
)";
constexpr char lineFS[]=R"(#version 300 es
precision highp float;
uniform sampler2D letters;
uniform vec2 row;
in vec2 uv;
out vec4 color;
void main(){
    vec2 p=vec2(uv.x,(uv.y+row.x)*.1);
    float glyph=texture(letters,p).r;
    float shadow=texture(letters,p-vec2(.002,.004)).r;
    float field=(1.-smoothstep(.34,.49,abs(uv.x-.5)))*(1.-smoothstep(.21,.50,abs(uv.y-.5)));
    float a=row.y*max(glyph,.4*shadow+.78*field);
    vec3 ink=(row.x>4.5&&row.x<7.5)||row.x<.5?vec3(1.,.88,.60):vec3(.86,.98,1.);
    color=vec4(mix(vec3(.01,.05,.10),ink,glyph)*a,a);
}
)";

struct Caption {
    GLuint program=0,texture=0;
    void init(GLuint shader){
        program=shader;
        std::vector<uint8_t> pixels;
        pixels.reserve(1024*960);
        for(auto r:lettering)pixels.insert(pixels.end(),r>>8,uint8_t(r&255));
        if(pixels.size()!=1024*960)throw std::runtime_error("lettering atlas");
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,1024,960,0,GL_RED,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    void draw(const Scene& s,const float* vp){
        float t=s.age;
        if(s.stage==1 && s.turned)return;
        int row=s.stage==0?(t<3?0:(s.lost>1?2:1)):s.stage+2;
        if(s.stage==3 && s.lost>1)row=9;
        float start=s.stage==0?(row?3.f:0):s.stage==5?6.f:1.3f;
        float phase=fmodf(std::max(t-start,0.f),21.f);
        float alpha=ease(phase*1.6f)*ease((row?7.f:3.f)-phase);
        if(alpha<.002f)return;
        const auto& gate=s.room;
        V p=gate.point({0,row==0?.48f:s.stage==3||s.stage==4?-.49f:-.345f,-1.f});
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program,"vp"),1,GL_FALSE,vp);
        glUniform3f(glGetUniformLocation(program,"centre"),p.x,p.y,p.z);
        glUniform3f(glGetUniformLocation(program,"right"),gate.right.x,gate.right.y,gate.right.z);
        glUniform2f(glGetUniformLocation(program,"row"),float(row),alpha);
        glBindTexture(GL_TEXTURE_2D,texture);
        glDisable(GL_DEPTH_TEST);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(0);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        glEnable(GL_DEPTH_TEST);
    }
    void drop(){
        glDeleteProgram(program);
        glDeleteTextures(1,&texture);
    }
};
