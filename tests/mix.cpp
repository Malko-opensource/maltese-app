// Exercise 12 hours of full-gain stereo playback in memory. The driver starts
// all events received at a frame boundary together, including at lower fps.
#include "../src/audio.hpp"
#include "../src/life.hpp"
#include <cstdio>
using namespace pups;

namespace {
struct Mix {
    static constexpr unsigned ring=65536;
    Bank bank;
    std::vector<float> left=std::vector<float>(ring),right=std::vector<float>(ring);
    float peak=0;
    unsigned concurrent=0;
    uint64_t next=0;
    double slots[voiceCount]{};
    void submit(const Cue& cue,double now){
        const auto& clip=bank[cue.fx];
        unsigned slot=0;
        while(slot<voiceCount&&slots[slot]>now)++slot;
        if(slot==voiceCount)throw std::runtime_error("Voice pool exhausted");
        const double duration=clip.count/(sampleRate*cue.pitch);
        if(duration*sampleRate>=ring)throw std::runtime_error("Clip exceeds mix buffer");
        // Allow another audio processing quantum before recycling a voice.
        slots[slot]=now+duration+.012;
        concurrent=max(concurrent,slot+1);
        const uint64_t first=std::llround(now*sampleRate);
        if(first-next>ring){
            std::fill(left.begin(),left.end(),0);std::fill(right.begin(),right.end(),0);
            next=first;
        }
        while(next<first){
            const unsigned p=unsigned(next++&(ring-1));
            left[p]=right[p]=0;
        }
        const float l=cue.left(),r=cue.right();
        for(unsigned j=0;j*cue.pitch<clip.count;j++){
            float v=clip.value(j*cue.pitch);
            unsigned p=unsigned((first+j)&(ring-1));
            left[p]+=l*v;right[p]+=r*v;
            peak=max({peak,fabsf(left[p]),fabsf(right[p])});
        }
    }
};
}

int main(){
    try{
        constexpr int rates[]={24,30,50,24,50,60};
        constexpr int duration=7200;
        int total=0;
        for(int index=0;index<6;index++){
            const int fps=rates[index];
            World w(4213+1617*index);
            w.energy=index%3;w.sounds.natural=index>=3;w.roaming=index%2;
            w.worn[0][1]=1;w.worn[1][1]=3;
            w.place(index%2?27.4f:15.3f,10.5f,true);
            Mix mix;
            int count=0;
            for(int t=0;t<duration*fps;t++){
                w.tick(1.f/fps);
                for(int j=0;j<w.sounds.count;j++){
                    mix.submit(w.sounds.cues[j],double(t)/fps);++count;
                }
            }
            if(mix.peak>=.98f||mix.peak<.05f||!std::isfinite(mix.peak))
                throw std::runtime_error("Invalid stereo mix level");
            if(count>duration*1.6f)throw std::runtime_error("Excessive cue rate");
            printf("2h %s activity %d at %d fps: %d cues, %.3f/s, %.2f dBFS peak, %u voices\n",
                   w.sounds.natural?"natural":"soft",w.energy,fps,count,
                   double(count)/duration,20*log10(mix.peak),mix.concurrent);
            total+=count;
        }
        printf("12h mix: %d cues, %.4f/s, no clipping or voice exhaustion\n",total,total/(duration*6.));
    }catch(const std::exception& e){fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
}
