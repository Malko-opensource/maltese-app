#pragma once
#include "math.hpp"
#include <array>

namespace pups {
// One shared scene at a time. Each dog still has its own targets, expression,
// gait phase, sensations, social response and ordinary (unpaired) idles.
enum class Routine {Welcome,Roam,Dash,Fetch,Nuzzle,Nap,Snooze,Greet,Trick,
    Eat,Feast,Drink,Walk,Butterfly,Flower,HighFive,Care,Quiet,Yawn,Carried,Rise,Invite,
    Garden,Rain,Snow,Cinema,Stars,Train,Mouse,Count};
constexpr int placeCount=int(Routine::Train)-int(Routine::Garden)+1;
constexpr int placeIndex(Routine r){return int(r)-int(Routine::Garden);}
constexpr bool hasPlace(Routine r){return placeIndex(r)>=0&&placeIndex(r)<placeCount;}
constexpr Routine inPlace(int n){return Routine(int(Routine::Garden)+n);}
constexpr int countRoutines=int(Routine::Count);
constexpr int countNeeds=9;
struct Needs {
    float hunger=37,thirst=27,fatigue=28,exercise=57,explore=69,lonely=24,joy=68,grump=11,anxiety=13;
    // Stable field order for local persistence.
    std::array<float,countNeeds> values()const{return {hunger,thirst,fatigue,exercise,explore,lonely,joy,grump,anxiety};}
    void read(const std::array<float,countNeeds>& v){
        hunger=v[0];thirst=v[1];fatigue=v[2];exercise=v[3];explore=v[4];
        lonely=v[5];joy=v[6];grump=v[7];anxiety=v[8];
    }
    void bound(){
        auto v=values();
        for(auto& x:v)x=std::clamp(std::isfinite(x)?x:30.f,0.f,100.f);
        read(v);
    }
};
struct Temper {
    float appetite,drink,tires,run,sniff,social,sensitive,play;
};
// These are two fictional personalities, not rules about real breeds.
constexpr Temper nature[]={{.93f,.94f,1.092f,.85f,1.34f,.91f,1.21f,1.f},
                           {1.127f,1.074f,.91f,1.285f,.89f,1.29f,.77f,1.2f}};
struct Choice {Routine what=Routine::Roam;int who=-1;float weight=0;};
struct Forecast {
    std::array<Choice,countRoutines> entries{};
    int count=0;
    float total=0;
    Choice select(float fraction)const{
        float t=sat(fraction)*total;
        for(int i=0;i<count;i++){t-=entries[i].weight;if(t<0)return entries[i];}
        return count?entries[count-1]:Choice{};
    }
    float chance(Routine r)const{
        for(int i=0;i<count;i++)if(entries[i].what==r)return entries[i].weight/total;
        return 0;
    }
    void add(Routine r,int who,float v){
        if(v<=.0001f||!std::isfinite(v))return;
        entries[count++]={r,who,v};
        total+=v;
    }
};

struct Mind {
    Needs dog[2]={{},{46,36,35,76,39,32,72,7,6}};
    float bond=63;
    float cooldown[countRoutines]{};
    float repeatPet[2]{};
    float intermission=0;
    Forecast forecast(int energy,int frequency=1)const{
        Forecast f;
        const Needs& a=dog[0];const Needs& b=dog[1];
        auto add=[&](Routine r,int actor,float value){
            if((r==Routine::Dash||r==Routine::Fetch)&&cooldown[int(Routine::Invite)]>0)return;
            bool vital=r==Routine::Eat||r==Routine::Drink||r==Routine::Feast||r==Routine::Care||r==Routine::Nap;
            float factor=cooldown[int(r)]>0.f?(vital?.08f:0.f):1.f;
            f.add(r,actor,value*factor);
        };
        #include "policy.inl"
        if(!f.count)f.add(Routine::Roam,-1,1.f);
        return f;
    }
    void began(Routine r,int frequency=1){
        if(hasPlace(r)){
            intermission=frequency==2?28.f:78.f;
            cooldown[int(r)]=frequency==2?150.f:294.f;
            return;
        }
        switch(r){
        case Routine::Welcome:case Routine::Roam:case Routine::Carried:case Routine::Rise:case Routine::Mouse:return;
        case Routine::Invite:cooldown[int(r)]=25.f;break;
        case Routine::Eat:case Routine::Drink:case Routine::Feast:
            cooldown[int(r)]=18;break;
        case Routine::Care:case Routine::Nap:case Routine::Snooze:
            cooldown[int(r)]=42;break;
        default:cooldown[int(r)]=59;break;
        }
    }
    void pet(int i){
        Needs& n=dog[i];
        float eager=step(2.3f,6.2f,repeatPet[i]);
        n.joy+=5.8f-7.2f*eager;
        n.lonely-=14;
        n.anxiety-=4.7f*(1-eager);
        n.grump+=18.f*eager-5.4f;
        repeatPet[i]+=1;
        n.bound();
    }
};
}

