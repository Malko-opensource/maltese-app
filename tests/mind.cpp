// Boundary conditions, sampling and long autonomous runs with no user input.
#include "../src/life.hpp"
#include <cstdio>
#include <stdexcept>
#include <fstream>
using namespace pups;
void check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);}
void policy(){
    Mind m;
    m.dog[0]=m.dog[1]=Needs{};
    auto chance=[&](Routine r){return m.forecast(1).chance(r);};
    check(chance(Routine::Eat)==0,"Food without hunger");
    m.dog[0].hunger=55;float little=chance(Routine::Eat);
    m.dog[0].hunger=73;float middle=chance(Routine::Eat);
    m.dog[0].hunger=92;float lots=chance(Routine::Eat);
    printf("hunger 55 / 73 / 92 -> eating %.2f / %.2f / %.2f %%\n",100*little,100*middle,100*lots);
    check(little>0&&little<middle&&middle<lots&&lots>.84,"Hunger pressure");
    m.dog[1].hunger=56;
    check(chance(Routine::Feast)>.8&&chance(Routine::Eat)==0,"Paired hunger");
    m=Mind{};m.dog[0].fatigue=91;
    check(chance(Routine::Care)>.84&&chance(Routine::Dash)==0,"One dog should guard");
    m.dog[1].fatigue=63;
    check(chance(Routine::Nap)>.8&&chance(Routine::Care)==0,"Both should rest");
    m=Mind{};m.dog[0].thirst=96;
    check(chance(Routine::Drink)>.86,"Water priority");
    m=Mind{};m.dog[1].anxiety=68;
    check(chance(Routine::Flower)>.27&&chance(Routine::Dash)==0,"Offer comfort");
    m.dog[0].grump=53;
    check(chance(Routine::Quiet)>.23,"Space to settle");
    m=Mind{};m.dog[0].joy=89;m.dog[1].joy=85;
    check(chance(Routine::HighFive)>0,"Matching joy");
    m.began(Routine::HighFive);
    check(chance(Routine::HighFive)==0,"Cooldown");
    m=Mind{};m.dog[0].exercise=m.dog[1].exercise=12;
    float low=chance(Routine::Dash);
    m.dog[0].exercise=m.dog[1].exercise=83;
    float high=chance(Routine::Dash);
    check(high>low*2,"Activity pressure");
    m.dog[0].explore=m.dog[1].explore=8;
    float bored=chance(Routine::Walk);
    m.dog[0].explore=92;
    check(chance(Routine::Walk)>bored,"Exploration pressure");
    auto f=m.forecast(1);
    int hits[countRoutines]{};Random random{9596};int draws=120000;
    for(int k=0;k<draws;k++)hits[int(f.select(random.f()).what)]++;
    for(int i=0;i<countRoutines;i++)check(fabsf(hits[i]/float(draws)-f.chance(Routine(i)))<.005f,"Bad categorical sampling");
    printf("%d weighted draws, activity: dash probability %.2f -> %.2f %%\n",draws,low*100,high*100);
}
void run(){
    int freq[countRoutines]{},actor[2]{},urgent[3]{};
    float low[9],high[9]{};double sum[9]{};
    for(auto& v:low)v=100;
    int samples=0;
    std::ofstream file("build/diary.csv");
    file<<"run,seconds,action,actor,dog,hunger,thirst,fatigue,exercise,explore,lonely,joy,grump,anxiety,bond\n";
    for(int a=0;a<6;a++){
        World w(1443+a*931);w.energy=a%3;w.roaming=a>=3;
        w.place(a==0?7.65f:a>2?37.75f:21.3333f,14,true);
        for(int tick=0;tick<2*3600*10;tick++){
            auto before=w.routine;
            w.tick(.1f);
            if(before!=w.routine){freq[int(w.routine)]++;actor[w.leader]++;}
            if(tick%10)continue;
            for(int i=0;i<2;i++){
                auto n=w.mind.dog[i].values();samples++;
                if(tick%100==0)file<<a<<","<<tick/10<<","<<int(w.routine)<<","<<w.leader<<","<<i;
                for(int j=0;j<9;j++){
                    float value=n[j];
                    check(value>=0&&value<=100,"Need out of range");
                    sum[j]+=value;high[j]=max(value,high[j]);low[j]=min(value,low[j]);
                    if(j<3&&value>91)urgent[j]++;
                    if(tick%100==0)file<<","<<value;
                }
                if(tick%100==0)file<<","<<w.mind.bond<<"\n";
            }
            auto f=w.forecast();float total=0;
            for(int i=0;i<countRoutines;i++)total+=f.chance(Routine(i));
            check(fabsf(total-1)<1e-5f,"Probability sum");
            check(f.chance(Routine::Rise)==0,"No auto upright travel");
        }
    }
    for(int i=0;i<9;i++)printf("need %d %.2f..%.2f avg %.2f\n",i,low[i],high[i],sum[i]/samples);
    printf("12h action counts");
    for(int i=0;i<countRoutines;i++)printf(" %d:%d",i,freq[i]);
    printf("\nleader split %d vs %d, urgent seconds %d %d %d\n",actor[0],actor[1],urgent[0],urgent[1],urgent[2]);
    for(int i=1;i<int(Routine::Carried);i++)check(freq[i]>=1,"Inaccessible spontaneous scene");
    for(int i=0;i<3;i++)check(urgent[i]<.017f*samples,"Unmet need");
}
int main(){
    try {policy();run();puts("OK");}
    catch(const std::exception& e){fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
}

