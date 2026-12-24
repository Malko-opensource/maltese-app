#pragma once
#include "../src/life.hpp"

namespace pups {
// Small, reproducible character studies. Set up a room, current feelings
// and an invitation. The live model supplies the response and follow-through.
struct Study {
    int seed,asker;
    float seconds,gap;
    Idle busy;
    Needs needs;
    Routine game;
    int head[2],neck[2];
    World scene(int trial=0)const{
        World w(trial?trial:seed);
        w.place(13.6f,7.65f,true);
        w.play(Routine::Roam);
        for(int i=0;i<2;i++){
            auto& d=w.dogs[i];
            d.targetX=d.x=w.w*.5f+(i-.5f)*gap;
            d.targetY=d.y=w.floor-.13f;
            w.worn[i][0]=head[i];w.worn[i][1]=neck[i];
            d.idle=i==asker?Idle::Watch:busy;
            d.wait=6.3f;d.until=5.3f;
        }
        w.mind.dog[1-asker]=needs;
        w.mind.dog[asker]={29,18,23,78,66,51,83,8,4};
        w.duration=45.f;
        for(float& t:w.friendship.check)t=20;
        // Let the dogs settle into their own activities before the first shot.
        for(int i=0;i<16;i++)w.tick(1.f/30);
        return w;
    }
    void advance(World& w,int frame)const{
        if(frame==20)w.invite(asker,game);
        w.tick(1.f/30);
    }
};
constexpr Study studies[]={
    {17411,0,16.1f,4.78f,Idle::Listen,{20,22,8,89,33,60,91,4,3},Routine::Fetch,{0,0},{0,0}},
    {69644,1,7.4f,4.51f,Idle::Sit,{32,23,31,38,43,17,41,51,9},Routine::Dash,{2,5},{0,3}},
    {104466,0,12.7f,4.87f,Idle::Scent,{32,24,27,77,55,52,76,9,8},Routine::Dash,{4,0},{0,1}},
    {87055,1,7.3f,4.63f,Idle::Dig,{40,22,26,14,58,14,54,14,10},Routine::Fetch,{0,3},{1,0}},
    {156699,0,9.6f,4.69f,Idle::Watch,{24,31,51,29,97,56,65,5,7},Routine::Dash,{0,5},{2,0}},
    {34822,1,8.9f,4.6f,Idle::Rest,{32,38,83,30,22,29,61,6,5},Routine::Dash,{0,0},{0,0}}
};
}

