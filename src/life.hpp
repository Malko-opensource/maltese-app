#pragma once
#include "pose.hpp"
#include "social.hpp"
#include "sound.hpp"
#include "places.hpp"
namespace pups {
// Lengths are measured in pet space. The display scale and the monitor origin
// deliberately never enter the decision logic.
enum class Idle {Watch,Scent,Sit,Scratch,Stretch,Rest,Listen,Shake,Roll,Yawn,Groom,Dig,Sneeze,Peek};
constexpr float dogScale(int i){return i?1.084f:1.f;}
struct Plan {
    float x=0,y=0,speed=0;
    float yaw=0,face=0,pitch=0,tilt=0;
    float sit=0,down=0,sniff=0,bow=0,wave=0,belly=0,scratch=0;
    float nap=0,shake=0,stretch=0,lean=0;
    float perch=0,dip=0,sway=0,surprise=0,reach=0,paw=0;
    float eat=0,meal=0,food=0,lick=0,sip=0,chew=0,swallow=0;
    float brace=0,shakePaw=0;
    float offer=0,high=0,reachOut=0,sideLook=0,beckon=0;
    float wink=0,worry=0,sulk=0,squeeze=0,yawn=0,shine=0,blush=0,happy=0;
    float tuck=0,rise=0,openArms=0,wrist=0,dig=0,groom=0;
    float joy=0,wag=.37f,blink=0,smile=0,ears=.13f,glow=0,hold=0;
};
struct Footplant {
    bool planted=false,lifted=false;
    Vec anchor,offset;
};
struct Dog {
    // A gesture has one observer and can trigger one delayed response.
    Idle noticed=Idle::Watch;
    float response=0;
    bool signaled=false;
    Footplant contact[4];
    float headingVelocity=0,lookVelocity=0,tiltVelocity=0,pitchVelocity=0;
    Motion m;
    float x=0,y=0,vx=0,vy=0;
    float height=0,vertical=0,skid=0,impact=0,hop=-1,pet=0,giggle=0;
    float nextBlink=2,lid=0,twice=0,heart=0,ear=0,earSpeed=0;
    float targetX=0,targetY=0,wait=0,until=0;
    float direction=1,pause=0;
    Idle idle=Idle::Watch,last=Idle::Watch;
    bool held=false,catnap=false;
    float leaveAlone=0;
};
struct Ball {
    float x=0,y=0,h=0,dx=0,dh=0,rotation=0,size=0,stop=0;
    bool visible=false;
    int mesh=2,mouth=-1,passes=0;
    float link=0;
    float flaps=0;
};
// The pointer games are opt-in. Only the current gesture survives an input
// frame. They never enter the automatic choice table or the saved profile.
enum class MouseGame { Follow,Tug,Treat,Paw,Sit,Roll };
struct MousePlay {
    MouseGame game=MouseGame::Follow;
    bool cue=false,nearNose=false,holding=false,eaten=false;
    float x=0,y=0,settle=0,closeTime=0,away=0;
    float dx=0,dy=0,pull=0,spring=0,effort=0,jerk=0;
    float fromX=0,fromY=0;
};
struct World {
    MousePlay hand;
    bool playing()const{return routine==Routine::Mouse;}
    bool playing(MouseGame g)const{return playing()&&hand.game==g;}
    void mouseGame(MouseGame g,int who);
    void stopMouse();
    void mouseTap(int i,bool onPaw=false);
    bool takeRing(float centerX=-1.f,float centerY=-1.f);
    void releaseRing();
    bool overDesktop()const{return mouseX>=0&&mouseX<w&&mouseY>=0&&mouseY<h;}

    Random random;
    Mind mind;
    Sounds sounds;
    Invitation invitation;
    Friendship friendship;
    int worn[2][2]{};
    bool adorned(int i)const{return party||worn[i][0]||worn[i][1];}
    Forecast forecast()const{return mind.forecast(energy,frequency);}
    float w=22,h=14,floor=13.54f;
    int energy=1; // 0 quiet, 1 normal, 2 lively
    int frequency=1; // 0 only by request, 1 occasionally, 2 often
    bool echo=false;
    bool party=false,roaming=false;
    Dog dogs[2];
    Ball toy;
    Routine routine=Routine::Welcome;
    float now=0,age=0,time=0,anchor=0,lane=0,dir=1;
    float aim[2]{},turnPoint=0,mark=0,duration=0;
    int stage=0,left=0,leader=0,grip=-1;
    float mouseX=-1000,mouseY=-1000,lastMove=-100,grabX=0,grabY=0;
    explicit World(uint32_t seed=83):random{seed?seed:17}{
        dogs[1].m.id=1;dogs[0].m.smile=1;dogs[1].m.wag=.28f;
        for(int i=0;i<2;++i){
            dogs[i].nextBlink=random.f(1.18f,4.1f);
            dogs[i].m.yaw=i?-.41f:.41f;
            dogs[i].m.look=i?.23f:-.23f;
            dogs[i].m.tailTime=1.17f+i*2.3f;
        }
        sounds.dice.seed^=seed;
        if(!sounds.dice.seed)sounds.dice.seed=1;
        sounds.footDice.seed^=seed;
        if(!sounds.footDice.seed)sounds.footDice.seed=1;
        for(float& t:friendship.check)t=random.f(4.1f,14.6f);
        place(w,h,true);
    }
    float safe(float x,float pad=1.82f)const{
        float p=min(w*.49f,pad);
        return std::clamp(x,p,w-p);
    }
    float ground(float y)const{return std::clamp(y,min(3.78f,floor),floor);}
    float span()const{return min(2.67f,max(1.42f,w-3.21f));}
    void place(float width,float height,bool reset=false);
    void play(Routine mode,int who=-1,bool manual=true);
    void invite(int who,Routine game);
    void tap(int i);
    void point(float x,float y);
    void carry(int i,float x,float y);
    void putDown();
    void tick(float dt);
    void startHop(int i,float height=.36f);
    void affection(int i);
    float closestX(int i)const{return dogs[i].x;}
private:
    void stepTime(float dt);
    void plan(Plan (&g)[2],float dt);
    void move(int i,const Plan& p,float dt);
    void plant(int i,float dt);
    void observe(Plan (&p)[2],float dt);
    void actIdle(int i,Plan& p,float dt);
    void pair(Plan (&p)[2],float gap,float yaw,float speed=2.15f);
    bool arrived(float accuracy=.16f)const;
    void next(){stage++;time=0;}
    void choose();
    bool considerPlay(float dt);
    void interact(Plan (&p)[2],float dt);
    void settleReply();
    void launch();
    void returnBall(Plan (&p)[2],float dt);
    void live(float dt);
    void episode(Plan (&p)[2],float dt);
    void mousePlan(Plan (&g)[2],float dt);
    void outing(Plan (&g)[2],float dt);
    Idle idleFor(int i);
    void stroll();
    void emote(int i,Plan& p,float dt);
};
}

