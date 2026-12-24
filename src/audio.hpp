#pragma once
#include "platform.hpp"
#include "sound.hpp"
#include <memory>

namespace pups {
constexpr unsigned voiceCount=6;
// A sample is just a view into the immutable resources of this process.
// The same PCM data stays valid until the last source voice has stopped.
struct Sample {
    const int16_t* data=nullptr;
    uint32_t count=0;
    static Sample read(Bytes b){
        auto word=[&](size_t i){return uint32_t(b.data[i])|(uint32_t(b.data[i+1])<<8);};
        auto number=[&](size_t i){return word(i)|(word(i+2)<<16);};
        auto tag=[&](size_t i,const char* s){return std::memcmp(b.data+i,s,4)==0;};
        if(!b.data||b.size<44||!tag(0,"RIFF")||number(4)!=b.size-8||
           !tag(8,"WAVE")||!tag(12,"fmt ")||number(16)!=16||word(20)!=1||
           word(22)!=1||number(24)!=sampleRate||number(28)!=sampleRate*2||
           word(32)!=2||word(34)!=16||!tag(36,"data")||number(40)!=b.size-44||
           b.size%2||b.size<48||b.size>44+sampleRate*2*3)
            throw std::runtime_error("Invalid embedded PCM sample");
        return {reinterpret_cast<const int16_t*>(b.data+44),number(40)/2};
    }
    float value(float cursor)const{
        uint32_t k=uint32_t(cursor);
        if(k+1>=count)return 0;
        return mix(float(data[k]),float(data[k+1]),cursor-k)/32768.f;
    }
};
struct Bank {
    std::array<Sample,int(Fx::Count)> samples{};
    Bank(){
        for(size_t i=0;i<samples.size();i++)samples[i]=Sample::read(resource(sampleIds[i]));
    }
    const Sample& operator[](Fx id)const{return samples[int(id)];}
};

class Audio {
    struct Driver;
    Bank bank;
    std::unique_ptr<Driver> driver;
    ULONGLONG retry=0,last=0;
public:
    Audio();
    ~Audio();
    void silence();
    void play(const Sounds& events,int volume);
    bool probe(); // submit a sample with zero master gain for a local device test
};
}

