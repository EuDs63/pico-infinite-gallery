#pragma once
#include "scene.h"

namespace {
constexpr V ex{1,0,0},ez{0,0,1};
constexpr unsigned gilt=0xffb439,light=0xfff2bb,copper=0xb85c38,blue=0x15435e;
void hoop(Mesh& m,V c,V x,V y,float radius,float width,unsigned color,int count=48){
    V prev=c+x*radius;
    for(int i=1;i<=count;i++){
        float a=tau*i/count;
        V q=c+(x*cosf(a)+y*sinf(a))*radius;
        m.tube(prev,q,width,width,color,4);prev=q;
    }
}
void figure(Mesh& m,const Scene& s){
    V head=s.room.local(s.head),forward=s.view();
    V right=unit(cross(forward,up));
    if(right.len()<.9f)right=ex;
    V neck=head-up*.184f;
    m.tube(neck-up*.98f,neck,.29f,.15f,blue,10);
    m.tube(neck-up*1.05f,neck-up*.99f,.31f,.29f,gilt,10);
    m.ball(head,{.15f,.183f,.15f},0x22314e,12,8);
    m.tube(head+up*.053f,head+up*.086f,.147f,.147f,gilt,12);
    V back=head-forward*.138f;
    m.glow(back,.23f,gilt,1.2f);
    m.ball(back,{.04f,.064f,.04f},gilt,8,4);
    for(int i=0;i<2;i++){
        float sign=i?1.f:-1.f;
        const Hand& h=s.hands[i];
        V a=neck+right*(sign*.183f)-up*.047f;
        V b=h.active?s.room.local(h.joints[0]):a-up*.48f+right*(sign*.087f);
        V c=(a+b)*.5f+right*(sign*.092f)-up*.095f;
        m.tube(a,c,.084f,.055f,blue,7);m.tube(c,b,.06f,.037f,blue,7);
        m.ball(b,{.046f,.065f,.04f},light);
        if(h.active)for(int j:{5,10,15,20,25})m.tube(b,s.room.local(h.joints[j]),.013f,.008f,gilt,4);
    }
    // A scarlet scarf trails behind the hood.
    V a=neck+ez*.178f;
    for(int j=1;j<=18;j++){
        float u=j/18.f;
        V b=neck+V{-.34f*u+.056f*sinf(8*u-s.time),-.8f*u,.178f+u*.19f};
        m.quad(a-ex*.05f,a+ex*.05f,b+ex*.05f,b-ex*.05f,0xed4732);a=b;
    }
}
void details(Mesh& m,const Scene& s){
    float t=s.time;
    V goal=s.target();
    if(s.stage==4){
        // A marble and gold reliquary for the city, with a hinged lid.
        V c{0,-.188f,-.93f};
        m.box(c,{.722f,.11f,.57f},blue);
        m.box(c+up*.052f,{.73f,.008f,.59f},gilt);
        m.box(c-up*.048f,{.73f,.008f,.59f},copper);
        m.box(c+ez*.286f,{.075f,.075f,.021f},gilt);
        m.ball(c+ez*.307f,{.016f,.026f,.013f},0x18c3bb);
        for(float sign:{-1.f,1.f})for(float d:{-1.f,1.f})
            m.box(c+ex*(sign*.333f)+ez*(d*.282f),{.018f,.116f,.008f},gilt);
        float a=1.57f*ease(s.age/1.4f)+.23f;
        V edge=c-ez*.283f+up*.057f;
        auto lid=[&](float x,float q){return edge+ex*x+(up*sinf(a)+ez*cosf(a))*q;};
        m.quad(lid(-.36f,0),lid(.36f,0),lid(.36f,.57f),lid(-.36f,.57f),blue);
        for(float x:{-.36f,.36f})m.tube(lid(x,0),lid(x,.57f),.005f,.005f,gilt);
        m.tube(lid(-.36f,.57f),lid(.36f,.57f),.005f,.005f,gilt);
        hoop(m,lid(0,.285f)+ez*.005f,ex,up*sinf(a)+ez*cosf(a),.238f,.005f,gilt);
        for(int j=0;j<36;j++){
            V p=lid(.29f*cosf(j*2.4f),.26f+.24f*sinf(j*.72f))+ez*.007f;
            m.glow(p,.017f,light,.9f);
        }
        goal={0,-.064f,-.592f};
    }else if(s.stage==3){
        m.emission=.86f;
        float r=.044f+.10f*(1-ease(s.flight));
        m.ball(s.moon,{r,r,r},0xffdc90,16,10);
        hoop(m,s.moon,ex,up,r*1.18f,.0015f,light);
        m.glow(s.moon,.35f,gilt,.67f);
        m.emission=0;
        m.tube(slot-up*.151f,slot-up*.121f,.084f,.039f,blue);
        m.tube(slot-up*.12f,slot-up*.08f,.023f,.023f,gilt);
        m.tube(slot-up*.08f,slot-up*.064f,.019f,.065f,gilt);
    }else if(s.stage==5){
        float k=.136f;
        m.box(goal-up*.204f,{.39f,.036f,.155f},blue);
        m.box(goal-up*.179f,{.32f,.017f,.139f},gilt);
        for(float x:{-k,k})m.box(goal+ex*x-up*.077f,{.036f,.226f,.06f},light);
        for(int j=0;j<20;j++){
            float a=j*tau/40,b=(j+1)*tau/40;
            auto crown=[&](float u){return goal+up*.033f+(ex*cosf(u)+up*sinf(u))*k;};
            m.tube(crown(a),crown(b),.018f,.018f,gilt,6);
        }
    }
    if(s.stage==6 || (s.stage==0 && s.next==1)){
        const float u=s.stage==6?1:ease((1-s.transition)*1.95f);
        for(int i=0;i<8;i++){
            float k=i*.125f;
            float h=.96f*sinf(t*.77f+k*6.28f);
            float shift=s.stage==6?0.f:5.f*u;
            V p={0,1.03f-k*.76f,-4.69f-k*1.7f+shift};
            float r=.27f+k*.56f+u*.82f;
            float a=.48f*k+.01f*h;
            V dx=ex*cosf(a)+up*sinf(a),dy=up*cosf(a)-ex*sinf(a);
            for(int j=0;j<46;j++){
                float v=j*tau/46.f;
                V point=p+(dx*sinf(v)+dy*cosf(v))*r;
                m.glow(point,.159f,gilt,.78f);
            }
        }
    }
    m.emission=.9f;
    if(s.stage==1){
        if(!s.turned)for(int side:{1,-1}){
            for(int j=0;j<5;j++){
                float a=.39f+j*.181f;
                V d={side*sinf(a),.035f,-cosf(a)};
                V dx=V{side*cosf(a),0,sinf(a)}*.066f;
                V p=d*1.37f;
                for(float sign:{-.052f,.052f})m.tube(p+up*sign-dx*.44f,p+dx*.44f,.007f,.007f,gilt);
                m.glow(p,.16f,gilt,.62f+.49f*sinf(5*t-j*1.15f));
            }
        }
    }else{
        float r=s.stage==0?.26f:s.stage==2?5.8f:s.stage==3?.074f:s.stage==4?.032f:s.stage==5?.079f:.089f;
        V z=unit(goal*-1),x=unit(cross(up,z)),y=unit(cross(z,x));
        hoop(m,goal,x,y,r,r*.044f,blue);
        hoop(m,goal+z*(r*.04f),x,y,r,r*.026f,gilt);
        for(int i=0;i<60;i++){
            float a=i*tau/60;
            V d=x*sinf(a)+y*cosf(a);
            if(i%15==0)m.tube(goal+d*(r*1.08f),goal+d*(r*1.26f),r*.06f,0,gilt,5);
            if(i<60*s.hold)m.glow(goal+d*(r*.88f)+z*(r*.06f),r*.28f,light,1.4f);
        }
        if(s.stage!=2 && s.stage!=3){
            V a=x*(r*.28f),b=y*(r*.42f);
            m.quad(goal-a,goal+b,goal+a,goal-b,gilt);
            m.glow(goal,r*1.55f,light,.78f+.18f*sinf(3*t));
        }
    }
    for(int i=0;i<475;i++){
        float y=hash(i+3)+t*(.009f+hash(i+8)*.052f);
        float a=hash(i+7)*tau+t*.041f;
        float r=.9f+5*hash(i+434);
        V p=V{r*cosf(a),(y-floorf(y))*6.f-1.3f,r*sinf(a)};
        m.glow(p,.023f+.041f*hash(i+271),i%3?light:0xff9252,.6f+.53f*sinf(i+t*1.75f));
    }
}
}
