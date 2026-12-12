#pragma once
#include "geometry.h"
struct Hand {
    bool active=false;
    V joints[26]{};
    float radii[26]{};
    V palmUp{};
};
struct Pose {
    V origin{},right{1,0,0},fwd{0,0,-1};
    V point(V a)const{return origin+right*a.x+up*a.y-fwd*a.z;}
    V local(V p)const{V d=p-origin;return {dot(d,right),d.y,-dot(d,fwd)};}
};
constexpr V moonDir{-.475f,.625f,-1.f};
constexpr V slot{0,-.17f,-.53f};
struct Scene {
    Pose room;
    Hand hands[2];
    V head{},facing{},moon{},aim{},tip{};
    bool ready=false,turned=false,armed[2]{},pinch[2]{},engaged=false,waitRelease=false;
    int stage=0,owner=-1,next=-1;
    float time=0,age=0,hold=0,wait=0,transition=0,lost=0,flight=0,turnTime=0;
    V target() const;
    V view() const;
    float veil() const;
};
void chime(int stage,int event,float pan,float progress);
void step(Scene&,float,V,V);
void initGraphics();
void prepare(const Scene&);
void render(const Scene&,const float*,V);
void shutdownGraphics();
void drawHands(const Scene&,const float*,V);
void shutdownHands();
