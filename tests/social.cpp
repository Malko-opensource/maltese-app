// Separate invitations from the listener's decision. No desktop or wall clock.
#include "../src/life.hpp"
#include <cstdio>
using namespace pups;
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void choices(){
    Mind m;
    m.dog[1]={17,17,11,89,69,55,96,3,3};
    auto ready=responseTo(m,1,0,false,1);
    auto busy=responseTo(m,1,.87f,false,1);
    auto eager=ready.play+ready.warmUp;
    require(eager>.84f&&busy.play+busy.warmUp<eager*.55f,"Not listening to own focus");
    m.dog[1].fatigue=93;
    auto tired=responseTo(m,1,0,false,1);
    require(tired.doze>.89f&&!tired.play&&!tired.stroll,"Sleep before play");
    m.dog[1].fatigue=16;m.dog[1].grump=78;
    auto upset=responseTo(m,1,0,false,1);
    require(upset.space>.84f&&upset.play<.09f,"Respect refusal");
    printf("Willing to chase: happy %.1f%%, occupied %.1f%%; tired nap %.1f%%; grumpy turn away %.1f%%\n",
        eager*100,100*(busy.play+busy.warmUp),100*tired.doze,100*upset.space);
    Random dice{1331};
    for(int k=0;k<50000;k++){
        int i=k%2;
        auto v=m.dog[i].values();
        for(float& n:v)n=dice.f(0,100);
        m.dog[i].read(v);
        m.bond=dice.f(0,100);
        auto r=responseTo(m,i,dice.f(),dice.pick(2),dice.pick(3));
        float sum=0;
        for(float x:{r.play,r.warmUp,r.stroll,r.space,r.doze,r.busy}){
            require(x>=0&&x<=1,"Negative probability");sum+=x;
        }
        require(fabsf(sum-1)<.000004f,"Response sum");
    }
}
void lateChoice(){
    for(int hz:{14,24,30,50,60,120}){
        for(int i:{0,1}){
            World w(683+i);w.play(Routine::Roam);
            Dog& receiver=w.dogs[1-i];
            receiver.idle=Idle::Scent;receiver.wait=receiver.until=5;
            w.invite(i,Routine::Dash);
            require(receiver.idle==Idle::Scent&&receiver.wait==5,"Partner's business erased");
            for(int k=0;k<8*hz&&w.routine==Routine::Invite&&w.stage<=1;k++){
                require(w.invitation.reply==Reply::Waiting,"Predicted answer");
                w.tick(1.f/hz);
                if(w.stage==1&&w.time>.42f){
                    w.mind.dog[1-i].fatigue=97;w.mind.dog[1-i].grump=0;w.mind.dog[1-i].anxiety=0;
                }
            }
            require(w.invitation.reply==Reply::Doze,"Ignored late change in mood");
            bool yawned=false;
            for(int k=0;k<5*hz&&w.routine==Routine::Invite;k++){
                w.tick(1.f/hz);
                yawned|=receiver.m.yawn>.71f;
            }
            require(yawned&&w.routine==Routine::Roam&&receiver.idle==Idle::Rest,"Decline interrupted rest");
            require(w.friendship.reconnect[1-i]>0&&w.mind.cooldown[int(Routine::Invite)]>26,"No grace period");
            require(!w.forecast().chance(Routine::Dash)&&!w.forecast().chance(Routine::Fetch),"Bypass refusal");
            float fatigue=w.mind.dog[1-i].fatigue;
            for(int k=0;k<2*hz;k++)w.tick(1.f/hz);
            require(receiver.m.asleep>.8f&&w.dogs[i].m.asleep<.1f&&
                    w.mind.dog[1-i].fatigue<fatigue-3,"Did not rest while the other played");
        }
    }
    puts("Mid-invitation mood changes at six frame rates OK");
}
void interrupted(){
    for(int when:{0,1,2})for(int who:{0,1}){
        World w(82);
        w.invite(who,Routine::Fetch);
        for(int i=0;i<240&&w.stage<when;i++)w.tick(1/30.f);
        require(w.stage==when,"Missing beat");
        w.carry(who,w.dogs[who].x,w.dogs[who].y-1);
        for(int i=0;i<36;i++)w.tick(.1f);
        require(w.invitation.reply==Reply::Waiting&&w.routine==Routine::Carried&&w.grip==who,"Stale reply");
        w.putDown();w.play(Routine::Feast);
        for(int i=0;i<31;i++)w.tick(.1f);
        require(w.routine==Routine::Feast&&!w.toy.visible,"Old invitation overrode a new activity");
    }
    puts("Carry and feeding preempt every invitation phase OK");
}
void encounters(){
    int asked[2]{},received[2]{},met[2][int(Reply::Count)]{},meetings=0,aborted=0,returned=0;
    int energy[3]{};
    float fastest=10000.f;
    for(int m=0;m<6;m++){
        World w(7313+m*1337);
        w.energy=m%3;w.roaming=m>=3;
        w.place(m%3==0?7.65f:m%3==1?23.6f:47.f,m%3==0?4.51f:14.f,true);
        int last=-1,lastDeclined=-1;
        Reply decision=Reply::Waiting;Routine game=Routine::Roam;
        bool firstBow=false,answerBow=false;
        for(int k=0;k<10*3600;k++){
            auto before=w.routine;int actor=w.leader;
            w.tick(.1f);
            if(w.routine==Routine::Invite){
                if(before!=w.routine){
                    if(last>=0)fastest=min(fastest,(k-last)*.1f);
                    last=k;decision=Reply::Waiting;firstBow=answerBow=false;
                    asked[w.leader]++;energy[m%3]++;
                    if(w.leader==lastDeclined)returned++;
                    lastDeclined=-1;
                    game=w.invitation.game;
                }
                require(w.age<21.5f,"Invitation stalled");
                require(w.grip<0&&w.dogs[0].m.rise==0&&w.dogs[1].m.rise==0,"Invalid locomotion");
                if(w.stage==1&&w.dogs[w.leader].m.bow>.62f)firstBow=true;
                if(w.stage==2&&w.dogs[1-w.leader].m.bow>.57f)answerBow=true;
                if(w.invitation.reply==Reply::Waiting)continue;
                require(firstBow,"Response before bow");
                if(decision!=Reply::Waiting)require(w.invitation.reply==decision,"Decision changed every frame");
                else{
                    decision=w.invitation.reply;
                    meetings++;received[1-w.leader]++;
                    met[1-w.leader][int(decision)]++;
                }
            }else if(before==Routine::Invite){
                if(decision==Reply::Waiting){aborted++;continue;}
                if(!joined(decision)){
                    require(w.routine==Routine::Roam&&w.friendship.space>6.f,"Forced game after refusal");
                    lastDeclined=1-actor;
                }else if(decision==Reply::Stroll)require(w.routine==Routine::Walk&&w.leader!=actor,"Didn't follow their suggestion");
                else require(w.routine==game&&answerBow,"Game without mutual play bows");
                require(w.invitation.reply==Reply::Waiting,"Response leaked to new activity");
            }
        }
    }
    printf("6h spontaneous invitations: %d + %d, answers %d, interrupted %d, later initiated by decliner %d, closest %.1fs\n",
           asked[0],asked[1],meetings,aborted,returned,fastest);
    for(int i:{0,1}){
        printf("receiver %d (yes, hesitant, walk, turn away, sleep, occupied)",i);
        for(int j=1;j<int(Reply::Count);++j)printf(" %d",met[i][j]);
        puts("");
        require(asked[i]>30&&received[i]>30,"One-sided");
    }
    printf("Quiet / normal / lively: %d / %d / %d\n",energy[0],energy[1],energy[2]);
    for(int r=1;r<int(Reply::Count);r++)require(met[0][r]+met[1][r]>0,"Unreachable response");
    require(energy[2]>energy[0]&&fastest>=19&&returned>=4&&aborted<3,"Invitation frequency");
}
}
int main(){
    try{choices();lateChoice();interrupted();encounters();puts("Social checks OK");}
    catch(const std::exception& e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}
}

