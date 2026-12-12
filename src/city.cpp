#include "geometry.h"

namespace {
using Ink=uint32_t;
constexpr Ink cream=0xfff0d7, chalk=0xfffcf0, wheat=0xeac697, shadow=0xb18976;
constexpr Ink sun=0xffdd80, gold=0xf2a641, bronze=0x92512f, night=0x14334a;
constexpr Ink jade=0x147579, teal=0x17a69b, turquoise=0x48d6be, deep=0x10505c;
constexpr Ink coral=0xf05d3f, garnet=0xa62833, water=0x39cecf, spray=0xb5fff4;
constexpr V X{1,0,0},Z{0,0,1};
V polar(float a){return {sinf(a),0,cosf(a)};}
V point(V axis,float a,float radius){return (axis*cosf(a)+up*sinf(a))*radius;}

// One strip of a lathed surface. Adjacent courses share their end rings.
void course(Mesh& m,V c,float dy,float r,float R,Ink color,int n=12,Ink rib=0){
    V p=c+Z*r,q=c+Z*R+up*dy;
    for(int i=1;i<=n;i++){
        V u=polar(i*tau/n),a=c+u*r,b=c+u*R+up*dy;
        Ink k=(rib && (i&1))?rib:color;
        if(r>0)m.tri(p,a,q,k);
        if(R>0)m.tri(q,a,b,k);
        p=a;q=b;
    }
}
void band(Mesh& m,V c,float height,float radius,Ink color,int n){
    m.tube(c,c+up*height,radius,radius,color,n);
}
void disk(Mesh& m,V c,V x,V z,float r,float R,Ink color,int n){
    V p=c+x*r,q=c+x*R;
    for(int j=1;j<=n;j++){
        float a=j*tau/n;
        V d=x*cosf(a)+z*sinf(a),l=c+d*r,h=c+d*R;
        if(r>0)m.tri(p,q,l,color);
        m.tri(l,q,h,color);
        p=l;q=h;
    }
}
void banner(Mesh& m,V top,V x,float w,float length){
    V z=cross(x,up);
    m.tube(top-x*(w*.63f),top+x*(w*.63f),w*.055f,w*.055f,gold,6);
    V low=top-up*length;
    for(int j=0;j<6;j++){
        auto p=[&](int i,float f){
            return mix(top,low,f)+x*(w*(i-3)/6.f)+z*(w*(.08f*(i%2)+.11f*f));
        };
        m.quad(p(j,0),p(j+1,0),p(j+1,1),p(j,1),j%2?coral:0xd13730);
        m.tri(p(j,1),p(j+1,1),low-up*(.64f*w)+z*(w*.34f),j%2?coral:garnet);
    }
    V medallion=top-up*(.53f*length)+z*(w*.23f);
    m.quad(medallion+x*(.28f*w),medallion+up*(w*.42f),
           medallion-x*(.28f*w),medallion-up*(w*.42f),sun);
    m.quad(medallion+x*(.14f*w)+z*.006f,medallion+up*(w*.25f)+z*.006f,
           medallion-x*(.14f*w)+z*.006f,medallion-up*(w*.25f)+z*.006f,garnet);
}
void cypress(Mesh& m,V c,float h){
    V mid=c+up*(.42f*h);
    course(m,c,.24f*h,.032f*h,.042f*h,bronze,5);
    course(m,c+up*(.16f*h),.26f*h,.052f*h,.155f*h,deep,6,jade);
    course(m,mid,.58f*h,.155f*h,0,jade,6,teal);
}
// Stone drum, pointed fenestration, gilded cornice and a scalloped crown.
void needle(Mesh& m,V c,float h,float r,int grade=0,bool red=false){
    int n=grade==2?16:grade==1?10:8;
    Ink tile=red?garnet:deep,light=red?coral:teal;
    V top=c+up*h;
    course(m,c,h,r,r*.89f,cream,n,chalk);
    band(m,top,.115f*r,r*1.13f,gold,n);
    course(m,top+up*(.115f*r),.25f*r,r*1.13f,r*.84f,tile,n,light);
    float e=.365f;
    const float section[][2]={{.365f,.84f},{.57f,.9f},{1.05f,.75f},{1.42f,.39f},{1.75f,.075f}};
    for(int k=1;k<=4;k++){
        course(m,top+up*(e*r),(section[k][0]-e)*r,section[k-1][1]*r,section[k][1]*r,
               k<=2?tile:light,n,k<=2?light:(red?0xff9654:turquoise));
        e=section[k][0];
    }
    course(m,top+up*(1.75f*r),.89f*r,.084f*r,0,gold,6);
    V finial=top+up*(r*1.93f);
    m.ball(finial,{r*.135f,r*.17f,r*.135f},sun,6,3);
    m.glow(finial,.61f*r,sun,.68f);
    if(h>1.9f*r){
        for(int j=0;j<n;j++){
            float a=(j+.5f)*tau/n;
            V d=polar(a),x=cross(up,d);
            auto facade=[&](float y){
                return c+up*y+d*(r*(1.0f-.11f*y/h)*cosf(tau/(2*n))+.007f);
            };
            float high=h-(grade==2?3.26f:grade==1?1.69f:.56f)*r;
            float low=grade?.21f*r:std::max(.18f*r,high-1.58f*r);
            if(high-low<.39f*r)continue;
            float rise=std::min(.31f*r,.30f*(high-low));
            V dx=x*(r*(grade?.118f:.17f)),roof=facade(high-rise),base=facade(low);
            m.quad(base-dx,base+dx,roof+dx,roof-dx,j%3?deep:night);
            m.tri(roof-dx,roof+dx,facade(high),deep);
            V p=facade(high-rise*1.21f)+d*.008f;
            m.quad(p+dx*.62f,p+up*(rise*.54f),p-dx*.62f,p-up*(rise*.54f),
                   (j%3==0 || red)?sun:turquoise);
            if(grade==1 && high>1.8f*r){
                V q=facade(low+.26f*r)+d*.008f;
                m.quad(q+dx,q+up*(.08f*r),q-dx,q-up*(.08f*r),gold);
            }
        }
    }
    if(grade){
        band(m,top-up*(1.37f*r),.14f*r,r*1.05f,wheat,n);
        course(m,top-up*(1.55f*r),.18f*r,.89f*r,1.05f*r,shadow,n);
        course(m,top-up*(.15f*r),.15f*r,.89f*r,1.13f*r,shadow,n);
        for(int i=0;i<n;i++){
            V d=polar((i+.5f)*tau/n),x=cross(up,d);
            for(int level=0;level<grade;level++){
                V t=top-up*((.57f+level*1.8f)*r)+d*((.923f+level*.044f)*r);
                V dx=x*(r*(grade==2?.115f:.155f)),dy=up*(.59f*r);
                m.quad(t-dx-dy,t+dx-dy,t+dx,t-dx,night);
                m.tri(t-dx,t+dx,t+dy*.46f,night);
                V p=t-dy*.17f+d*.012f;
                m.quad(p+dx*.53f,p+dy*.24f,p-dx*.53f,p-dy*.24f,hash(i*23+level)> .43f?sun:teal);
            }
            if(grade==2 && (i%2)==0){
                V p=top+d*(r*.938f);
                m.box(p-up*(.67f*r),{r*.071f,r,r*.12f},chalk,(i+.5f)*tau/n);
            }
        }
    }
}
// An entire island is suspended from its decorated rim, with the underside
// tapering to a gold plumb bob. This silhouette stays clear in miniature.
void isle(Mesh& m,V c,float r,int n=12){
    course(m,c-up*(.13f*r),.13f*r,.94f*r,r,cream,n);
    course(m,c-up*(.166f*r),.036f*r,.94f*r,.94f*r,gold,n);
    course(m,c-up*(.5f*r),.334f*r,.6f*r,.89f*r,wheat,n,shadow);
    course(m,c-up*(.98f*r),.48f*r,.12f*r,.60f*r,deep,n,jade);
    course(m,c-up*(1.25f*r),.27f*r,0,.12f*r,gold,n);
    disk(m,c,X,Z,0,r,chalk,n);
    for(int i=0;i<n;i+=2){
        V q=c+polar(i*tau/n)*(.73f*r)-up*(.3f*r);
        course(m,q,-(.33f+.35f*hash(i+257))*r,.127f*r,0,cream,5,wheat);
    }
}

void bridge(Mesh& m,V a,V b,int spans,float width,bool canal=false){
    float l=(b-a).len(),span=l/spans;
    V x=unit(b-a),z=cross(x,up),c=(a+b)*.5f;
    float yaw=atan2f(z.x,z.z);
    m.box(c-up*.09f,{l,.18f,width},wheat,yaw);
    for(int s:{-1,1}){
        V side=c+z*(s*width*.477f);
        m.box(side+up*.073f,{l,.146f,.085f},chalk,yaw);
        m.box(side+up*.157f,{l,.022f,.093f},gold,yaw);
    }
    m.box(c+up*.012f,{l,.025f,width*.84f},canal?water:cream,yaw);
    const float r=.403f*span;
    V offset=z*(width*.40f);
    for(int i=0;i<=spans;i++){
        V p=a+x*(span*i);
        float h=r*2.85f;
        m.box(p-up*(.5f*h+.17f),{span*.19f,h,width*.8f},chalk,yaw);
        m.box(p-up*(r+.235f),{span*.24f,.11f,width*.87f},wheat,yaw);
        m.box(p-up*h,{span*.235f,.09f,width*.86f},gold,yaw);
        course(m,p-up*(h+.11f),-.83f*r,.22f*span,0,shadow,4);
        if(i==spans)break;
        V center=p+x*(.5f*span)-up*(r+.22f);
        V prev=center+x*r;
        for(int k=1;k<=10;k++){
            V next=center+point(x,k*tau/20,r);
            V p1=prev,p2=next;
            p1.y=p2.y=c.y-.179f;
            for(int s:{1,-1}){
                V o=offset*float(s);
                m.quad(prev+o,next+o,p2+o,p1+o,k==5||k==6?wheat:cream);
            }
            m.quad(prev+offset,next+offset,next-offset,prev-offset,shadow);
            prev=next;
        }
    }
}
void stairs(Mesh& m,V a,V b,int steps,float w){
    V flat=b-a;flat.y=0;
    float yaw=atan2f(flat.x,flat.z),run=flat.len()/steps;
    float rise=(b.y-a.y)/steps;
    for(int i=0;i<steps;i++){
        V p=mix(a,b,(i+.5f)/steps);
        m.box(p-up*.085f,{w,rise+.17f,run},cream,yaw);
        m.box(p+up*(.5f*rise),{w+.06f,.029f,run+.018f},i%4?chalk:wheat,yaw);
        if(a.x==0 && b.x==0){
            V t=p+up*(rise*.5f+.017f),x=X*(w*.172f),z=Z*(run*.5f+.011f);
            m.quad(t-x-z,t+x-z,t+x+z,t-x+z,coral);
            m.quad(t-x+z,t+x+z,t+x+z-up*rise,t-x+z-up*rise,garnet);
            for(int k:{1,-1}){
                V q=t+x*(k*.873f)+up*.003f;
                m.quad(q-X*.009f-z,q+X*.009f-z,q+X*.009f+z,q-X*.009f+z,sun);
            }
            if(i%4==1){
                V q=t+up*.003f;
                m.quad(q+x*.59f,q+z*.82f,q-x*.59f,q-z*.82f,sun);
            }
        }
    }
    V z=unit(flat),x=cross(up,z);
    for(int k:{-1,1}){
        V o=x*(w*.495f*k)+up*.19f;
        m.tube(a+o,b+o,.052f,.052f,gold,5);
        for(int i=0;i<=steps;i+=4){
            V p=mix(a,b,float(i)/steps)+o;
            m.box(p-up*.125f,{.077f,.33f,.077f},shadow,yaw);
        }
    }
}

struct Fall {V lip; float width,height; V x;};
const Fall cascades[]={
    {{-3.56f,1.03f,-5.34f},.83f,6.f,X},{{5.24f,2.13f,-6.46f},1.2f,7.f,X},
    {{-7.69f,2.76f,-8.38f},.61f,8.4f,X},{{-6.18f,.3f,4.40f},.97f,5.3f,Z},
    {{3.92f,.65f,7.52f},1.55f,5.1f,X*-1},{{9.4f,1.3f,1.8f},.89f,5.98f,Z}
};
V curtain(const Fall& f,float u,float v){
    V z=cross(f.x,up);
    float drop=v*f.height;
    return f.lip+f.x*(f.width*u*(1-.29f*v))+z*(.46f*sqrtf(drop)+.15f*sinf(4*u)*v)-up*drop;
}
void cascade(Mesh& m,const Fall& f){
    V z=cross(f.x,up);
    float y=atan2f(z.x,z.z);
    m.box(f.lip-z*.57f-up*.118f,{f.width+.32f,.20f,1.18f},gold,y);
    m.box(f.lip-z*.61f-up*.031f,{f.width,.059f,1.22f},water,y);
    for(int s:{1,-1})
        m.box(f.lip-z*.59f+f.x*(s*(f.width+.14f)*.5f),{.13f,.2f,1.21f},cream,y);
    float old=m.emission;m.emission=.46f;
    for(int i=0;i<18;i++){
        float u=i/18.f-.5f,U=(i+1)/18.f-.5f;
        float end=.78f+.22f*hash(i+627);
        Ink color=i==0||i==17?spray:hash(i+827)>.68f?0x86eedf:hash(i+7)>.49f?0x29b0bd:water;
        V l=curtain(f,u,0),r=curtain(f,U,0);
        for(int k=1;k<=6;k++){
            float v=end*k*k/36;
            V p=curtain(f,u,v),q=curtain(f,U,v);
            m.quad(l,r,q,p,color);l=p;r=q;
        }
        m.tri(l,r,curtain(f,(u+U)*.5f,end+.07f),color);
    }
    m.emission=old;
}

void observatory(Mesh& m){
    V c{0,-1.30f,0};
    isle(m,c,2.89f,16);
    for(float r:{.69f,.76f,1.27f,1.44f,2.26f,2.35f,2.53f})
        disk(m,c+up*.0032f,X,Z,r,r+.025f,r>1.3f?gold:jade,112);
    for(int i=0;i<96;i++){
        float a=tau*i/96;
        V d=polar(a),x=cross(up,d);
        V p=c+d*2.27f+up*.002f;
        m.tri(p-x*.026f,p+x*.026f,p-d*(i%4?.084f:.201f),i%4?gold:jade);
        if(i%6)continue;
        V q=c+up*.002f+d*.34f;
        V tip=c+up*.002f+d*(i%12?.68f:1.26f);
        m.tri(q-x*.104f,q+d*.074f,tip,teal);
        m.tri(q+x*.104f,q+d*.074f,tip,deep);
    }
    // A low balcony with an unobstructed stair landing at the front.
    for(int j=-14;j<=14;j++){
        float a=tau*j/32;
        V d=polar(a),p=c+d*2.61f;
        float h=.35f;
        m.box(p+up*(h*.5f),{.078f,h,.078f},wheat,a);
        if(j%2==0){
            m.box(p+up*.052f,{.18f,.105f,.18f},cream,a);
            m.box(p+up*(h+.03f),{.134f,.102f,.134f},deep,a);
            m.ball(p+up*(h+.113f),{.064f,.084f,.064f},gold,6,4);
        }
        if(j==14)continue;
        V q=c+polar(a+tau/32)*2.61f;
        m.tube(p+up*h,q+up*h,.031f,.031f,gold,6);
        m.tube(p+up*.115f,q+up*.115f,.013f,.013f,bronze,4);
    }
    for(int k:{-1,1}){
        V p=c+V{k*1.35f,0,-2.15f};
        m.box(p+up*.18f,{.39f,.36f,.39f},cream);
        m.box(p+up*.33f,{.43f,.045f,.43f},gold);
        course(m,p+up*.36f,.16f,.083f,.19f,deep,8);
        band(m,p+up*.52f,.033f,.19f,gold,8);
        cypress(m,p+up*.54f,.76f);
    }
}

void meridian(Mesh& m,V c){
    // A triumphal arch containing a golden solar astrolabe.
    for(int side:{1,-1}){
        V b=c+X*(1.66f*side);
        m.box(b+up*.92f,{.64f,1.84f,.79f},chalk);
        m.box(b+up*.16f,{.86f,.32f,.91f},wheat);
        m.box(b+up*1.71f,{.79f,.19f,.95f},gold);
        m.box(b+up*1.88f,{.87f,.15f,1.03f},cream);
        m.box(b+up*2.11f,{.62f,.33f,.81f},cream);
        needle(m,b+up*2.21f,.9f,.33f,1,true);
        banner(m,b+up*1.66f+Z*.49f,X,.36f,1.09f);
    }
    V center=c+up*1.82f;
    float width=.335f;
    auto arc=[&](float a,float r,float depth){return center+point(X,a,r)+Z*depth;};
    for(int i=0;i<34;i++){
        float a=i*tau/68,b=(i+1)*tau/68;
        float outer=i>=16&&i<=17?2.01f:1.92f;
        for(int side:{1,-1}){
            float z=side*width;
            m.quad(arc(a,1.37f,z),arc(b,1.37f,z),arc(b,outer,z),arc(a,outer,z),
                   i==16||i==17?gold:i%2?cream:chalk);
        }
        m.quad(arc(a,1.37f,width),arc(b,1.37f,width),arc(b,1.37f,-width),arc(a,1.37f,-width),shadow);
        m.quad(arc(a,outer,width),arc(b,outer,width),arc(b,outer,-width),arc(a,outer,-width),chalk);
        m.quad(arc(a,1.5f,width+.011f),arc(b,1.5f,width+.011f),
               arc(b,1.56f,width+.011f),arc(a,1.56f,width+.011f),gold);
        V p=arc((a+b)*.5f,1.72f,width+.014f);
        V d=point(X,(a+b)*.5f,1),x=cross(d,Z);
        m.quad(p+x*.046f,p+d*.128f,p-x*.046f,p-d*.128f,i%2?teal:gold);
    }
    center=center+Z*.4f;
    disk(m,center-Z*.066f,X,up,0,.862f,night,48);
    disk(m,center-Z*.048f,X,up,.53f,.731f,deep,48);
    disk(m,center-Z*.034f,X,up,.665f,.685f,gold,48);
    disk(m,center,X,up,1.18f,1.235f,gold,56);
    disk(m,center,X,up,.81f,.858f,bronze,48);
    disk(m,center,X,up,.47f,.49f,sun,48);
    for(int j=0;j<24;j++){
        V d=point(X,j*tau/24,1),x=cross(d,Z);
        V p=center+d*.82f;
        m.tri(p-x*.056f,p+x*.056f,p+d*(j%2?.15f:.38f),j%2?bronze:gold);
        V mark=center+d*.70f;
        m.tri(mark-x*.028f,mark+x*.028f,mark-d*.138f,j%2?gold:turquoise);
        if(j%3)continue;
        V q=center+d*.255f;
        m.tri(q-x*.086f,q+x*.086f,q+d*.49f,sun);
    }
    m.emission=.93f;
    m.ball(center,{.267f,.267f,.267f},0xffedac,14,8);
    m.glow(center+Z*.36f,2.5f,0xff8c3d,.85f);
    m.glow(center+Z*.36f,1.03f,0xffce64,1);
    m.emission=0;
}

void pennants(Mesh& m,V a,V b,float sag,int count){
    auto pos=[&](float t){return mix(a,b,t)-up*(4*sag*t*(1-t));};
    float length=(a-b).len()/count;
    for(int i=0;i<count;i++){
        float u=float(i)/count,v=float(i+1)/count;
        V l=pos(u),r=pos(v);
        m.tube(l,r,.012f,.012f,bronze,3);
        V end=(l+r)*.5f-up*(length*(i%2?.90f:1.29f))+Z*(length*.26f);
        Ink col=i%4==0?gold:i%4==1?cream:i%4==2?coral:jade;
        m.tri(mix(l,r,.09f),mix(l,r,.91f),end,col);
        if(i%2==0)m.glow((l+r)*.5f,.23f,sun,.62f);
    }
}

void quarter(Mesh& m,V c,float r,float h,int seed,bool red=false){
    isle(m,c,r);
    needle(m,c,h,r*.31f,1,red);
    for(int k=0;k<5;k++){
        V d=polar(k*tau/5+seed),p=c+d*(r*.68f);
        float q=hash(seed*16+k);
        if(k==0||k==3)cypress(m,p,r*(.59f+q*.69f));
        else needle(m,p,h*(.26f+.49f*q),r*(.119f+.086f*q),0,k==1?!red:red);
    }
}
}


void city(Mesh& m){
    float saved=m.emission;
    m.emission=0;
    observatory(m);
    stairs(m,{0,-1.30f,-2.67f},{0,-.35f,-5.55f},12,1.37f);
    bridge(m,{0,-.35f,-5.55f},{0,-.35f,-8.5f},2,1.37f);
    isle(m,{0,-.35f,-8.82f},2.72f,16);
    m.box({0,-.321f,-6.83f},{.47f,.009f,2.58f},coral);
    for(int k:{-1,1})m.box({.205f*k,-.314f,-6.83f},{.018f,.006f,2.58f},sun);
    meridian(m,{0,-.35f,-7.45f});
    for(int k:{1,-1}){
        for(int j=0;j<3;j++){
            cypress(m,{k*(1.35f+.38f*j),-.35f,-8.33f-j*.48f},1.6f+.45f*hash(j+12*k));
        }
    }

    // The highest tier lies to the right. Leave the moonlit left skyline open.
    isle(m,{1.92f,1.04f,-12.61f},3.45f,16);
    needle(m,{2.13f,1.04f,-13.15f},4.86f,1.56f,2);
    needle(m,{4.28f,1.04f,-12.2f},4.65f,.5f,1);
    needle(m,{-.47f,1.04f,-12.25f},4.4f,.58f,1,true);
    needle(m,{3.59f,1.04f,-10.82f},2.42f,.67f,1,true);
    needle(m,{.564f,1.04f,-10.82f},2.62f,.67f,1);
    stairs(m,{0,-.35f,-8.12f},{1.96f,1.04f,-11.37f},16,1.52f);
    for(int i=0;i<9;i++){
        float a=i*tau/9;
        V d=polar(a);
        if(d.z>.82f)continue;
        cypress(m,V{1.92f,1.04f,-12.61f}+d*2.84f,.95f+.78f*hash(211+i));
    }

    // Cascading gardens. The east watercourse meets a line of watchtowers.
    isle(m,{-4.45f,1.03f,-6.78f},1.93f);
    needle(m,{-5.03f,1.03f,-7.29f},2.78f,.75f,1);
    needle(m,{-3.52f,1.03f,-7.3f},1.53f,.48f,1,true);
    cypress(m,{-5.25f,1.03f,-5.95f},1.54f);
    cypress(m,{-4.38f,1.03f,-5.58f},1.25f);
    stairs(m,{-1.79f,-.35f,-8.56f},{-3.76f,1.03f,-6.48f},12,.92f);
    isle(m,{5.83f,2.13f,-8.1f},2.01f);
    needle(m,{6.23f,2.13f,-8.62f},3.85f,.79f,1,true);
    needle(m,{4.92f,2.13f,-8.52f},1.79f,.45f,1);
    cypress(m,{6.48f,2.13f,-7.45f},1.35f);
    cypress(m,{6.97f,2.13f,-7.57f},1.06f);
    stairs(m,{3.44f,1.04f,-10.49f},{5.38f,2.13f,-8.08f},12,.99f);
    bridge(m,{5.99f,2.13f,-7.72f},{12.6f,2.13f,-5.1f},3,.96f,true);
    bridge(m,{-5.1f,1.03f,-6.7f},{-12.96f,1.03f,-2.48f},4,.76f,true);
    bridge(m,{-8.54f,2.76f,-10.6f},{-2.27f,2.76f,-13.2f},3,.84f,true);
    quarter(m,{-8.43f,2.76f,-10.38f},2.37f,4.19f,53);
    quarter(m,{-13.34f,1.03f,-2.25f},2.63f,4.07f,10,true);
    quarter(m,{13.13f,2.13f,-4.78f},2.8f,3.83f,12);
    isle(m,{-2.52f,2.76f,-13.12f},1.29f);
    needle(m,{-2.17f,2.76f,-13.31f},1.79f,.32f,1);

    // The lower ring of districts is visible between the piers.
    bridge(m,{-7.83f,-1.68f,-3.09f},{-2.06f,-1.68f,-9.5f},4,1.05f);
    bridge(m,{2.09f,-1.37f,-8.56f},{7.03f,-1.37f,-2.94f},3,1.04f);
    quarter(m,{-7.73f,-1.68f,-3.05f},1.88f,2.65f,3);
    quarter(m,{7.41f,-1.37f,-2.62f},2.12f,3.14f,4);
    bridge(m,{-8.01f,-1.68f,-2.55f},{-8.86f,-1.68f,6.15f},4,.88f);
    bridge(m,{7.6f,-1.37f,-2.04f},{8.1f,-1.37f,9.2f},5,.97f,true);
    for(int k:{1,-1}){
        V p={k*3.83f,-1.87f,-2.31f};
        isle(m,p,.9f,8);
        cypress(m,p,.93f);
        cypress(m,p+X*.31f,.72f);
        cypress(m,p-X*.38f,1.34f);
    }
    // A second, quieter skyline rewards turning around.
    quarter(m,{-8.15f,.30f,4.58f},2.27f,3.57f,16,true);
    quarter(m,{11.26f,1.30f,1.66f},2.1f,5.33f,15);
    quarter(m,{8.23f,-.79f,9.84f},2.7f,4.33f,14,true);
    quarter(m,{3.35f,.65f,9.44f},2.26f,3.33f,38);
    bridge(m,{-7.71f,.30f,5.2f},{-3.1f,.3f,8.8f},3,.8f,true);
    bridge(m,{-3.1f,.3f,8.8f},{3.03f,.3f,9.6f},3,.8f);
    stairs(m,{-3.15f,.30f,9.98f},{-6.52f,2.21f,14.14f},20,1.5f);
    quarter(m,{-6.76f,2.21f,14.2f},2.72f,5.36f,37);
    quarter(m,{-3.02f,.3f,9.18f},1.87f,2.9f,33,true);
    bridge(m,{10.91f,1.3f,1.65f},{12.92f,1.3f,-4.4f},3,.83f,true);
    for(auto f:cascades)cascade(m,f);

    // A discontinuous ring of distant spires breaks up the horizon.
    for(int j=0;j<22;j++){
        float a=j*tau/22;
        V p=polar(a)*(16.5f+hash(j+15)*2.1f)+up*(-2.56f+hash(j+34)*3.69f);
        float r=1.03f+.55f*hash(j+727);
        isle(m,p,r,8);
        needle(m,p,r*(1.36f+2.66f*hash(j+38)),.37f*r,0,j%5==0);
    }
    pennants(m,{-4.9f,2.83f,-6.84f},{-1.8f,1.51f,-7.15f},.91f,12);
    pennants(m,{1.8f,1.51f,-7.15f},{6.11f,4.16f,-8.02f},1.39f,14);
    pennants(m,{-3.02f,2.39f,9.18f},{3.35f,2.92f,9.44f},1.22f,16);
    for(int i:{-1,1}){
        V p={i*2.2f,-.31f,-7.44f};
        m.tube(p,p-X*(i*.44f)-Z*.35f,.046f,.046f,gold,5);
        banner(m,p,X,.49f,1.79f);
        V q={i*2.69f,-.958f,0};
        m.tube(q,q-X*(i*.13f),.038f,.038f,bronze,5);
        banner(m,q,Z*float(i),.46f,1.19f);
    }
    m.emission=saved;
}


namespace {
void vessel(Mesh& m,V c,float yaw,float size,Ink hue){
    V x=polar(yaw+tau*.25f),z=polar(yaw);
    auto p=[&](float a,float y,float d){return c+(x*a+up*y+z*d)*size;};
    // A golden gondola with a sail cut like a swallowtail.
    for(int i=0;i<8;i++){
        float u=i*.25f-1,v=u+.25f;
        auto deck=[&](float a,int side){return p(a,.22f*a*a,side*.23f*(1-a*a));};
        auto keel=[&](float a){return p(a*.87f,.35f*a*a-.24f,0);};
        for(int s:{-1,1}){
            m.quad(deck(u,s),deck(v,s),keel(v),keel(u),i%2?bronze:gold);
            m.quad(deck(u,s),deck(v,s),deck(v,s)+up*(.037f*size),deck(u,s)+up*(.037f*size),sun);
        }
        m.quad(deck(u,1),deck(v,1),deck(v,-1),deck(u,-1),wheat);
        auto sail=[&](float t,float k){
            float y=t*.5f+.5f;
            float wave=.19f*sinf(y*tau*.5f);
            return p((1-y)*(.55f-k*1.18f)-.12f*y,.17f+1.4f*y+.12f*k,wave*sinf(k*tau*.5f));
        };
        for(int k=0;k<4;k++){
            float a=.25f*k,b=a+.25f;
            m.quad(sail(u,a),sail(v,a),sail(v,b),sail(u,b),k==2?cream:hue);
        }
    }
    m.tube(p(.05f,0,0),p(-.12f,1.77f,0),size*.034f,size*.014f,gold,5);
    m.tri(p(-.12f,1.77f,0),p(-.1f,1.59f,0),p(-.78f,1.86f,.07f),coral);
    m.glow(c-up*(size*.21f),size*.7f,0xff9d4b,.86f);
}
}
void cityLife(Mesh& m,float t){
    float saved=m.emission;
    m.emission=.14f;
    float a=t*.097f-.79f;
    vessel(m,{6.24f*sinf(a),2.35f+.44f*cosf(3*a),-4.41f*cosf(a)},-a,.55f,coral);
    a=2.37f-t*.036f;
    vessel(m,{10.f*sinf(a),6.85f+.21f*sinf(t*.6f),-10.f*cosf(a)},tau*.5f-a,.86f,teal);
    // Each group of swifts keeps its own rhythm. The flocks pass across the
    // moon, then drop down over the western gardens and behind the viewer.
    for(int i=0;i<24;i++){
        float q=.16f*t-.86f+i/8*tau/3+.042f*(i%8);
        float r=6.51f+1.5f*hash(i+214);
        V c={r*sinf(q),3.24f+1.16f*sinf(q*2+1.46f)+.73f*hash(i+4),-r*cosf(q)};
        float s=.116f+.087f*hash(i+14),phase=t*(6.2f+hash(i+142)*.7f)+i;
        V forward={s*cosf(q),0,s*sinf(q)},lateral=cross(up,forward);
        for(int k:{1,-1}){
            V shoulder=c+lateral*(k*.46f)+up*(s*(.28f+.24f*sinf(phase)));
            V wing=c+lateral*(k*.95f)+up*(s*(.2f+.71f*sinf(phase-.8f)))-forward*.32f;
            m.tri(c-forward*.23f,c+forward*.41f,shoulder,deep);
            m.tri(shoulder,wing,c-forward*.23f,night);
        }
    }
    m.emission=.74f;
    for(auto f:cascades){
        V n=cross(f.x,up);
        for(int i=0;i<34;i++){
            float u=hash(i+772)-.5f;
            float v=hash(i+44)+t*(.43f+.13f*hash(i+754));
            v-=floorf(v);
            V a=curtain(f,u,.02f+.81f*v*v)+n*.022f;
            V b=curtain(f,u,.02f+.81f*(v+.038f)*(v+.038f))+n*.022f;
            m.tri(a-f.x*.011f,a+f.x*.011f,b,spray);
            if(i%2==0)m.glow(a+n*.041f,.083f,spray,.82f);
        }
    }
    m.emission=saved;
}
