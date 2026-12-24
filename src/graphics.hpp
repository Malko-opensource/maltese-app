#pragma once
#include "platform.hpp"
#include "pose.hpp"
#include <memory>

namespace pups {
constexpr float cosElev=.98642f,sinElev=.16424f;
inline float projectUp(Vec at){return at.z*cosElev+at.y*sinElev;}
struct Frame {
    int width,height;
    float unit,ox,oy;
    int x(float u)const{return int(std::lround(ox+unit*u));}
    int y(float h)const{return int(std::lround(oy-unit*h));}
    static Frame pup(float unit){int side=int(ceilf(unit*2.17f));return{2*side,2*side,unit,float(side),2*side-unit*.49f};}
    static Frame toy(float unit,float h,int kind=2){
        float top=kind==11?.821f:kind==12?.412f:.321f;
        int hh=int(ceilf((h+top+.34f)*unit)),ww=int(ceilf(unit*.841f));
        return{ww*2,hh,unit,float(ww),(h+top)*unit};
    }
};
struct Graphics {
    struct Impl;
    std::unique_ptr<Impl> p;
    bool software=false;
    int samples=1;
    explicit Graphics(const Model& model,bool forceSoftware=false);
    ~Graphics();
    Graphics(const Graphics&)=delete;
    Graphics& operator=(const Graphics&)=delete;
    void draw(Image& dest,const Frame&,const Motion&,const Pose&,bool separateBall=false);
    void toy(Image& dest,const Frame&,float height,float rotation,float size=1,int kind=2,float flaps=0);
};
}

