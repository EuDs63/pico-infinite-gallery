#include "scene.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(condition) do { if(!(condition)){ \
    std::fprintf(stderr,"FAIL %s:%d %s\n",__func__,__LINE__,#condition); \
    std::exit(1); } } while(0)

namespace {
struct Observations {
    std::vector<int> events;
    int stage=-1;
    float pan=0,progress=0;
} sound;
bool closeTo(V a,V b){return (a-b).len()<.00015f;}
constexpr V front{0,0,-1},away{1,0,0},low{0,-.8f,-.6f},offhand{.24f,.13f,-.31f};
}

void chime(int stage,int event,float pan,float progress){
    CHECK(stage>=0 && stage<=6 && event>=0 && event<=7);
    CHECK(std::isfinite(pan) && fabsf(pan)<=1.0001f);
    CHECK(std::isfinite(progress) && progress>=0 && progress<=1);
    sound.stage=stage;sound.pan=pan;sound.progress=progress;
    if(event)sound.events.push_back(event);
}

namespace {
// Tests use an independent local-to-tracking transform, including a translated
// origin and a pitched initial eye ray. All gesture coordinates below use
// metres in the entrance hall's frame of reference.
struct Visitor {
    Scene s;
    V origin{2.8f,1.13f,-1.42f},forward,right,head{},look{0,.17f,-1};
    float dt;
    explicit Visitor(int hz=90,float yaw=0):dt(1.f/hz){
        sound={};
        forward={sinf(yaw),0,-cosf(yaw)};
        right={cosf(yaw),0,sinf(yaw)};
        tick();
        CHECK(s.ready && s.stage==0);
        CHECK(closeTo(s.room.origin,origin) && closeTo(s.room.fwd,forward));
        CHECK(closeTo(s.room.right,right));
        CHECK(closeTo(s.view(),unit(look)));
    }
    V dir(V a)const{return right*a.x+up*a.y-forward*a.z;}
    void tick(){
        step(s,dt,origin+dir(head),dir(look));
        CHECK(sound.stage==s.stage && closeTo(s.view(),unit(look)));
        CHECK(s.owner>=-1 && s.owner<=1);
        CHECK(s.owner<0 || (s.pinch[s.owner] && s.hands[s.owner].active));
        CHECK(s.veil()>=0 && s.veil()<=1 && s.transition>=0 && s.transition<=1);
        CHECK(std::isfinite(s.moon.len()) && std::isfinite(s.time));
    }
    void wait(float seconds){
        for(int n=int(std::round(seconds/dt));n>0;--n)tick();
    }
    void face(V v,float seconds){
        look=unit(v);wait(seconds);
    }
    void aim(){look=unit(s.target()-head);}
    void finger(int i,V local,float gap){
        auto& h=s.hands[i];h.active=true;
        h.joints[5]=origin+dir(local-up*(gap*.5f));
        h.joints[10]=origin+dir(local+up*(gap*.5f));
    }
    void hand(int i,bool closed,V p=offhand){
        finger(i,p,closed?.014f:.059f);tick();
    }
    void tap(int i,V p=offhand){
        hand(i,false,p);hand(i,true,p);hand(i,false,p);
    }
    void pause(){
        float time=s.time,age=s.age,transition=s.transition;
        step(s,0,origin+dir(head),dir(look));
        CHECK(s.time==time && s.age==age && s.transition==transition);
        CHECK(s.owner<0 && !s.pinch[0] && !s.pinch[1] && !s.armed[0] && !s.armed[1]);
        CHECK(s.hold==0 && s.turnTime==0 && !s.engaged);
    }
    void arrive(int expected,bool keepLooking=false){
        CHECK(s.transition>.8f && s.next==expected);
        float peak=0;
        int before=s.stage;
        int frames=0;
        while(s.transition>0){
            tick();peak=std::max(peak,s.veil());
            if(s.transition>.5f)CHECK(s.stage==before);
            if(s.transition<.49f)CHECK(s.stage==expected);
            CHECK(++frames*dt<1.1f);
        }
        CHECK(peak>.99f && s.veil()==0 && s.next==-1);
        if(keepLooking){
            // Neither end of the door should immediately activate the other.
            // Keep the exact same eye ray across both sides of the transition.
            CHECK(expected==5 || expected==6);
            CHECK(dot(s.view(),unit(s.target()-head))>.985f);
            wait(expected==5?3.5f:8.5f);
            CHECK(s.stage==expected && s.transition==0 && s.waitRelease && s.hold==0);
            aim();wait(.29f);
            CHECK(s.waitRelease && !s.transition && s.hold==0);
        }
        face(low,.52f);
        CHECK(s.stage==expected && s.transition==0);
        CHECK(!s.waitRelease);
    }
    void returnToStairs(int side){
        CHECK(s.stage==1 && !s.turned);
        V turn={.93f*side,.05f,-.36f};
        face(turn,.16f);
        CHECK(s.turnTime>.12f && !s.turned);
        face(front,.1f);
        CHECK(s.turnTime==0 && s.stage==1);
        face(turn,.18f);pause();face(turn,.18f);
        CHECK(!s.turned);
        face(turn,.17f);
        CHECK(s.turned && s.stage==1);
        CHECK(closeTo(s.target(),V{0,1.03f,-4.69f}));
        face(away,.4f);
        CHECK(s.stage==1);
        face(front,.88f);
        CHECK(s.stage==2 && !s.turned);
        CHECK(closeTo(unit(s.target()),unit(moonDir)));
    }
    void dwell(float limit=4.f){
        aim();
        int before=s.stage,frames=0;
        float highest=0;
        while(s.stage==before && s.transition==0){
            tick();
            highest=std::max(highest,sound.progress);
            CHECK(++frames*dt<limit);
        }
        CHECK(highest>.97f);
    }
    void oneOfEach(){
        const std::vector<int> sequence{1,2,3,4,5,6,7};
        CHECK(sound.events==sequence);
        CHECK(s.stage==0 && !s.turned && s.owner==-1 && s.next==-1);
    }
};

void handsFree(int hz,float yaw,int turnSide){
    Visitor v(hz,yaw);auto& s=v.s;
    v.head={.076f,-.065f,.11f};
    v.face(front,1.28f);
    CHECK(s.lost>1.1f && s.transition==0 && !s.engaged);
    v.aim();v.wait(.68f);
    CHECK(s.hold>.38f && s.hold<.5f && sound.progress==s.hold);
    v.face(away,.27f);
    CHECK(!s.engaged && s.hold==0 && sound.events.empty());
    v.dwell();v.arrive(1);
    v.returnToStairs(turnSide);
    v.dwell();
    CHECK(s.stage==3 && s.owner==-1);
    v.face(away,1.f);CHECK(s.flight==1);
    v.dwell();v.arrive(4);
    v.dwell();v.arrive(5,true);
    v.face(away,1.75f);
    CHECK(s.stage==5 && s.transition==0);
    v.dwell(12.f);v.arrive(6,turnSide>0);
    if(turnSide<0){
        v.aim();v.wait(3.1f);
        CHECK(s.stage==6 && s.transition==0 && s.hold==0);
    }
    v.face(away,.22f);
    v.dwell(7.f);v.arrive(0);
    v.oneOfEach();
}

void oneHand(int hz,float yaw,int h){
    Visitor v(hz,yaw);auto& s=v.s;
    v.head={-.092f,.027f,-.12f};
    v.aim();v.hand(h,false);v.wait(3.1f);
    CHECK(s.lost==0 && s.transition==0 && s.hold==0);
    v.hand(h,true);
    CHECK(s.pinch[h] && s.next==1);
    v.wait(.13f);v.pause();v.wait(1.07f);
    CHECK(s.stage==1 && !s.pinch[h]);
    v.hand(h,false);v.returnToStairs(h?1:-1);
    v.aim();v.hand(h,true);
    CHECK(s.stage==3 && s.owner==h && s.flight==0);
    v.face(away,.81f);
    CHECK(s.flight==1 && closeTo(s.moon,offhand+up*.048f));
    v.hand(h,true,slot);
    CHECK(closeTo(s.moon,slot+up*.048f));
    v.hand(h,false,slot);
    CHECK(s.next==4 && s.owner==-1);
    v.arrive(4);
    // A nearby hand can also activate a mark when the face points elsewhere.
    v.face(away,.1f);v.tap(h,s.target()+V{.04f,0,0});
    v.arrive(5);
    v.aim();v.wait(2.19f);
    CHECK(s.transition==0 && s.hold==0 && s.stage==5);
    v.tap(h);v.arrive(6);
    v.aim();v.tap(h);v.arrive(0);
    v.oneOfEach();
}

void interruptedGesture(){
    Visitor v;auto& s=v.s;
    v.aim();v.hand(0,true);v.wait(1.36f);
    CHECK(!s.pinch[0] && !s.armed[0] && s.transition==0);
    // Hysteresis, off-axis taps, and a closed hand returning to view.
    v.face(away,.3f);v.tap(0);
    CHECK(sound.events.empty());
    v.hand(0,true);s.hands[0].active=false;v.wait(.13f);
    v.aim();v.hand(0,true);
    v.finger(0,offhand,.033f);v.tick();v.hand(0,true);
    CHECK(sound.events.empty() && !s.pinch[0]);
    v.hand(0,false);
    v.finger(0,offhand,.032f);v.wait(.19f);
    CHECK(!s.pinch[0] && s.transition==0);
    v.hand(0,true);v.wait(.12f);
    v.tap(0);v.tap(0);
    CHECK(sound.events.size()==1 && s.transition>0);
    v.wait(1.23f);v.returnToStairs(-1);
    v.aim();v.hand(1,false);v.hand(0,true);
    CHECK(s.owner==0);
    v.face(away,.82f);
    v.hand(1,true,slot);
    CHECK(s.owner==0 && s.stage==3);
    s.hands[0].active=false;v.tick();
    CHECK(s.owner==-1 && !s.pinch[0] && s.lost==0 && !s.transition);
    v.hand(0,true,slot);v.hand(0,false,slot);
    CHECK(!s.transition && s.owner==-1);
    v.hand(0,true);CHECK(s.owner==0);
    v.pause();v.aim();v.wait(.41f);v.hand(0,false);
    CHECK(!s.transition && s.owner==-1);
    v.tap(1);
    CHECK(s.next==4 && sound.events.size()==4);
}

void recovery(){
    Visitor v(90,2.61f);auto& s=v.s;
    v.face(low,1.65f);v.aim();v.wait(.57f);
    CHECK(s.hold>.33f);
    v.hand(1,false);
    CHECK(s.hold==0 && s.lost==0);
    s.hands[1].active=false;v.wait(1.04f);
    CHECK(s.hold==0);
    v.wait(.32f);CHECK(s.hold>0);
    v.pause();v.wait(.28f);CHECK(s.hold<.22f);
    v.look=away;v.tick();
    CHECK(s.hold==0);
    float before=s.time;
    step(s,7.0f,v.origin,v.forward);
    CHECK(s.time-before<.051f && !s.transition);
    s.ready=false;
    step(s,1.f/90,V{-.1f,.66f,4.8f},up);
    CHECK(closeTo(s.room.fwd,front) && closeTo(s.room.right,V{1,0,0}));
    CHECK(closeTo(s.room.origin,V{-.1f,.66f,4.8f}));
}
}

int main(){
    for(int hz:{60,72,90,120}){
        for(float yaw:{-1.15f,0.f,2.74f}){
            handsFree(hz,yaw,yaw<0?-1:1);
            oneHand(hz,yaw,0);oneHand(hz,yaw,1);
        }
        std::printf("PASS %d Hz, three initial headings, gaze and each hand through all seven stages\n",hz);
    }
    interruptedGesture();
    recovery();
    std::puts("PASS turn debounce, pinch hysteresis, pause, lost hand, retargeting and recenter");
}
