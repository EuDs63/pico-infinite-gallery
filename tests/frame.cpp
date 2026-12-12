#include "scene.h"
void chime(int,int,float,float){}
extern "C" __declspec(dllexport) void frame(float elapsed,float angle,float aspect,int mode,int index){
    Scene s;
    
    V eye{};
    step(s,1/90.f,eye,{0,0,-1});
    s.stage=mode;s.age=index?2.4f:14.f;s.time=elapsed;
    s.engaged=true;
    s.moon={.143f,.024f,-.46f};s.flight=1;
    float pitch=angle*tau/360+(mode==5?.15f:mode==4?-.067f:mode==3?-.11f:.129f);
    float turn=0;
    float f=mode==4?2.19f:mode==5?1.51f:mode==1?2.62f:mode==3?1.35f:1.39f;
    V z={-sinf(turn)*cosf(pitch),-sinf(pitch),cosf(turn)*cosf(pitch)};
    V x=unit(cross(up,z)),y=cross(z,x);
    float n=.032f,farClip=100;
    float b=(n+farClip)/(n-farClip),d=2*n*farClip/(n-farClip);
    x=x*(f/aspect);y=y*f;
    float vp[]={x.x,y.x,b*z.x,-z.x,x.y,y.y,b*z.y,-z.y,x.z,y.z,b*z.z,-z.z,
        -dot(x,eye),-dot(y,eye),d-b*dot(z,eye),dot(z,eye)};
    initGraphics();
    prepare(s);
    render(s,vp,eye);
    shutdownHands();shutdownGraphics();
}
