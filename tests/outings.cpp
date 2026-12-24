#include "../src/life.hpp"
#include <cstdio>
#include <stdexcept>
using namespace pups;
static void require(bool test,const char* reason){
    if(!test)throw std::runtime_error(reason);
}
static float visit(const Mind& m,int rate){
    auto f=m.forecast(1,rate);
    float p=0;
    for(int j=0;j<placeCount;j++)p+=f.chance(inPlace(j));
    return p;
}
static void choices(){
    Mind m;
    require(visit(m,0)==0&&visit(m,2)>visit(m,1)&&visit(m,1)>0,"Scene frequency");
    for(int j=0;j<placeCount;j++)require(m.forecast(1).chance(inPlace(j))>0,"Missing routine");
    auto busy=m;
    busy.dog[1].thirst=73;
    require(visit(busy,2)==0,"Thirst");
    busy=m;busy.dog[0].hunger=84;
    require(visit(busy,2)==0,"Hunger");
    busy=m;busy.dog[1].fatigue=85;
    require(visit(busy,2)==0,"Fatigue");
    busy=m;busy.dog[1].grump=76;
    require(visit(busy,2)==0,"Irritated");
    busy=m;busy.dog[0].exercise=8;
    require(m.forecast(1).chance(Routine::Snow)>busy.forecast(1).chance(Routine::Snow),"Snow play");
    busy=m;busy.dog[1].fatigue=13;busy.dog[0].fatigue=11;
    require(m.forecast(1).chance(Routine::Train)>busy.forecast(1).chance(Routine::Train),"Train rest");
    m.began(Routine::Snow);
    require(visit(m,2)==0,"Intermission");
    m.intermission=0;
    require(visit(m,1)>0&&m.forecast(1).chance(Routine::Snow)==0,"Avoid repeats");
}
static void choreography(){
    int plays=0;
    int responses[placeCount][2]{};
    for(int fps:{9,15,24,30,50,60,75,120,144}){
        for(int j=0;j<placeCount;j++)for(int walk=0;walk<2;walk++)for(int swap=0;swap<2;swap++){
            World w(3131+plays*757);
            ++plays;
            w.frequency=0;
            w.roaming=walk!=0;
            w.place(walk?38.f:7.65f,walk?18.f:4.51f,true);
            w.dogs[swap].x=1.67f;
            w.dogs[1-swap].x=w.w-1.87f;
            if(walk)w.dogs[1].y=4.083f;
            Routine mode=inPlace(j);
            w.play(mode,walk);
            require(w.left==swap&&w.leader==walk,"Casting");
            require(w.anchor>=placeWidth/2&&w.anchor+placeWidth/2<=w.w&&w.lane>=placeTop-.001f&&
                    w.lane+placeHeight-placeTop<w.h+.001f,"Set outside screen");
            bool started=false;
            float end=0;
            int beats=0;
            for(int n=0;n<31*fps&&w.routine==mode;n++){
                w.tick(1.f/fps);
                for(int k=0;k<w.sounds.count;k++){
                    const auto& c=w.sounds.cues[k];
                    if(c.actor<0)beats++;
                    require(c.at<=1.f/fps+.0001f&&c.at>=0,"Audio offset");
                }
                if(w.routine!=mode||!w.stage)continue;
                started=true;
                for(int i=0;i<2;i++){
                    require(w.dogs[i].m.rise==0&&w.dogs[i].m.tuck==0,"Standing");
                    require(fabsf(w.dogs[i].x-w.aim[i])<.241f,"Missed rendezvous");
                }
                if(w.time<1.228f)require(!w.echo,"A response was selected too early");
                require(!w.toy.visible&&w.time>=end,"Unexpected toy or rewind");
                end=w.time;
            }
            constexpr int cues[]={1,9,4,3,2,6};
            require(beats==cues[j],"Contact sound missed or repeated");
            require(started&&w.routine==Routine::Roam&&fabsf(end-outings[j].seconds)<.129f,"Timing");
            // Roam resets the response flag. Check both outcomes in a fresh,
            // independently seeded rehearsal before interrupting its pose.
            w.play(mode,1-walk);
            while(w.time<1.67f||!w.stage){
                w.tick(.071f);require(w.routine==mode,"Restart");
            }
            responses[j][w.echo]++;
            int i=walk;
            w.carry(i,w.dogs[i].x,w.dogs[i].y);
            require(w.grip==i&&!hasPlace(w.routine),"Drag did not interrupt");
            w.putDown();w.play(Routine::Feast);
            require(w.routine==Routine::Feast&&!w.echo,"Stale partner reaction");
        }
    }
    for(auto& counts:responses)require(counts[0]&&counts[1],"No reaction variety");
    printf("%d outings, 9 frame rates, both role orders and drag interruptions OK\n",plays);
}
static int unattended(int mode){
    int seen=0;
    for(int rate=0;rate<3;rate++){
        World w(12385+rate*71);
        w.frequency=mode;w.energy=rate;
        for(int i=0;i<20*60*10;i++){
            Routine prev=w.routine;
            w.tick(.1f);
            if(hasPlace(w.routine)&&prev!=w.routine)seen++;
        }
    }
    return seen;
}
int main(){
    try{
        choices();choreography();
        int manual=unattended(0),occasional=unattended(1),often=unattended(2);
        printf("Unattended visits in one simulated hour: %d / %d / %d\n",manual,occasional,often);
        require(!manual&&occasional>0&&often>occasional,"Automatic visit frequency");
    }catch(const std::exception& e){
        fprintf(stderr,"FAIL: %s\n",e.what());return 1;
    }
}
