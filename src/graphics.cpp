#include "symbols.h"
#include "shaders.h"
#include "sky.h"
#include <cstddef>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <stdexcept>
#include <string>
#include "caption.h"

namespace {
Caption caption;
GLuint link(const char* vs,const char* fs){
    GLuint program=glCreateProgram();
    for(GLenum stage:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}){
        GLuint shader=glCreateShader(stage);
        glShaderSource(shader,1,stage==GL_VERTEX_SHADER?&vs:&fs,nullptr);
        glCompileShader(shader);
        GLint ok=0;
        glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char msg[2048]{};
            glGetShaderInfoLog(shader,sizeof(msg),nullptr,msg);
            __android_log_print(ANDROID_LOG_ERROR,"InfiniteGallery","Shader %s",msg);
            throw std::runtime_error("shader failed");
        }
        glAttachShader(program,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    GLint ok=0;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){
        char msg[2048]{};
        glGetProgramInfoLog(program,sizeof(msg),nullptr,msg);
        __android_log_print(ANDROID_LOG_ERROR,"InfiniteGallery","Link %s",msg);
        throw std::runtime_error("link failed");
    }
    return program;
}
float noise(float x,float y,int n){
    x*=n;y*=n;
    int i=int(floorf(x)),j=int(floorf(y));
    auto get=[&](int a,int b){return hash(((i+a)&(n-1))+((j+b)&(n-1))*97+913);};
    float a=ease(x-i),b=ease(y-j);
    return (get(0,0)*(1-a)+get(1,0)*a)*(1-b)+(get(0,1)*(1-a)+get(1,1)*a)*b;
}
GLuint caustics(){
    constexpr int res=256;
    std::vector<unsigned char> map(res*res*4);
    for(int y=0;y<res;++y)for(int x=0;x<res;++x){
        int i=4*(y*res+x);
        float u=float(x)/res,v=float(y)/res;
        float q=8*(u+.078f*noise(u,v,8)),p=8*(v+.071f*noise(v,u,8));
        float min1=99,min2=99;
        for(int j=-1;j<=1;++j)for(int k=-1;k<=1;++k){
            int a=int(q)+k,b=int(p)+j;
            unsigned id=(a&7)+((b&7)<<3);
            float dx=a+.15f+.7f*hash(id+27)-q,dy=b+.15f+.7f*hash(id+126)-p;
            float d=dx*dx+dy*dy;
            if(d<min1){min2=min1;min1=d;}else if(d<min2)min2=d;
        }
        float diff=sqrtf(min2)-sqrtf(min1);
        map[i]=uint8_t(255*expf(-diff*14));
        map[i+1]=uint8_t(255*(.61f*noise(u,v,16)+.27f*noise(u,v,32)+.12f*noise(v,u,64)));
        std::swap(map[i],map[i+1]);
        map[i+2]=hash(i+437)>.994f?uint8_t(112+143*hash(i+413)):0;
        map[i+3]=255;
    }
    GLuint name=0;
    glGenTextures(1,&name);
    glBindTexture(GL_TEXTURE_2D,name);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,res,res,0,GL_RGBA,GL_UNSIGNED_BYTE,map.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return name;
}
struct Stream:Mesh{
    GLuint vao[2]{},buffer[2]{};
    void init(){
        glGenVertexArrays(2,vao);glGenBuffers(2,buffer);
        for(int i=0;i<2;++i){
            glBindVertexArray(vao[i]);glBindBuffer(GL_ARRAY_BUFFER,buffer[i]);
            GLsizei n=i?sizeof(Glow):sizeof(Vertex);
            auto attr=[&](int id,int count,GLenum type,bool norm,int off){
                glEnableVertexAttribArray(id);
                glVertexAttribPointer(id,count,type,norm,n,reinterpret_cast<const void*>(uintptr_t(off)));
            };
            attr(0,3,GL_FLOAT,false,0);
            if(i){
                attr(1,1,GL_FLOAT,false,offsetof(Glow,size));
                attr(2,4,GL_UNSIGNED_BYTE,true,offsetof(Glow,color));
                attr(3,1,GL_FLOAT,false,offsetof(Glow,opacity));
            }else{
                attr(1,4,GL_UNSIGNED_BYTE,true,offsetof(Vertex,color));
                attr(2,4,GL_BYTE,true,offsetof(Vertex,nx));
            }
        }
        glBindVertexArray(0);
    }
    void upload(GLenum usage=GL_STREAM_DRAW){
        if(!data.empty()){
            glBindBuffer(GL_ARRAY_BUFFER,buffer[0]);
            glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*data.size(),data.data(),usage);
        }
        if(!lights.empty()){
            glBindBuffer(GL_ARRAY_BUFFER,buffer[1]);
            glBufferData(GL_ARRAY_BUFFER,sizeof(Glow)*lights.size(),lights.data(),usage);
        }
    }
    void draw(bool points=false){
        GLsizei n=GLsizei(points?lights.size():data.size());
        if(!n)return;
        glBindVertexArray(vao[points]);
        glDrawArrays(points?GL_POINTS:GL_TRIANGLES,0,n);
    }
    void drop(){
        reset();glDeleteBuffers(2,buffer);glDeleteVertexArrays(2,vao);
    }
};

Stream courtyard,repeat,remote,frame,metropolis,life,copy,art,cube;
GLuint solid,sky,glow,texture,wash;
struct View {
    const Scene& s;
    const float* vp;
    V eye;
    float scale,dusk;
    void use(GLuint program,V offset={},float zoom=1,int kind=0)const{
        glUseProgram(program);
        auto loc=[&](const char* n){return glGetUniformLocation(program,n);};
        auto vec=[&](const char* n,V v){glUniform3f(loc(n),v.x,v.y,v.z);};
        glUniformMatrix4fv(loc("vp"),1,GL_FALSE,vp);
        vec("right",s.room.right);vec("forward",s.room.fwd);vec("origin",s.room.point(offset));
        vec("eye",eye);
        glUniform1f(loc("dusk"),dusk);glUniform1f(loc("time"),s.time);
        glUniform1f(loc("scale"),scale);glUniform1f(loc("zoom"),zoom);
        glUniform1i(loc("kind"),kind);
        if(program==sky){
            vec("lunar",s.stage==5?V{-.35f,.48f,-1}:moonDir);
            glUniform1f(loc("moon"),s.stage==3||s.stage==4?0.f:1.f);
        }
    }
    void background()const{
        glDisable(GL_DEPTH_TEST);
        use(sky);cube.draw();
        glEnable(GL_DEPTH_TEST);
    }
    void paint(Stream& m,V o={},float zoom=1,int kind=0)const{
        use(solid,o,zoom,kind);m.draw();
        if(!m.lights.empty()){
            glEnable(GL_BLEND);glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ZERO,GL_ONE);
            glDepthMask(GL_FALSE);
            use(glow,o,zoom,kind);m.draw(true);glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }
};
}
void initGraphics(){
    solid=link(solidVS,solidFS);sky=link(skyVS,skyFS);glow=link(glowVS,glowFS);
    wash=link(washVS,washFS);
    texture=caustics();
    cube.box({},{2,2,2},0);
    hall(courtyard,true);hall(repeat,false);
    city(metropolis);backdrop(remote);doorMask(frame);
    for(auto* m:{&courtyard,&repeat,&remote,&metropolis,&frame,&cube}){
        m->init();m->upload(GL_STATIC_DRAW);
    }
    for(auto* m:{&life,&copy,&art})m->init();
    caption.init(link(lineVS,lineFS));
}
void prepare(const Scene& s){
    art.reset();details(art,s);art.upload();
    if(s.stage==4 || s.stage==5){life.reset();cityLife(life,s.time);life.upload();}
    if(s.stage!=5){copy.reset();figure(copy,s);copy.upload();}
}
void render(const Scene& s,const float* vp,V eye){
    GLint rect[4];glGetIntegerv(GL_VIEWPORT,rect);
    const View e{s,vp,eye,.65f*rect[3],s.stage==6?1.f:s.stage==1?.63f:s.stage==2?.19f:0.f};
    glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_STENCIL_TEST);
    glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);glStencilMask(255);
    glClearColor(.94f,.76f,.58f,1);glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
    e.background();
    if(s.stage==5){
        e.paint(metropolis,{},1,1);e.paint(life,{},1,1);
    }else{
        e.paint(remote,{},1,1);
        e.paint(courtyard);
        // The stairs rise 1.12m, yet the next threshold contains this same
        // landing, including the wearer's local head and hand displacements.
        // Recompute the aperture and occlusion independently for both eyes.
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);
        glStencilFunc(GL_ALWAYS,1,255);
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        e.use(solid);frame.draw();
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glStencilMask(0);
        glStencilFunc(GL_EQUAL,1,255);glClear(GL_DEPTH_BUFFER_BIT);
        e.background();
        bool deep=s.stage>=2&&s.stage<=4;
        for(int j=1;j<=(deep?11:2);++j){
            V delta=V{0,1.12f,-7.64f}*float(j);
            e.paint(j==1?courtyard:repeat,delta);
            if((j==1 || j==2)&&s.stage!=6)e.paint(copy,delta);
        }
        glDisable(GL_STENCIL_TEST);glStencilMask(255);
        if(s.stage==4){
            V o{0,-.026f,-.91f};float k=.0154f*ease(s.age/1.55f);
            if(k>.00001f){
                e.paint(metropolis,o,k,1);e.paint(life,o,k,1);
            }
        }
    }
    e.paint(art,{},1,1);
    drawHands(s,vp,eye);
    glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    caption.draw(s,vp);
    if(s.transition>0){
        glDisable(GL_DEPTH_TEST);
        glUseProgram(wash);glBindVertexArray(0);
        glUniform1f(glGetUniformLocation(wash,"fade"),s.veil());
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    glDisable(GL_BLEND);
    glBindVertexArray(0);glUseProgram(0);
}
void shutdownGraphics(){
    for(auto* m:{&courtyard,&repeat,&remote,&metropolis,&frame,&cube,&life,&copy,&art})m->drop();
    caption.drop();
    for(auto p:{solid,sky,glow,wash})glDeleteProgram(p);
    glDeleteTextures(1,&texture);
}

