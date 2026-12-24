#pragma once
#include "graphics.hpp"
#include "places.hpp"
namespace pups {
// The menu accepts user input only. It has no link to the simulation.
enum Command : int {
    NoCmd,Close,Fetch,Greet,Hide,Pause,Exit,NextMonitor,Roam,Pass,OnTop,
    Small,Medium,Large,Huge,Quiet,Normal,Lively,Feed,Water,Walk,Rise,
    ClosetTab,PlayTab,MouseTab,ScenesTab,OptionsTab,Maltese,Retriever,Head0,Head1,Head2,Head3,Head4,Head5,
    Neck0,Neck1,Neck2,Neck3,Surprise,ClearLook,UseEffects,Economy,
    SoundOff,SoundLow,SoundMid,SoundHigh,ToggleSound,SoftSound,NaturalSound,
    ToGarden,ToRain,ToSnow,ToCinema,ToStars,ToTrain,ManualOnly,Sometimes,Often,
    MouseFollow,MouseTug,MouseTreat,MousePaw,MouseSit,MouseRoll,GoToMouse
};
struct Preferences{
    int size=1,energy=1,volume=1,frequency=1;
    bool muted=false,natural=false;
    int sound()const{return muted?0:volume;}
    int outfit[2][2]{};
    bool pass=false,roam=false,onTop=true,effects=true,economy=false;
};
struct Panel {
    static constexpr int W=410,H=616;
    struct Action{
        Command command;
        int x,y,w,h;
        bool hit(float px,float py)const{return px>=x&&py>=y&&px<x+w&&py<y+h;}
    };
    std::vector<Action> buttons;
    Command hover=NoCmd,down=NoCmd,focus=NoCmd,tab=ClosetTab;
    int choosing=0;
    Image art[2],samples[2][10],scenes[placeCount],tricks[2][6],content;
    float scale=1;
    void thumbnails(Graphics&,const Model&,const Preferences&);
    void draw(const Preferences&,bool paused,bool hidden);
    Command hit(int x,int y)const;
    void focusNext(int dir);
};
}

