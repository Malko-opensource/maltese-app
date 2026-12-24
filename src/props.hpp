#pragma once
#include "graphics.hpp"
#include "life.hpp"

namespace pups {
// Pass one ball continuously between a free trajectory and either muzzle.
// Both the desktop and the recorder reuse the attachment points of the
// already solved poses. The motion simulation doesn't need a GPU or mesh.
inline Ball presentedToy(const World& w,const Vec (&mouth)[2]){
    Ball ball=w.toy;
    if(!ball.visible||ball.mouth<0||ball.link<=0)return ball;
    int i=ball.mouth;
    const Dog& d=w.dogs[i];
    Vec p=mouth[i]*dogScale(i);
    ball.x=mix(ball.x,d.x+p.x,ball.link);
    ball.h=mix(ball.h,max(.21f,projectUp(p)+d.height),ball.link);
    ball.y=mix(ball.y,d.y,ball.link);
    ball.size=mix(ball.size,.753f*dogScale(i),ball.link);
    return ball;
}
}

