// Inspect the very same projected muzzle positions as the desktop and movie.
#include "../src/props.hpp"
#include <fstream>
#include <cstdio>
using namespace pups;
int main(){
    Model model;
    std::ifstream f("assets/pups.mesh",std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
    model.read(bytes.data(),bytes.size());
    int count=0,one=0,two=0;
    float worst=0,clearance=1.f;
    for(int test=0;test<64;test++){
        float width=std::array<float,4>{7.65f,12.4f,21.5f,49.f}[test%4];
        float height=std::array<float,4>{4.51f,7.6f,14.f,24.f}[test%4];
        World w(338+387*test);
        w.roaming=(test/4)%2;
        w.place(width,height,true);
        if(test/8%2)std::swap(w.dogs[0].x,w.dogs[1].x);
        if(test/16%2)for(auto& d:w.dogs)d.x=w.w-d.x;
        if(w.roaming)for(auto& d:w.dogs)d.y=w.ground(w.h*.47f);
        float hz=std::array<float,4>{14,24,30,60}[(test/5)%4];
        w.play(Routine::Fetch);
        bool full=false;
        bool held[2]{};
        Vec old{};
        for(int j=0;j<32*hz&&w.routine==Routine::Fetch;j++){
            w.tick(1.f/hz);
            if(!w.toy.visible){
                if(full)throw std::runtime_error("Ball disappeared");
                continue;
            }
            Vec mouth[]={solve(model,w.dogs[0].m).ball,solve(model,w.dogs[1].m).ball};
            auto b=presentedToy(w,mouth);
            Vec point{b.x,b.y-b.h,0};
            if(full){
                float v=(point-old).len()*hz;
                if(v>worst)worst=v;
                if(v>16||b.size<.68f){
                    printf("test %d phase %d elapsed %.3f size %.3f speed %.2f\n",test,w.stage,w.age,b.size,v);
                    return 1;
                }
            }
            if(b.size>.98f)full=true;
            if(b.mouth>=0&&b.link>.98f)held[b.mouth]=true;
            float pad=min({b.x,w.w-b.x,point.y,w.h-point.y})-.253f*b.size;
            clearance=min(pad,clearance);
            if(pad<-.004f)throw std::runtime_error("Ball clipped");
            old=point;count++;
        }
        if(w.routine!=Routine::Roam||!held[0]||!held[1]||w.toy.link||!w.toy.visible)
            throw std::runtime_error("Missing handoff or no roll to rest");
        one+=w.toy.passes==1;two+=w.toy.passes==2;
    }
    if(!one||!two)throw std::runtime_error("No choice to roll ball back");
    printf("Ball continuity %d projected frames, %d single and %d double passes, peak speed %.2f, margin %.3f\n",
        count,one,two,worst,clearance);
}

