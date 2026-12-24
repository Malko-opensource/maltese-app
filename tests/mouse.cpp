#include "../src/life.hpp"
#include <cstdio>
using namespace pups;
static int gameIndex,dogId,scenario,fps;
static void check(bool ok,const char* label){
    if(!ok){
        fprintf(stderr,"Game %d / dog %d / layout %d / %d fps: %s\n",gameIndex,dogId,scenario,fps,label);
        throw std::runtime_error(label);
    }
}
static void exercise(){
    int trials=0;
    for(int hz:{9,15,24,30,50,60,75,100,144}){
        fps=hz;float dt=1.f/hz;
        for(int layout=0;layout<5;layout++)for(int actor:{0,1})for(int k=0;k<6;k++){
            gameIndex=k;dogId=actor;scenario=layout;
            MouseGame game=MouseGame(k);
            World w(3371+actor+71*layout+k*101);
            w.place(layout==1?7.65f:layout==4?32.f:18.f,layout==1?4.51f:11.f,true);
            if(layout==2||layout==4)std::swap(w.dogs[0].x,w.dogs[1].x);
            if(layout==3)w.roaming=true;
            auto& d=w.dogs[actor];
            if(layout==4){
                w.worn[actor][0]=1;w.worn[actor][1]=2;
                w.dogs[0].x=2.1f;w.dogs[1].x=1.88f;
                w.dogs[actor].y=5.f;
            }
            w.point(w.w*.35f,w.h*.41f);w.mouseGame(game,actor);
            check(w.playing(game)&&w.leader==actor,"Wrong selection");
            check(!w.toy.visible&&w.grip<0,"Previous activity still live");
            check(!w.takeRing(),"Invisible handle accepted press");
            if(game==MouseGame::Sit||game==MouseGame::Roll)w.mouseTap(actor);
            float hunger=w.mind.dog[actor].hunger;
            bool touch=false,spent=false;float peak=0,grip=0;
            int bites=0,swishes=0;
            for(int j=0;j<23*hz&&w.playing();j++){
                float at=j*dt;
                if(k==0&&at<4.12f)w.point((.5f+.37f*sinf(at*1.14f))*w.w,(.42f+.22f*cosf(at))*w.h);
                if(w.stage==1&&w.time>.742f&&!touch){
                    if(k==1){
                        w.point(d.x+w.dir*1.12f,d.y-.85f);
                        check(w.takeRing(),"Visible handle declined press");
                        check(w.hand.holding,"No tug capture");
                    }else if(k==2){
                        check(w.mind.dog[actor].hunger>=hunger,"Free treat before contact");
                        if(layout%2)w.mouseTap(actor);else w.hand.nearNose=true;
                    }else if(k==3){
                        check(d.m.shakePaw*w.dir>.75f,"No visible front paw");
                        w.mouseTap(actor,false);
                        check(!w.hand.cue,"Missed paw triggered");
                        w.mouseTap(actor,true);
                    }
                    touch=true;
                }
                if(k==1&&w.hand.holding){
                    w.point(w.hand.fromX+w.dir*(1.48f+.47f*sinf(w.time*13)),w.hand.fromY+1.02f*sinf(w.time*6));
                    grip=max(grip,w.hand.pull);
                    if(w.time>1.59f){w.releaseRing();check(!w.hand.holding,"Sticky ring");}
                }
                w.tick(dt);
                for(int n=0;n<w.sounds.count;n++){
                    auto& cue=w.sounds.cues[n];
                    if(cue.fx==Fx::Bite||cue.fx==Fx::Crunch)bites++;
                    if(cue.fx==Fx::Brush)swishes++;
                }
                check(w.sounds.count<6,"Crowded sound");
                check(!w.toy.visible&&w.grip<0,"Carry or fetch leaked");
                check(w.mind.dog[actor].hunger>=0,"Negative hunger");
                if(w.hand.eaten)spent=true;
                for(auto& pet:w.dogs){
                    check(pet.x>=1.45f&&pet.x<=w.w-1.45f&&pet.y<=w.floor+.001f,"Exceeded work area");
                    check(pet.m.rise<=.0001f&&pet.m.perch<.001f,"Unrequested upright rig");
                    check(std::isfinite(pet.m.pitch+pet.m.look+pet.m.tilt+pet.m.speed),"Non-finite pose");
                }
                if(k==0)peak=max(peak,d.m.speed);
                if(k==4&&w.stage==2)peak=max(peak,d.m.sit);
                if(k==5&&w.stage==2)peak=max(peak,d.m.belly);
            }
            check(!w.playing()&&w.routine==Routine::Roam,"Did not release control");
            check(!w.hand.cue&&!w.hand.holding&&!w.hand.eaten,"Gesture persisted");
            if(k==0)check(peak>1.1f,"Did not follow");
            if(k==1)check(grip>.9f&&swishes>0,"No resistance or brushing");
            if(k>=2){
                check(spent&&bites==1,"Missing or duplicate treat");
                check(w.mind.dog[actor].hunger<hunger-3.f,"No sense of reward");
            }else check(!spent&&!bites,"Unexpected snack");
            if(k>=4)check(peak>.86f,"Did not do the trick");
            trials++;
        }
    }
    printf("%d mouse sessions, both dogs and 9 frame rates OK\n",trials);
}
static void interruptions(){
    for(int who:{0,1})for(int game=0;game<6;game++){
        World w(62+who);
        w.point(5,6);
        w.mouseGame(MouseGame(game),who);
        for(int j=0;j<35;j++)w.tick(.08f);
        if(game==1)check(w.takeRing(),"Grab before interruption");
        if(game==2)w.mouseTap(who);
        if(game==3)w.mouseTap(who,true);
        w.tick(.1f);
        float hunger=w.mind.dog[who].hunger;
        w.carry(who,5,6);
        check(!w.playing()&&w.grip==who&&!w.hand.holding,"Drag while playing");
        w.putDown();
        for(int j=0;j<16;j++)w.tick(.07f);
        check(w.mind.dog[who].hunger>=hunger,"Cancelled snack delivered");
        w.mouseGame(MouseGame(game),who);
        w.play(Routine::Rain,1-who);w.tick(.1f);
        check(!w.playing()&&!w.hand.holding&&!w.hand.cue,"Did not switch to rain");
        w.mouseGame(MouseGame(game),who);
        w.place(8,6);check(!w.playing(),"Resize retained pointer");
        w.mouseGame(MouseGame(game),who);
        w.point(-15,-14);
        for(int j=0;j<25;j++)w.tick(.15f);
        check(!w.playing(),"Stayed active off monitor");
        check(w.forecast().chance(Routine::Mouse)==0,"Automatic pointer control");
    }
    puts("Carry, change of scene, resize and monitor departure OK");
}
int main(){
    try{exercise();interruptions();}
    catch(...){return 1;}
}
