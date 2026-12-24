// Regression tests for what a viewer sees. No access to desktop state or files.
#include "../src/life.hpp"
#include <cstdio>
#include <stdexcept>
#include <set>
using namespace pups;
static void expect(bool pass,const char* why){if(!pass)throw std::runtime_error(why);}
static void firstChoices(){
    std::set<Routine> options;
    for(int seed=1;seed<=120;seed++){
        World w(seed*9277);w.place(23,14,true);
        for(int t=0;t<178&&w.routine==Routine::Welcome;t++)w.tick(1.f/36);
        expect(w.routine!=Routine::Welcome&&w.routine!=Routine::Rise,"Unexpected first choice");
        options.insert(w.routine);
    }
    expect(options.size()>=7,"Fixed introductory playlist");
    printf("120 launches with %zu first choices\n",options.size());
}
static void interaction(){
    int calls=0,answers=0,starts[2]{},overlap=0;
    for(int j=0;j<4;++j){
        World w(2281+81*j);w.energy=j%3;w.roaming=j==3;
        w.place(j==2?7.66f:23.5f,13.f,true);
        for(int k=0;k<30*1200;k++){
            bool was[2]={w.dogs[0].signaled,w.dogs[1].signaled};
            auto a=w.dogs[0].response,b=w.dogs[1].response;
            w.tick(1/30.f);
            if(w.routine!=Routine::Roam)continue;
            for(int i=0;i<2;i++){
                auto& d=w.dogs[i];
                if(!was[i]&&d.signaled)calls++;
                if(d.response>0&&(i?b:a)==0){
                    expect(w.dogs[1-i].signaled&&d.response>2.28f,"Mirroring did not wait");
                    starts[i]++;answers++;
                }
                if(d.response>0&&d.m.rise>0)throw std::runtime_error("Unexpected upright response");
            }
            if(a>0&&b>0)overlap++;
        }
    }
    expect(calls>80&&starts[0]>6&&starts[1]>6&&answers<calls,"Missing individual reactions");
    printf("80 min of independent play, %d observations, %d delayed reactions (%d + %d), %d overlapping frames\n",
           calls,answers,starts[0],starts[1],overlap);
}
static void transitions(){
    for(float fps:{14.f,24.f,30.f,50.f,60.f}){
        for(int seq=0;seq<4;seq++){
            World w(19+seq);
            w.place(seq%2?7.66f:23.6f,12,true);
            w.play(Routine::Rise);
            float elapsed=0;
            bool peak[2]{},interrupted=false;
            for(int k=0;k<int(15*fps);k++){
                w.tick(1/fps);elapsed+=1/fps;
                for(int i=0;i<2;i++){
                    auto& m=w.dogs[i].m;
                    if(m.rise>.87f)peak[i]=true;
                    if(m.rise>.02f||m.tuck>.02f)expect(m.speed<.06f,"Standing travel");
                    if(m.rise>.8f)expect(m.tuck>.68f,"Upright without shifting weight");
                }
                if(seq>=2&&peak[0]&&peak[1]&&!interrupted){
                    w.play(Routine::Walk);interrupted=true;
                }
            }
            expect(peak[0]&&peak[1]&&elapsed>14.5f,"Incomplete greeting");
            expect(w.dogs[0].m.rise==0&&w.dogs[1].m.rise==0,"Stuck in standing pose");
        }
    }
    puts("Stationary greeting and interrupted transitions at five frame rates OK");
}
int main(){
    try{firstChoices();interaction();transitions();}
    catch(const std::exception& e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}
}
