#include "geometry.h"
namespace {
constexpr unsigned cream=0xfff1d5, milk=0xfffbeb,coral=0xc9533a,
     teal=0x257875,jade=0x114950,bronze=0x9d592e,gold=0xf5b94d,shadow=0xc3cdd1;
constexpr V X{1,0,0},Z{0,0,1};
void curve(Mesh& m,V c,V x,V y,float w,float r,unsigned col,int n){
    V last=c+x*w;
    for(int i=1;i<=n;i++){
        float a=i*tau*.5f/n;
        V p=c+(x*cosf(a)+y*sinf(a))*w;
        m.tube(last,p,r,r,col,4);last=p;
    }
}
void arch(Mesh& m,V centre,V axis,V front,float inner,float outer,float depth,unsigned color,int n){
    auto point=[&](int j){return axis*cosf(tau*.5f*j/n)+up*sinf(tau*.5f*j/n);};
    for(int j=0;j<n;j++){
        V d=point(j),e=point(j+1);
        V a=centre+d*inner,b=centre+e*inner,c=centre+d*outer,f=centre+e*outer;
        V z=front*(depth*.5f);
        m.quad(a+z,b+z,f+z,c+z,j==n/2?cream:color);
        m.quad(a-z,b-z,f-z,c-z,color);
        m.quad(a-z,b-z,b+z,a+z,shadow);
        m.quad(c-z,f-z,f+z,c+z,color);
    }
}
void beacon(Mesh& m,V p,float k){
    m.tube(p,p+up*k*.39f,.21f*k,.11f*k,jade,8);
    m.tube(p+up*k*.36f,p+up*k*.42f,.16f*k,.16f*k,gold,8);
    p=p+up*(k*.66f);
    m.tube(p-up*k*.25f,p,.011f,.12f*k,bronze,6);
    m.emission=.8f;
    m.tube(p,p+up*k*.26f,.12f*k,0,0xffd681,6);
    m.glow(p,k*.95f,0xffb244,.62f);m.emission=0;
}
void spire(Mesh& m,V p,float r,float h,bool ornate){
    m.box(p-up*(h*.5f),{r*1.24f,h,r*1.24f},cream);
    m.tube(p-up*.28f*r,p,r,r,teal,8);
    m.tube(p,p+up*.09f*r,r,r,gold,8);
    // Hemispherical turquoise roof on a narrow drum.
    for(int j=0;j<12;j++){
        auto dome=[&](int line,int step){
            float a=tau*line/12,b=tau*step/20;
            return p+up*((.09f+1.22f*sinf(b))*r)+V{cosf(a),0,sinf(a)}*(r*.85f*cosf(b));
        };
        for(int k=0;k<5;k++)m.quad(dome(j,k),dome(j+1,k),dome(j+1,k+1),dome(j,k+1),teal);
    }
    if(ornate){
        for(int row=0;row<3;row++){
            V ledge=p-up*((.43f+row*1.42f)*r);
            m.box(ledge,{r*1.32f,r*.091f,r*1.32f},row==0?gold:teal);
            for(int f=0;f<4;f++){
                V normal{cosf(f*tau/4),0,sinf(f*tau/4)},axis=cross(normal,up);
                for(int w:{-1,0,1}){
                    V a=ledge+normal*(.624f*r)+axis*(w*.35f*r)-up*(.53f*r);
                    V x=axis*(.091f*r),y=up*(.32f*r);
                    m.quad(a-x,a+x,a+x-y,a-x-y,jade);
                    m.tri(a-x,a+x,a+y*.55f,teal);
                    m.quad(a-x-y,a+x-y,a+x-y*1.18f,a-x-y*1.18f,gold);
                }
            }
        }
    }
    m.tube(p+up*1.2f*r,p+up*1.95f*r,r*.11f,.008f,gold,6);
    if(ornate)for(int i=0;i<8;i++){
        V d={r*cosf(i*tau/8),0,r*sinf(i*tau/8)};
        V old=p+d*.87f;
        for(int j=1;j<=5;j++){
            float a=j*tau/20;
            V w=p+d*(.87f*cosf(a))+up*(r*(.1f+1.22f*sinf(a)));
            m.tube(old,w,.019f,.019f,gold,3);old=w;
        }
    }
}
}
void doorMask(Mesh& m){
    V c{0,1.37f,-5.08f};
    const V dx=X*1.245f;
    m.quad(c-dx,c+dx,c+dx-up*1.591f,c-dx-up*1.591f,0);
    for(int j=0;j<36;j++){
        float a=j*tau/72,b=(j+1)*tau/72;
        m.tri(c,c+dx*cosf(a)+up*(1.245f*sinf(a)),c+dx*cosf(b)+up*(1.245f*sinf(b)),0);
    }
}
void hall(Mesh& m,bool detailed){
    const V c{0,1.37f,-5.28f};
    m.box({0,-1.64f,.32f},{4.6f,.58f,4.18f},cream);
    m.box({0,-1.925f,.32f},{4.63f,.046f,4.23f},teal);
    m.box({0,-.53f,-5.12f},{4.9f,.6f,1.3f},milk);
    m.box({0,-.85f,-5.12f},{4.97f,.053f,1.36f},gold);
    m.box({0,-1.34f,-.37f},{1.42f,.023f,2.78f},coral);
    for(int j=0;j<8;j++){
        float y=-1.35f+.14f*(j+1),z=-1.91f-.345f*j;
        m.box({0,y-.24f,z},{3.64f,.48f,.35f},j%2?cream:milk);
        m.box({0,y-.006f,z},{1.42f,.034f,.358f},coral);
        m.box({0,y-.070f,z+.18f},{1.42f,.14f,.013f},0xa63122);
        m.box({0,y-.013f,z+.186f},{3.65f,.023f,.033f},gold);
        for(float side:{-1.f,1.f}){
            m.box({side*.614f,y+.013f,z},{.018f,.006f,.352f},gold);
            m.box({side*1.69f,y-.052f,z},{.34f,.27f,.35f},cream);
        }
    }
    for(float side:{-1.f,1.f}){
        float x=side*1.53f;
        m.box({x,.57f,-5.28f},{.58f,1.60f,.55f},cream);
        m.box({x,.575f,-4.99f},{.25f,1.59f,.035f},teal);
        m.box({side*1.277f,.575f,-4.987f},{.043f,1.59f,.06f},gold);
        m.box({x,1.36f,-5.22f},{.70f,.113f,.68f},gold);
        m.box({x,-.143f,-5.22f},{.69f,.18f,.68f},teal);
        m.box({side*.617f,-1.323f,-.37f},{.018f,.008f,2.77f},gold);
        if(!detailed)continue;
        for(int i=0;i<3;i++){
            V p={side*1.68f,-1.16f+i*.42f,-1.91f-i*1.035f};
            beacon(m,p,.62f);
        }
        for(int j=0;j<3;j++){
            float z=2.15f-j*1.84f;
            V col={side*2.11f,0,z};
            m.box(col+up*.54f,{.41f,3.78f,.42f},milk);
            for(float y:{-1.22f,-1.04f,2.12f,2.36f})
                m.box(col+up*y,{.49f,.09f,.5f},y>2.2f||y<-1.1f?teal:gold);
            if(j<2)arch(m,col+up*2.42f-Z*.92f,Z,X,.714f,1.05f,.42f,cream,16);
        }
        m.box({side*2.11f,3.52f,.27f},{.6f,.14f,4.3f},gold);
        m.box({side*2.11f,3.81f,.27f},{.58f,.44f,4.3f},milk);
        m.box({side*2.11f,-1.08f,.3f},{.22f,.54f,3.8f},shadow);
        m.box({side*2.11f,-.78f,.3f},{.28f,.065f,3.8f},gold);
        for(float z:{2.1f,-1.32f})beacon(m,{side*1.8f,-1.35f,z},1.42f);
        // Hanging standards and their folded, swallowtail ends.
        for(float z:{-1.48f,1.96f}){
            V p={side*1.826f,1.99f,z};
            m.tube(p-X*.39f,p+X*.39f,.021f,.021f,gold);
            for(int j=0;j<12;j++){
                auto fabric=[&](int k){return p+V{(k-6)*.05f,0,.026f*cosf(k*1.4f)};};
                auto hem=[&](int k){return fabric(k)-up*(1.66f+std::abs(k-6)*.038f);};
                m.quad(fabric(j),fabric(j+1),hem(j+1),hem(j),j==1||j==10?gold:coral);
            }
            p=p-up*1.1f+Z*.038f;
            m.quad(p-X*.116f,p+up*.24f,p+X*.116f,p-up*.24f,gold);
            m.quad(p-X*.061f+Z*.002f,p+up*.14f+Z*.002f,p+X*.061f+Z*.002f,p-up*.14f+Z*.002f,teal);
        }
    }
    arch(m,c,X,Z,1.24f,1.82f,.55f,cream,36);
    arch(m,c+Z*.292f,X,Z,1.32f,1.58f,.052f,teal,36);
    curve(m,c+Z*.321f,X,up,1.277f,.026f,gold,36);
    curve(m,c+Z*.323f,X,up,1.64f,.029f,gold,36);
    for(int j=0;j<17;j++){
        float a=(1+j)*tau/36;
        V v=X*cosf(a)+up*sinf(a),d=X*sinf(a)-up*cosf(a);
        V p=c+Z*.324f+v*1.45f;
        m.quad(p-v*.108f,p+d*.037f,p+v*.108f,p-d*.037f,j%2?gold:milk);
    }
    m.tube(c+up*1.77f,c+up*2.39f,.18f,0,gold);
    if(detailed){
        for(float r:{.73f,.82f,1.16f,1.24f}){
            curve(m,{0,-1.316f,.01f},X,Z,r,.009f,r>1?teal:gold,48);
            curve(m,{0,-1.316f,.01f},X,Z*-1,r,.009f,r>1?teal:gold,48);
        }
        m.box({0,-.221f,-5.13f},{1.42f,.027f,1.1f},coral);
    }
}

void backdrop(Mesh& m){
    for(int i=0;i<36;i++){
        float a=tau*i/36;
        float r=11.f+17*hash(12+i);
        V d={sinf(a),0,-cosf(a)};
        float y=-4+9*hash(i+169);
        if(d.z<-.78f)y-=4.f;
        V p=d*r+up*y;
        spire(m,p,.7f+1.4f*hash(i+85),10.f+hash(661+i)*14,i%4==0);
        if(i%3==0){
            for(int j=0;j<16;j++)m.box(p+V{0,-.35f*j,1.5f+.46f*j},{1.38f,.41f,.52f},milk);
        }
    }
    for(float sign:{1.f,-1.f}){
        // A suspended, reversing flight of stairs, set off the central axis.
        V p{sign*8.f,-4.56f,-7.6f};
        for(int leg=0;leg<3;leg++){
            V d=leg==0?X*(-sign):leg==1?Z*-1:X*sign;
            for(int j=0;j<19;j++){
                V delta=leg==1?V{1.22f,.56f,.32f}:V{.32f,.56f,1.22f};
                m.box(p,delta,cream);
                if(j%6==0)beacon(m,p+V{0,.28f,0},.49f);
                p=p+d*.318f+up*.164f;
            }
            m.box(p-up*.05f,{1.24f,.44f,1.24f},milk);
        }
        spire(m,{sign*4.55f,1.15f,-3.35f},.54f,6,true);
        spire(m,{sign*6.65f,3.82f,-8.81f},1.07f,13.f,true);
    }
    for(int j=0;j<15;j++){
        V p={-19.25f+2.75f*j,-1.87f,-17.65f};
        arch(m,p,X,Z,1.17f,1.39f,1.36f,cream,14);
        m.box(p-X*1.375f-up*4.2f,{.47f,8.5f,1.2f},milk);
        m.box(p+up*1.51f,{2.75f,.34f,1.39f},teal);
    }
}
