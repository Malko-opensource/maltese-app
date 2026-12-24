// Deterministic QA. No window, registry, network or user preferences.
#include "../src/life.hpp"
#include <cstdio>
#include <fstream>
#include <stdexcept>
using namespace pups;
namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
Model readModel(){
    std::ifstream file("assets/pups.mesh",std::ios::binary);
    require(file.good(),"No display pack");
    std::vector<char> data((std::istreambuf_iterator<char>(file)),{});
    Model m;m.read(data.data(),data.size());
    bool rejected=false;
    try{Model nullPack;nullPack.read(data.data(),data.size()/2);}
    catch(...){rejected=true;}
    require(rejected,"Truncated mesh accepted");
    return m;
}
void finite(Vec p){
    require(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z),"Nonfinite pose");
    require(p.len()<40,"Pose outside safe range");
}
struct Survey {
    Model model=readModel();
    double elapsed=0,skate=0,loose=0,maxTurn=0,maxStep=0;
    long long feet=0,samples=0,poses=0,changes=0,fourLeg=0,stalled=0;
    int counts[countRoutines]{},idle[32]{};
    void exercise(int seq,float width,float height,int energy,bool whole,bool outfit,float seconds,bool overstimulated=false){
        World w(seq+6654);
        w.energy=energy;w.roaming=whole;w.party=outfit;
        w.place(width,height,true);
        if(overstimulated){
            // A calm pair can go hours without needing a break. Start one
            // run with both dogs tense and let the normal policy choose.
            for(auto& n:w.mind.dog){
                n.grump=92;n.anxiety=71;n.thirst=18;n.hunger=17;n.fatigue=12;
            }
        }
        w.tick(.0083f);
        Vec lastFoot[2][4]{};
        bool prior[2][4]{};
        int frames=int(seconds*30);
        int standingFrames[2]{};
        for(int j=0;j<frames;j++){
            float dt=1.f/30;
            if(j%279==15)w.point(w.random.f(0,w.w),w.random.f(0,w.h));
            if(seq%3==0&&j%791==205)w.tap(w.random.pick(2));
            bool jump=false;
            if(seq%4==2&&j%2297==217){
                int who=w.random.pick(2);
                w.carry(who,w.dogs[who].x,w.dogs[who].y-1.3f);
                w.carry(who,w.random.f(-1,w.w+1),w.random.f(0,w.h));jump=true;
            }
            if(w.grip>=0&&j%2297==241){w.putDown();jump=true;}
            auto before=w.routine;
            float px[2],py[2],a[2];
            for(int i=0;i<2;i++){px[i]=w.dogs[i].x;py[i]=w.dogs[i].y;a[i]=w.dogs[i].m.yaw;}
            w.tick(dt);elapsed+=dt;samples++;
            if(before!=w.routine)changes++;
            counts[int(w.routine)]++;
            if(w.toy.visible&&w.toy.size>0){
                require(w.toy.h>=.21f&&w.toy.h<3.18f&&w.toy.x>.1f&&w.toy.x<w.w-.1f,"Ball off monitor");
            }
            for(int i=0;i<2;i++){
                auto& d=w.dogs[i];auto& m=d.m;
                idle[int(d.idle)]++;
                require(d.x>1&&d.x<w.w-1&&d.y>2.3f&&d.y<w.h,"Pet off monitor");
                require(d.height>=0&&d.height<=w.h,"Fall outside working area");
                require(m.rise==0.f&&m.tuck==0.f,"Experimental motion reached desktop");
                require(m.clock>=0&&m.clock<=3601,"Clock rollover");
                float dx=hypotf(px[i]-d.x,py[i]-d.y);
                if(!jump)maxStep=max(maxStep,double(dx/dt));
                maxTurn=max(maxTurn,double(fabsf(a[i]-m.yaw)/dt));
                if(m.speed>.22f&&!d.held){
                    require(m.perch<.023f,"Seated locomotion");
                    fourLeg++;
                }
                if(d.idle==Idle::Scent||d.wait>0){
                    bool blocked=m.speed>.18f&&dx<.0015f&&w.routine==Routine::Roam;
                    if(blocked)standingFrames[i]++;else standingFrames[i]=0;
                    if(standingFrames[i]==60){
                        if(stalled<4)printf("blocked # %d %d %.2fs x%.3f target %.3f neighbor %.3f heading %.3f speed %.3f y%.2f %.2f\n",seq,i,w.now,d.x,d.targetX,w.dogs[1-i].x,m.yaw,m.speed,d.y,d.targetY);
                        stalled++;
                    }
                }
                if(j%15!=1&&seq>1)continue;
                auto pose=solve(model,m);poses++;
                finite(pose.head);finite(pose.ball);finite(pose.snout);
                for(int k=0;k<JointCount;k++){
                    auto& q=pose.joint[k];finite(q.x);finite(q.y);finite(q.z);finite(q.t);
                }
                for(int k=0;k<4;k++){
                    auto g=pawStep(m,k);
                    bool planted=seq<=1&&d.contact[k].planted&&m.speed>.53f&&
                      fabsf(m.turn)<.11f&&m.sniff<.01f&&m.stepWeight>.98f&&m.planted[k].len()<.185f&&m.jump<.001f;
                    Vec point=pose.feet[k]+Vec{d.x/dogScale(i),-d.y/dogScale(i),0};
                    if(prior[i][k]&&planted){
                        feet++;
                        Vec drift=point-lastFoot[i][k];
                        skate+=hypotf(drift.x,drift.y);
                        loose+=(drift-(Mat::Rz(m.yaw)*m.planted[k])).len();
                    }
                    prior[i][k]=planted;lastFoot[i][k]=point;
                    require(g.arc>=0&&g.arc<=1.01f,"Gait phase out of range");
                }
            }
        }
    }
    void report(){
        printf("%.2f hours / %lld frames / %lld rig solves / %lld state changes\n",elapsed/3600,samples,poses,changes);
        printf("peak turn %.3f rad/s, peak root speed %.3f, stalls >2s %lld\n",maxTurn,maxStep,stalled);
        printf("walking %lld, planted frames %lld, foot travel/frame %.8f\n",fourLeg,feet,skate/max(1LL,feet));
        printf("shared routines");for(int i=0;i<countRoutines;i++)if(counts[i])printf(" %d=%d",i,counts[i]);puts("");
        printf("idle gestures");for(int i=0;i<32;i++)if(idle[i])printf(" %d=%d",i,idle[i]);puts("");
        require(poses>20000&&fourLeg>10000&&changes>500&&feet>2000,"Insufficient simulation");
        require(stalled==0,"Crowding deadlock");require(maxTurn<6.0f,"Turn too fast");require(maxStep<8.4f,"Position stepped");
        require(skate/feet<.0045,"Paw slip");
        for(int i=0;i<=int(Routine::Carried);i++)require(counts[i],"Untested routine");
        for(int i=0;i<placeCount;i++)require(counts[int(inPlace(i))],"Untested outing");
        for(int i=0;i<=int(Idle::Peek);i++)require(idle[i],"Untested idle");
    }
};
}
int main(){
    try{
        Survey survey;
        for(int i=0;i<15;i++){
            float widths[]={21.33f,14.45f,7.66f,32,63.31f};
            float heights[]={12,8.13f,4.51f,26.2f,20.16f};
            survey.exercise(i,widths[i%5],heights[i%5],(i/5+1)%3,(i&1),(i%4)<2,(i==1?3830.f:921.f));
        }
        survey.exercise(17,16.f,9.f,0,false,false,125.f,true);
        survey.report();puts("OK");
    }catch(const std::exception& e){fprintf(stderr,"FAILED: %s\n",e.what());return 1;}
}
