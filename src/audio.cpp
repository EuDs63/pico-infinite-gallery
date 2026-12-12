#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#include <android/log.h>
#endif

namespace {
constexpr int rate=48000;
constexpr float circle=6.283185307179586f;
constexpr float A=220.f,B=246.94165f,Cs=277.18263f,D=293.66477f;
constexpr float E=329.62756f,Fs=369.99442f,Gs=415.30470f;
static_assert(std::atomic<uint32_t>::is_always_lock_free,"32-bit control words required");

// The latest tracking pose is replaceable. A brief strike has to survive until
// the sound thread wakes up, together with its exact direction at that instant.
struct Trigger {int event; float pan;};
struct Mailbox {
    std::atomic<uint32_t> pose{0x800u<<4},head{0},tail{0};
    Trigger queue[32]{};
    void push(Trigger v){
        uint32_t h=head.load(std::memory_order_relaxed);
        if(h-tail.load(std::memory_order_acquire)>=32)return;
        queue[h%32]=v;
        head.store(h+1,std::memory_order_release);
    }
    bool next(Trigger& v){
        uint32_t t=tail.load(std::memory_order_relaxed);
        if(t==head.load(std::memory_order_acquire))return false;
        v=queue[t%32];
        tail.store(t+1,std::memory_order_release);
        return true;
    }
} mail;

struct SineTable {
    float values[2049];
    SineTable(){
        for(int i=0;i<2048;i++)values[i]=sinf(i*(circle/2048.f));
        values[2048]=0;
    }
    float operator()(uint32_t p)const{
        unsigned i=p>>21;
        float a=float(p&0x1fffffu)*(1.f/2097152);
        return values[i]+a*(values[i+1]-values[i]);
    }
};
const SineTable sine;
constexpr uint32_t stepFor(float hz){return uint32_t(hz*(4294967296.f/rate)+.5f);}
struct Osc {
    uint32_t phase=0;
    float tick(float hz){phase+=stepFor(hz);return sine(phase);}
};

struct Wind {
    uint32_t seed;
    float mid=0,low=0,air=0;
    float blow(float openness){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        float n=float(seed>>8)*(1.f/8388608)-1;
        air+=(n-air)*(.077f+.024f*openness);
        mid+=(air-mid)*.033f;
        low+=(mid-low)*.011f;
        return mid-low+.12f*(air-mid);
    }
};

// Three strings slightly out of tune, or an inharmonic bell. The bright
// partials decay before the sustained string. There is no sample loading.
struct Voice {
    uint32_t pos[5]{},step[5]{};
    float volume=0,decay=1,soft=0,sharp=0,attack=0,hammer=0;
    float left=0,right=0;
    int delay=0;
    bool glass=false;
    void start(float hz,float gain,float pan,float seconds,int ms,bool crystal){
        glass=crystal;volume=gain;delay=ms*48;
        left=sqrtf(1-pan*.83f);right=sqrtf(1+pan*.83f);
        decay=expf(-1.f/(seconds*rate));
        soft=sharp=1;attack=0;hammer=glass?.0048f:.009f;
        step[0]=stepFor(hz);
        step[1]=stepFor(hz*(glass?1.004f:1.00137f));
        step[2]=stepFor(hz*(glass?2.764f:2.00083f));
        step[3]=stepFor(hz*(glass?4.151f:3.0037f));
        step[4]=stepFor(hz*(glass?5.413f:4.0106f));
        for(auto& p:pos)p=0;
    }
    void mix(float& l,float& r){
        if(volume<.000032f)return;
        if(delay>0){--delay;return;}
        for(int i=0;i<5;i++)pos[i]+=step[i];
        attack+=(1-attack)*hammer;
        sharp*=.99956f;soft*=glass?.999971f:.999921f;
        float treble=soft*(.32f*sine(pos[2])+.145f*sine(pos[3]))+.113f*sharp*sine(pos[4]);
        float s=attack*volume*(.68f*sine(pos[0])+.32f*sine(pos[1])+treble);
        l+=s*left;r+=s*right;
        volume*=decay;
    }
};

template<int N> struct Reflection {
    int p=0;
    float buf[N]{},out=0;
    void write(float x){
        out+=(buf[p]-out)*.39f;buf[p]=x;
        if(++p==N)p=0;
    }
};
// Damped orthogonal feedback between four walls rather than four equally
// spaced echoes. Every return can arrive from several new directions.
struct Hall {
    Reflection<1693> a;
    Reflection<2111> b;
    Reflection<2819> c;
    Reflection<3251> d;
    void mix(float& l,float& r,float depth){
        float x=a.out+b.out,y=a.out-b.out,z=c.out+d.out,w=c.out-d.out;
        float f=.393f+.031f*depth;
        a.write(l*.21f+f*(x+z));
        b.write(r*.21f+f*(y+w));
        c.write(l*.14f+f*(x-z));
        d.write(-r*.14f+f*(y-w));
        l+=.56f*(y+z);
        r+=.56f*(x-w);
    }
};

struct GallerySound {
    Voice keys[32]{};
    Wind left{9429},right{2328451};
    Osc swell,cloud,tailwind,bass,fifth,bright,sunset,night,moon,guide,doubleGuide;
    Hall hall;
    int timer=rate/3;
    unsigned note=0;
    float lane[7]{},gaze=0,balance=0,fade=0;

    void play(float hz,float v,float pan,float sec,int delay=0,bool glass=false){
        Voice* pick=keys;
        for(auto& k:keys)if(k.volume<pick->volume)pick=&k;
        if(pick->volume>.00079f)return;
        pick->start(hz,v,std::clamp(pan,-1.f,1.f),sec,delay,glass);
    }
    void cue(int event,float pan){
        // The steps and the distant corridor use the same intervals, played
        // at different speeds. The moon answers them two octaves higher.
        switch(event){
        case 1:
            play(A,.090f,pan,.64f);play(Cs,.064f,pan,.56f,148);
            play(E,.068f,pan,.71f,303);play(A*2,.046f,pan,.74f,470,true);break;
        case 2:
            play(A*.5f,.098f,pan,1.16f);play(E,.072f,pan,.79f,102);
            play(Cs*2,.055f,-pan,.93f,333,true);play(E*2,.042f,pan,1.05f,690,true);
            play(A*4,.029f,-pan,1.17f,1163,true);break;
        case 3:
            play(E*2,.074f,pan,.62f,0,true);play(B*4,.036f,pan,.71f,94,true);
            play(Fs*2,.041f,pan,1.12f,226,true);break;
        case 4:
            play(D*.5f,.105f,pan,1.09f);play(A,.075f,pan,1.07f,31);
            play(Cs*2,.053f,pan,.76f,147,true);play(Fs,.060f,-pan,.92f,286);break;
        case 5:{
            constexpr float chime[]={D,E,Fs,A*2,B*2,Cs*2,E*2,Fs*2,A*4,B*4};
            for(int i=0;i<10;i++)
                play(chime[i],.072f-i*.0047f,i%2?-.57f:.57f,.88f,i*74,i>3);
            break;
        }
        case 6:
            play(A,.088f,pan,1.31f);play(E*2,.056f,pan,1.22f,79,true);
            play(Cs*2,.062f,-pan,1.32f,278,true);play(A*2,.055f,pan,1.22f,592);
            play(D*.5f,.079f,0,1.85f,905);break;
        case 7:
            play(B,.071f,pan,.76f);play(E*.5f,.068f,-pan,.81f,166);
            play(A*.5f,.079f,0,1.01f,469);break;
        }
    }
    void phrase(int stage){
        // Sparse 6/8 miniature, four groups of six eighths. Passing through a
        // door changes voicing and tempo but leaves the pulse intact.
        constexpr float fig[24]={
            A*.5f,0,E,0,Cs*2,B*2, Fs*.5f,0,0,A*2,0,0,
            D*.5f,0,A,0,E*2,0, E*.5f,0,B,0,Gs,0
        };
        unsigned k=note%24;
        bool city=stage==5,dusk=stage==6;
        float f=fig[k];
        if(f>0){
            if(dusk && k==22)f=Fs;
            float dir=(k%6==0)?-.16f:.22f*sinf(float(note%127)*1.76f);
            play(f,(k%6==0?.058f:.044f)*(dusk?.85f:1.f),dir,dusk?1.42f:.93f);
            if(k%6==0)play(f*1.5f,.028f,.17f,.85f,46);
        }
        if(city && k%3==1){
            constexpr float glints[]={E,Fs,Cs,E,Fs,A,B,E};
            play(glints[k/3]*2.f+.16f,.029f,k%2?.6f:-.6f,.8f,72,true);
        }
        if((k==10 || k==21) && stage>=2)play((k==10?B:Cs)*4,.018f,.6f,.92f,21,true);
        note++;
        timer=city?16128:dusk?24000:19584;
    }

    void render(float* dst,int count){
        uint32_t pose=mail.pose.load(std::memory_order_relaxed);
        int stage=int(pose&15);
        float side=(int((pose>>4)&4095)-2048)/2047.f;
        float reach=(pose>>16)/65535.f;
        Trigger e;
        for(int j=0;j<32 && mail.next(e);j++)cue(e.event,e.pan);
        while(count-->0){
            if(--timer<=0)phrase(stage);
            for(int i=0;i<7;i++)lane[i]+=(float(i==stage)-lane[i])*.000113f;
            gaze+=(reach-gaze)*.00079f;
            balance+=(side-balance)*.00109f;
            float sky=swell.tick(.091f),air=cloud.tick(.147f),slow=tailwind.tick(.046f);
            float depth=lane[2]+.75f*lane[3]+.27f*lane[4]+.85f*lane[5]+.65f*lane[6];
            float wind=.079f+.053f*depth+.038f*lane[5]+.027f*air;
            float drone=(.016f+.005f*sky)*bass.tick(110.f+.08f*slow)
                       +(.011f+.004f*air)*fifth.tick(164.815f+.16f*sky)
                       +(.006f+.003f*slow+.006f*lane[1])*bright.tick(Cs+.16f*air)
                       +(.012f*lane[6]+.006f*lane[4])*sunset.tick(D*.5f+.12f*air)
                       +(.013f*lane[6]+.005f*lane[5])*night.tick(Fs*.5f+.12f*slow)
                       +.011f*(lane[3]+.82f*lane[4])*moon.tick(E*2+.39f*sky);
            float tracing=gaze*(.035f*guide.tick(A*2+.92f*air)
                +(.006f+.023f*gaze)*doubleGuide.tick(E*2+1.2f*sky));
            float l=drone+left.blow(sky)*wind+tracing*(1-.76f*balance);
            float r=drone+right.blow(air)*wind+tracing*(1+.76f*balance);
            for(auto& v:keys)v.mix(l,r);
            hall.mix(l,r,depth);
            fade=std::min(1.f,fade+.000125f);
            auto limit=[&](float x){return x*fade/sqrtf(1.f+2.5f*x*x);};
            *dst++=limit(l);*dst++=limit(r);
        }
    }
};
}

void chime(int stage,int event,float pan,float progress){
    if(!std::isfinite(pan))pan=0;
    if(!std::isfinite(progress))progress=0;
    pan=std::clamp(pan,-1.f,1.f);
    auto side=uint32_t(2048.5f+2047.f*pan);
    auto level=uint32_t(.5f+65535.f*std::clamp(progress,0.f,1.f));
    mail.pose.store(uint32_t(std::clamp(stage,0,6))|(side<<4)|(level<<16),std::memory_order_relaxed);
    if(event>0 && event<=7)mail.push({event,pan});
}

#ifdef __ANDROID__
namespace {
GallerySound gallerySound;
AAudioStream* stream=nullptr;
aaudio_data_callback_result_t fill(AAudioStream*,void*,void* dst,int32_t count){
    gallerySound.render(static_cast<float*>(dst),count);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
}
void stopAudio(){
    if(!stream)return;
    AAudioStream_requestStop(stream);
    AAudioStream_close(stream);
    stream=nullptr;
}
void startAudio(){
    stopAudio();
    gallerySound.fade=0;
    mail.tail.store(mail.head.load());
    AAudioStreamBuilder* b=nullptr;
    auto status=AAudio_createStreamBuilder(&b);
    if(status==AAUDIO_OK){
        AAudioStreamBuilder_setSampleRate(b,rate);
        AAudioStreamBuilder_setChannelCount(b,2);
        AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT);
        AAudioStreamBuilder_setUsage(b,AAUDIO_USAGE_GAME);
        AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setDataCallback(b,fill,nullptr);
        status=AAudioStreamBuilder_openStream(b,&stream);
        AAudioStreamBuilder_delete(b);
    }
    if(status==AAUDIO_OK)status=AAudioStream_requestStart(stream);
    __android_log_print(ANDROID_LOG_INFO,"InfiniteGallery","Audio %s",AAudio_convertResultToText(status));
    if(status!=AAUDIO_OK)stopAudio();
}
#endif
