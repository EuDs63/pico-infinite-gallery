#include "../src/audio.cpp"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
struct Readings {
    double left=0,right=0,stereo=0;
    float peak=0,slope=0,last[2]{};
    int count=0;
    void capture(const float* p,int n){
        for(int i=0;i<n;i++,p+=2){
            left+=p[0]*p[0];right+=p[1]*p[1];
            stereo+=(p[1]-p[0])*(p[1]-p[0]);
            for(int j=0;j<2;j++){
                assert(std::isfinite(p[j]));
                peak=std::max(peak,fabsf(p[j]));
                slope=std::max(slope,fabsf(p[j]-last[j]));
                last[j]=p[j];
            }
        }
        count+=n;
    }
    double rms()const{return sqrt((left+right)/(2*count));}
    void show(const char* title)const{
        std::printf("%s: %d frames, RMS %.5f, peak %.4f, max step %.4f\n",title,count,rms(),peak,slope);
    }
};
Readings observe(int stage,int event,float position,float progress){
    GallerySound engine;
    Readings result;
    float data[386];
    chime(stage,0,0,0);
    for(int k=0;k<232;k++){
        if(k==53){
            chime(stage,event,position,progress);
            // A second frame arrives before audio picks up the strike.
            chime(stage,0,position,progress);
        }
        engine.render(data,193);
        if(k>=53)result.capture(data,193);
    }
    return result;
}
void wav(const char* path,const std::vector<int16_t>& data){
    auto* fp=std::fopen(path,"wb");assert(fp);
    auto put=[&](uint32_t word,int bytes=4){
        for(int i=0;i<bytes;i++)std::fputc((word>>(8*i))&255,fp);
    };
    std::fputs("RIFF",fp);put(36+2*data.size());std::fputs("WAVEfmt ",fp);
    put(16);put(1,2);put(2,2);put(rate);put(rate*4);put(4,2);put(16,2);
    std::fputs("data",fp);put(2*data.size());
    const auto written=std::fwrite(data.data(),sizeof(int16_t),data.size(),fp);
    const int status=std::fclose(fp);
    assert(written==data.size() && status==0);
}
void demo(const char* path){
    constexpr int length=28*rate;
    // A seven-stop passage, with the next doorway activated on the downbeat.
    const float pan[]={-.22f,.32f,-.6f,.52f,.0f,.0f,-.43f,0};
    const int event[]={0,1,2,3,4,5,6,7};
    const int times[]={0,3,6,10,13,16,21,25};
    int k=0;
    GallerySound engine;
    Readings meter;
    std::vector<int16_t> data;
    data.reserve(length*2);
    for(int i=0;i<length;i+=240){
        int strike=0;
        if(k<7 && i==times[k+1]*rate)strike=event[++k];
        float t=float(i)/rate;
        float hold=k<7?std::clamp((t-times[k+1]+1.25f)*.80f,0.f,1.f):0.f;
        float balance=(strike||k==7)?pan[k]:pan[k+1];
        chime(k%7,strike,balance,hold);
        float b[480];
        engine.render(b,240);meter.capture(b,240);
        for(int n=0;n<240;n++){
            float tail=std::clamp((length-i-n)/(1.15f*rate),0.f,1.f);
            for(int ch=0;ch<2;ch++)
                data.push_back(int16_t(std::lround(32767*b[n*2+ch]*tail)));
        }
    }
    meter.show("PASS gallery");
    assert(meter.count==length && data.size()==length*2);
    assert(meter.rms()>.014 && meter.rms()<.10 && meter.stereo>10 && meter.peak<.48f);
    assert(meter.slope<.08f);
    wav(path,data);
    std::printf("PASS stereo PCM 48 kHz, 28 s, %s\n",path);
}
}

int main(int argc,char** argv){
    for(int k=1;k<=7;k++){
        Readings base=observe(k%7,0,0,0);
        Readings cue=observe(k%7,k,0,0);
        assert(base.rms()>.009 && cue.rms()>base.rms()*1.16);
        assert(cue.slope<.06f && cue.peak<.36f);
    }
    auto l=observe(0,3,-1,0),r=observe(0,3,1,0);
    assert(l.left>2*l.right && r.right>2*r.left);
    auto a=observe(0,0,-1,1),b=observe(0,0,1,1);
    assert(a.left>a.right*1.8 && b.right>b.left*1.8);
    assert(b.rms()>observe(0,0,0,0).rms()*1.24);
    std::puts("PASS seven actions, hand direction, progress and pending event delivery");
    GallerySound sound;
    Readings stress;
    float p[512];
    for(int i=0;i<2024;i++){
        float pos=sinf(.31f*i);
        chime(i%10-1,i%19?0:1+i%7,pos*1.7f,1-pos);
        int n=1+(i*77)%256;
        sound.render(p,n);
        stress.capture(p,n);
    }
    stress.show("PASS stress");
    assert(stress.rms()>.018 && stress.peak<.62f && stress.slope<.13f);
    demo(argc>1?argv[1]:"build/gallery-demo.wav");
}
