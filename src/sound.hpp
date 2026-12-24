#pragma once
#include "math.hpp"

namespace pups {
// The resource compiler, real-time player and offline preview use one bank.
enum class Fx {
#define PUP_SOUND(id, name, path) name,
#include "sounds.inc"
#undef PUP_SOUND
    Count
};
constexpr int sampleIds[]={
#define PUP_SOUND(id, name, path) id,
#include "sounds.inc"
#undef PUP_SOUND
};
constexpr int sampleRate=24000;
constexpr float soundLevel(int level){
    constexpr float gains[]={0,.27f,.54f,1.f};
    return gains[std::clamp(level,0,3)];
}
struct Cue {
    Fx fx;
    int actor; // -1 for a free object
    float at,gain,pan,pitch;
    float left()const{return gain*sqrtf(1.f-pan);}
    float right()const{return gain*sqrtf(1.f+pan);}
};

// Cues expire at the next tick, including when no audio device is present.
// Only this stream chooses sample variants. It never feeds back into the dogs.
struct Sounds {
    Random dice{0xbaccf00d},footDice{0x93ab72ef};
    bool natural=false;
    std::array<Cue,16> cues{};
    int count=0;
    float elapsed=0;
    enum Channel { Voice, Breath, Paws, Food, Toy, Bells, Gesture, Groom, Scrape, Channels };
    float timers[Channels]{};
    float stepGap[2]{},mouth[2]{},quiet[2]{},sniffGap[2]{},touchGap[2]{};
    float strideAge[2]{9.f,9.f},pantTime[2]{2.f,2.f},pantRate[2]{1.f,1.f};
    float pantGap=0,effort[2]{},recentSteps=0;
    bool quick[2]{};
    int beats[2]{},accent[2]{};
    Fx previous[2]{Fx::Count,Fx::Count};
    void begin(){count=0;elapsed=0;}
    void advance(float dt){
        elapsed+=dt;
        pantGap=max(0.f,pantGap-dt);
        recentSteps=max(0.f,recentSteps-dt*.947f);
        for(float& t:timers)t=max(0.f,t-dt);
        for(int i:{0,1}){
            stepGap[i]=max(0.f,stepGap[i]-dt);
            strideAge[i]=min(9.f,strideAge[i]+dt);
            pantTime[i]=min(2.f,pantTime[i]+dt*pantRate[i]);
            touchGap[i]=max(0.f,touchGap[i]-dt);
            mouth[i]=max(0.f,mouth[i]-dt);
            quiet[i]=max(0.f,quiet[i]-dt);
            sniffGap[i]=max(0.f,sniffGap[i]-dt);
        }
    }
    bool put(Fx fx,int actor,float position,float gain,float pitch,Channel group,float gap){
        if(timers[group]>0||count==int(cues.size())||gain<=0)return false;
        float pan=(sat(position)*2.f-1.f)*.63f;
        auto& rng=(group==Paws||group==Gesture||group==Scrape||group==Groom)?footDice:dice;
        cues[count++]={fx,actor,elapsed,gain,pan,pitch*rng.f(.968f,1.032f)};
        timers[group]=gap;
        return true;
    }
    void bark(int i,float pos,bool calling,float gain=.73f,bool bounce=false){
        if(quiet[i]>0)return;
        int variant=dice.pick(3);
        Fx fx;
        if(natural){
            fx=i?(variant==0?Fx::Wuff:Fx::Arf):(variant==0?Fx::Yap:Fx::Call);
        }else if(bounce){
            fx=i?Fx::Ruff:Fx::Peep;
        }else if(i==0){
            fx=variant==0?Fx::Chirp:calling?Fx::Pip:Fx::Yip;
        }else if(calling)fx=variant?Fx::Woof:Fx::Boof;
        else fx=variant?Fx::Ruff:Fx::Woof;
        float pitch=(natural&&i?1.086f:1.f)*(bounce?1.128f:calling?1.02f:.97f);
        if(put(fx,i,pos,gain,pitch,Voice,.46f)){
            quiet[i]=bounce?1.3f:1.88f;
            // The same jaw beat also works when the user switches styles mid-scene.
            mouth[i]=bounce?.156f:i?.202f:.231f;
            timers[Breath]=.41f;
            pantTime[i]=2;
        }
    }
    void breath(Fx fx,int i,float pos,float gain,float gap=.68f){
        if(natural){
            if(fx==Fx::Sniff)fx=i?Fx::Snuffle:Fx::Whiff;
            if(fx==Fx::Snort)fx=Fx::Snuff;
        }
        float pitch=i?.898f:1.073f;
        if(fx==Fx::Rumble||fx==Fx::Whine||fx==Fx::Murmur||fx==Fx::Wonder)pitch=1.f;
        if(put(fx,i,pos,gain,pitch,Breath,gap)&&(fx==Fx::Whine||fx==Fx::Wonder))
            mouth[i]=i?.18f:.236f;
    }
    // Use a new gesture only when the preceding one has had time to settle.
    void gesture(Fx fx,int i,float pos,float gain,float pitch=1.f,float gap=1.4f){
        if(natural||timers[Voice]>.21f)return;
        put(fx,i,pos,gain,pitch*(i?.928f:1.061f),Gesture,gap);
    }
    void paw(int i,float pos,float force,bool landing=false){
        if(!landing&&stepGap[i]>0)return;
        Fx fx=landing?Fx::Puff:(footDice.pick(2)?Fx::Pad:Fx::Step);
        if(put(fx,i,pos,force,(i?.913f:1.101f),Paws,0)){
            stepGap[i]=landing?.19f:.087f;
            if(landing){
                strideAge[i]=9;
                gesture(Fx::Drop,i,pos,force*.93f,.926f,.29f);
            }
        }
    }
    // A lifted paw has just returned to the ground. The second contact of
    // a diagonal pair shares its first impact, independently for each dog.
    void foot(int i,int foot,float pos,float speed,float weight,bool wandering=false){
        if(stepGap[i]>0)return;
        if(strideAge[i]>.54f){
            beats[i]=0;
            accent[i]=footDice.pick(2);
        }
        bool fast=speed>=1.77f,front=foot<2;
        float run=step(1.47f,3.48f,speed);
        float emphasis=front||fast?1.f:.67f;
        float strength=mix(.137f,.204f,run)*emphasis*weight*step(.18f,.69f,speed);
        if(strength<.046f)return;
        // Let a long run recede, but preserve the individual feet at the start.
        strength*=mix(1.f,.63f,step(3.f,12.f,float(beats[i])));
        strength*=footDice.f(.874f,1.049f);
        if(timers[Voice]>0||timers[Breath]>.18f)strength*=.71f;
        // Keep soft shuffles below the noise floor when two dogs are in
        // motion. An equal, simultaneous pair can still be heard in stereo.
        if(strideAge[1-i]<.078f)strength*=.69f;
        // Let incidental pacing fade out after a busy spell. An invitation,
        // deliberate walk or chase still has its own full movement accents.
        if(wandering)strength*=mix(1.f,.32f,step(3.f,10.8f,recentSteps));
        if(strength<.059f)return;
        if(wandering)strength*=mix(.55f,1.f,step(.059f,.09f,strength));
        float ratio=(i?.909f:1.102f)*(front?1.014f:.971f)*footDice.f(.959f,1.065f);
        Fx fx;
        if(natural){
            constexpr Fx floor[]={Fx::Tick,Fx::Tread,Fx::Toe,Fx::Patter,Fx::Tap,Fx::Skip};
            int slot=footDice.pick(fast?6:5);
            if(previous[i]==floor[slot])slot=(slot+1)%(fast?6:5);
            fx=floor[slot];
            strength*=1.09f;
        }else if(!accent[i]){
            constexpr Fx drops[]={Fx::Plip,Fx::Drop,Fx::Dew};
            int slot=footDice.pick(3);
            if(previous[i]==drops[slot])slot=(slot+1)%3;
            fx=drops[slot];
            ratio*=footDice.f(.95f,1.12f);
            strength*=timers[Gesture]>0?.67f:1.f;
        }else{
            constexpr Fx soft[]={Fx::Pad,Fx::Step,Fx::Patter,Fx::Tap};
            int slot=footDice.pick(4);
            if(previous[i]==soft[slot])slot=(slot+1)%4;
            fx=soft[slot];strength*=.68f;
        }
        if(put(fx,i,pos,strength,ratio,Paws,0)){
            previous[i]=fx;beats[i]++;strideAge[i]=0;
            recentSteps=min(11.f,recentSteps+1.f);
            if(!accent[i])accent[i]=1+footDice.pick(2);
            else --accent[i];
            stepGap[i]=.074f;
        }
    }
    // Catch a breath only after sustained running and once the jaw is free.
    void recover(int i,float pos,float speed,float dt,bool game,bool resting){
        if(!game){effort[i]=0;return;}
        if(speed>2.52f)effort[i]=min(3.f,effort[i]+dt);
        if(!resting||effort[i]<.58f||speed>.18f||pantGap>0||quiet[i]>0)return;
        bool shortBreath=!i;
        Fx fx=shortBreath?Fx::Pant:Fx::Hah;
        if(put(fx,i,pos,.313f,shortBreath?.91f:.98f,Breath,1.21f)){
            quick[i]=shortBreath;
            pantRate[i]=cues[count-1].pitch;pantTime[i]=0;
            pantGap=7.4f;effort[i]=0;
        }
    }
    float tongue(int i)const{
        // The peaks of the two cut recordings are irregular. Follow the
        // playback cursor so each exhale lifts the tongue at the right time.
        float t=pantTime[i];
        if(t>1.04f)return 0;
        auto pulse=[&](float center,float half){return 1-step(0,half,fabsf(t-center));};
        if(quick[i])return max({pulse(.077f,.085f),pulse(.189f,.07f),pulse(.328f,.08f),
                                pulse(.465f,.082f),pulse(.595f,.083f)});
        return max({pulse(.163f,.14f),pulse(.291f,.133f),pulse(.493f,.14f),pulse(.71f,.151f)});
    }
};
}

