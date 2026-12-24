#pragma once
#include "mind.hpp"

namespace pups {
enum class Reply { Waiting, Play, WarmUp, Stroll, Space, Doze, Busy, Count };
constexpr bool joined(Reply r){return r==Reply::Play||r==Reply::WarmUp||r==Reply::Stroll;}

// No future scene is selected in advance. The responder evaluates its own
// current needs once it has noticed the invitation, with a single random draw.
struct Response {
    float play,warmUp,stroll,space,doze,busy;
    Reply draw(float u)const{
        if((u-=play)<0)return Reply::Play;
        if((u-=warmUp)<0)return Reply::WarmUp;
        if((u-=stroll)<0)return Reply::Stroll;
        if((u-=space)<0)return Reply::Space;
        if((u-=doze)<0)return Reply::Doze;
        return Reply::Busy;
    }
};
inline Response responseTo(const Mind& m,int i,float focus,bool lying,int energy){
    const auto& n=m.dog[i];
    float tired=step(23,70,n.fatigue);
    float sleepy=max(tired,lying?.72f:0.f);
    float urgent=step(46,78,max(n.thirst,n.hunger));
    float stressed=max(step(9,49,n.grump),.85f*step(12,50,n.anxiety));
    float playful=step(12,68,n.exercise);
    float cheerful=step(40,87,n.joy);
    float curious=step(17,70,n.explore);
    float social=step(16,67,n.lonely);
    float trust=sat(m.bond*.01f);
    float easeOff=max(max(.94f*stressed,sq(sleepy)),urgent);
    float eager=sat(.093f+.283f*playful+.274f*cheerful+.159f*social+
                 .208f*trust+(i?.081f:0.f)+(energy-1)*.083f);
    float game=min(.974f,eager)*(1-.74f*focus)*(1-easeOff)*(1-.47f*sleepy);
    float shy=sat(.12f+.54f*focus+.23f*(1-playful)+.31f*stressed+
                  .28f*sleepy+.14f*(1-trust));
    // Affection or a good scent can make a gentle walk more appealing
    // than a chase. A dog in real need of food, rest or space won't go.
    float walk=(1-game)*(.084f+.441f*curious+.26f*social+.11f*trust)*
               (1-easeOff)*(1-.55f*focus);
    float no=max(0.f,1-game-walk);
    float nap=no*sat(.88f*sleepy+.12f*float(lying)+.15f*tired)*(1-.74f*stressed);
    float turn=(no-nap)*sat(.25f+.91f*stressed+.067f*urgent+.12f*(1-cheerful)-.12f*focus);
    return {game*(1-shy),game*shy,walk,turn,nap,max(0.f,no-nap-turn)};
}
struct Invitation {
    Routine game=Routine::Dash;
    Reply reply=Reply::Waiting;
    float notice=.35f,focus=0,anchor=0;
    bool lying=false,shy=false;
};
struct Friendship {
    // Each dog's own clock advances in unoccupied time. After declining, the
    // listener may return on its own terms when it feels better.
    float check[2]{},reconnect[2]{};
    float space=0;
};
}

