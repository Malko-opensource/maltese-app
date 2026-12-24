#pragma once
#include "../src/audio.hpp"
#include <fstream>

namespace pups {
// Render the same embedded samples, time offsets, pitch and stereo pan as the
// desktop mix, without touching a microphone, loopback or a playback device.
struct Track {
    static constexpr size_t stepSize=sampleRate/30;
    Bank bank;
    std::vector<float> samples;
    size_t frames=0;
    void append(const Sounds& sounds,int frame,int count){
        size_t first=frames*stepSize;
        size_t last=first+(count-frame)*stepSize;
        if(frame==0)samples.resize(last*2);
        for(int i=0;i<sounds.count;i++){
            const auto& cue=sounds.cues[i];
            const auto& clip=bank[cue.fx];
            size_t start=first+size_t(std::lround(cue.at*sampleRate));
            for(size_t k=start;k<last;k++){
                float cursor=(k-start)*cue.pitch;
                if(cursor>=clip.count)break;
                float sample=clip.value(cursor)*step(0,1584,float(last-k));
                samples[k*2]+=sample*cue.left();samples[k*2+1]+=sample*cue.right();
            }
        }
        frames++;
    }
    void save(const std::string& name){
        std::ofstream file("build/"+name+".wav",std::ios::binary);
        if(!file||samples.size()!=frames*2*stepSize)throw std::runtime_error("Invalid audio length");
        auto word=[&](uint16_t v){file.write(reinterpret_cast<const char*>(&v),2);};
        auto number=[&](uint32_t v){file.write(reinterpret_cast<const char*>(&v),4);};
        uint32_t size=uint32_t(samples.size()*2);
        file<<"RIFF";number(36+size);file<<"WAVEfmt ";number(16);
        word(1);word(2);number(sampleRate);number(sampleRate*4);word(4);word(16);
        file<<"data";number(size);
        float peak=0;
        for(float sample:samples)peak=max(peak,fabsf(sample));
        if(peak<.001f||peak>=1.f)throw std::runtime_error("Silent or clipping preview");
        for(float s:samples)word(uint16_t(std::lround(s*32767)));
        if(!file)throw std::runtime_error("Audio write failed");
    }
};
}

