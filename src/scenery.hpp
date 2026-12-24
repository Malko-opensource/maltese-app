#pragma once
#include "graphics.hpp"
#include "life.hpp"

namespace pups {
// Project solved bones once. Neither the recorder nor the desktop needs to
// guess where the mouth is after a lean, head turn or an interrupted blink.
struct Landmarks {
    struct Point { float x,h; };
    Point nose[2]{},mouth[2]{},hand[2]{};
    void update(const World& w,int id,const Pose& pose){
        const auto& d=w.dogs[id];
        auto local=[&](Vec p)->Point{
            return {d.x-w.anchor+p.x*dogScale(id),w.lane-d.y+d.height+projectUp(p)*dogScale(id)};
        };
        nose[id]=local(pose.snout);mouth[id]=local(pose.ball);
        hand[id]=local(pose.feet[id==w.left?1:0]);
    }
};

// The larger layer is always transparent to clicks. Only the small ring or
// lifted paw is an additional input target. Pixel positions are in work space.
struct MouseArt {
    Image detail,handle;
    int x=0,y=0,hx=0,hy=0;
    float lipX=0,lipY=0,noseX=0,noseY=0,pawX=0,pawY=0,handleX=0,handleY=0;
    bool shown=false,canGrab=false;
    void draw(const World&,const Landmarks&,float unit,bool effects=true);
    bool closeToNose(const World& w)const;
    bool touchesPaw(const World& w)const;
private:
    Image toys;
};

struct Scenery {
    Image back,front;
    float opacity=0;
    int width()const{return back.w;}
    int height()const{return back.h;}
    bool draw(const World&,const Landmarks&,float unit,bool effects=true);
    // A static contact sheet and the scene selector both use actual poses.
    static void still(Image&,Graphics&,const Model&,int place,float unit,float seconds=-1.f,int lead=-1);
private:
    Image plate,pieces;
    int current=-1;
};
}
