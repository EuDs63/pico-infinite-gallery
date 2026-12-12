#include "scene.h"
namespace {
V localDir(const Pose& room,V d){return {dot(room.right,d),d.y,-dot(room.fwd,d)};}
void release(Scene& s){
    s.pinch[0]=s.pinch[1]=s.armed[0]=s.armed[1]=false;
    s.engaged=false;s.hold=0;s.owner=-1;s.turnTime=0;
}
void go(Scene& s,int to){
    s.next=to;s.transition=1;s.hold=0;s.engaged=false;s.owner=-1;
}
void enter(Scene& s,int to){
    s.age=0;s.stage=to;s.waitRelease=to>=5;s.hold=0;s.turned=false;s.wait=.66f;s.turnTime=0;
}
}
V Scene::view()const{return localDir(room,facing);}
V Scene::target()const{
    switch(stage){
        case 0:return {0,1.03f,-4.69f};
        case 1:return turned?V{0,1.03f,-4.69f}:V{2.35f,.17f,-.88f};
        case 2:return unit(moonDir)*30.f;
        case 3:return slot;
        case 4:return {0,-.105f,-.91f};
        case 5:return {0,-.21f,-1.14f};
        default:return {0,-.39f,-1.06f};
    }
}
float Scene::veil()const{
    return ease((.5f-fabsf(transition-.5f))*2);
}
void step(Scene& s,float dt,V head,V forward){
    s.head=head;s.facing=unit(forward);
    if(!s.ready){
        V f=unit(V{s.facing.x,0,s.facing.z});
        if(f.len()<.99f)f={0,0,-1};
        s.room={head,cross(f,up),f};s.ready=true;
        release(s);
    }
    if(!(dt>0)){release(s);return;}
    dt=std::min(.05f,dt);
    s.age+=dt;s.time+=dt;s.wait=std::max(0.f,s.wait-dt);
    int event=0;
    if(s.transition>0){
        s.transition=std::max(0.f,s.transition-dt*1.28f);
        if(s.next>=0 && s.transition<=.5f){enter(s,s.next);s.next=-1;}
    }
    int fresh=-1;
    bool tracked=false;
    for(int i=0;i<2;i++){
        auto& h=s.hands[i];
        if(!h.active){
            s.armed[i]=s.pinch[i]=false;
            if(i==s.owner)s.owner=-1;
            continue;
        }
        tracked=true;
        float d=(h.joints[10]-h.joints[5]).len();
        if(d>.043f){s.armed[i]=true;s.pinch[i]=false;}
        else if(d<.026f && s.armed[i] && !s.pinch[i]){
            fresh=i;s.pinch[i]=true;s.armed[i]=false;
        }
    }
    s.lost=tracked?0:s.lost+dt;
    V v=s.view(),p=s.room.local(head);
    s.aim=unit(s.target()-p);
    float alignment=dot(v,s.aim);
    if(alignment<.96f)s.waitRelease=false;
    bool ready=s.transition==0 && s.wait==0 && s.age>.74f;
    if(s.stage==1 && ready){
        if(!s.turned){
            s.turnTime=(fabsf(v.x)>.73f||v.z>0)?s.turnTime+dt:0;
            if(s.turnTime>.27f){s.turned=true;event=2;s.turnTime=0;}
        }else if(-v.z>.85f){enter(s,2);s.turnTime=0;}
    }else if(s.stage==3){
        bool seat=false;
        if(s.owner>=0){
            auto& h=s.hands[s.owner];
            s.tip=s.room.local((h.joints[5]+h.joints[10])*.5f);
            if(!s.pinch[s.owner]){
                seat=(s.tip-slot).len()<.18f || alignment>.925f;
                s.owner=-1;
            }
        }
        V dest=s.owner>=0?s.tip+up*.048f:V{.175f,.017f,-.47f};
        s.flight=sat(s.flight+dt*1.56f);
        s.moon=mix(unit(moonDir)*3.6f,dest,ease(s.flight))+up*(.21f*sinf(s.flight*tau*.5f));
        if(fresh>=0 && s.owner<0 && ready){
            if(alignment>.94f)seat=true;
            else s.owner=fresh;
        }
        s.engaged=s.owner<0 && s.lost>1.1f && alignment>.982f && ready;
        s.hold=s.engaged?s.hold+dt/1.32f:0;
        if((s.flight>=1 && s.hold>=1)||seat){go(s,4);event=4;}
    }else if(ready){
        const bool restart=s.stage==6;
        bool near=false;
        if(fresh>=0){
            V finger=s.room.local(s.hands[fresh].joints[10]);
            near=(finger-s.target()).len()<.23f;
        }
        s.engaged=(alignment>(s.stage==2?.977f:.985f));
        bool gaze=!s.waitRelease && s.lost>1.1f && s.engaged && (!restart || s.age>5);
        s.hold=gaze?s.hold+dt/(restart?2.45f:1.55f):0;
        bool tap=fresh>=0 && (near || alignment>(s.stage==2?.91f:.82f));
        if(s.hold>=1 || tap){
            if(s.stage==2){
                enter(s,3);s.flight=0;s.moon=unit(moonDir)*3.6f;s.owner=fresh;event=3;
            }else{
                event=restart?7:s.stage+1;
                go(s,restart?0:s.stage+1);
            }
        }
    }else{s.hold=0;s.engaged=false;}
    chime(s.stage,event,sat(.5f+.5f*dot(s.aim,cross(v,up)))*2-1,sat(s.hold));
}
