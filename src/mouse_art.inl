// Included in scenery.cpp to share premultiplied, antialiased drawing and
// atlas loading. Positive vertical coordinates point up inside a Canvas.
bool MouseArt::closeToNose(const World& w)const{
    if(!w.playing(MouseGame::Treat)||w.stage!=1||!shown||!w.overDesktop())return false;
    float r=.411f*dogScale(w.leader);
    return min(hypotf(w.mouseX-noseX,w.mouseY-noseY),
               hypotf(w.mouseX-lipX,w.mouseY-lipY))<r;
}
bool MouseArt::touchesPaw(const World& w)const{
    return canGrab&&w.playing(MouseGame::Paw)&&w.stage==1&&
           hypotf(w.mouseX-pawX,w.mouseY-pawY)<.432f*dogScale(w.leader);
}
void MouseArt::draw(const World& w,const Landmarks& m,float unit,bool effects){
    shown=canGrab=false;
    if(!w.playing())return;
    int id=w.leader;
    auto& hand=w.hand;
    float t=w.time,s=w.dir,f=dogScale(id);
    // The original ball anchor is below the muzzle by one ball radius.
    auto lips=lerp(m.nose[id],m.mouth[id],.385f);
    lipX=w.anchor+lips.x;lipY=w.lane-lips.h;
    noseX=w.anchor+m.nose[id].x;noseY=w.lane-m.nose[id].h;
    pawX=w.anchor+m.hand[id].x;pawY=w.lane-m.hand[id].h;
    auto layer=[&](float cx,float cy,float width,float height){
        int rw=int(ceilf(unit*width*.5f)),rh=int(ceilf(unit*height*.5f));
        detail.reset(2*rw,2*rh);detail.clear();
        x=int(lroundf(cx*unit))-rw;
        y=int(lroundf(cy*unit))-rh;
        shown=true;
        return Canvas{detail,toys,unit,rh/unit};
    };
    auto knob=[&](float cx,float cy,float radius,bool hit){
        int r=int(ceilf(unit*radius));
        handle.reset(2*r,2*r);handle.clear();
        hx=int(lroundf(cx*unit))-r;hy=int(lroundf(cy*unit))-r;
        handleX=cx;handleY=cy;canGrab=hit;
        Canvas c{handle,toys,unit,r/unit};
        // Alpha 1 fills the hole for Win32 hit testing, while the rectangle
        // around the grip remains truly transparent to other applications.
        if(hit)c.dot(0,0,radius*.874f,0xffffff,1.f/255.f);
        return c;
    };
    if(w.playing(MouseGame::Follow)){
        if(!effects||!w.overDesktop())return;
        float a=1-step(.14f,.63f,w.now-w.lastMove);
        if(a<.01f)return;
        auto c=layer(w.mouseX,w.mouseY,1.08f,.99f);
        for(int j=0;j<3;j++){
            float p=fract(w.age*1.26f+j*.33333f),angle=2.2f+j*2.12f;
            float r=.14f+.28f*p;
            c.sparkle(cosf(angle)*r,sinf(angle)*r,.069f,a*sinf(pi*p),0xffb836);
        }
        return;
    }
    if(!toys.w)decode(toys,118);
    if(w.playing(MouseGame::Tug)){
        if(!w.stage)return;
        float size=w.stage==1?step(0,.206f,t):w.stage==3?1-step(1.14f,1.57f,t):1;
        if(size<.01f)return;
        float sway=.057f*sinf(w.age*5.56f);
        // The first end is skinned to the mouth. At the other end we use
        // the original pointer-down location, so head shakes cannot drag
        // the grip out from underneath the mouse.
        float ax=lipX,ay=lipY+.016f;
        float bx=ax+s*1.31f*f,by=ay+.348f+sway;
        if(w.stage==2){
            bx=hand.x+hand.dx;
            by=hand.y+hand.dy;
        }else if(w.stage==3){
            bx+=hand.dx;by+=hand.dy;
        }
        float dx=bx-ax,dy=by-ay;
        float len=hypotf(dx,dy);
        if(len<.69f*f){
            if(len<.024f){dx=s;dy=.17f;len=hypotf(dx,dy);}
            bx=ax+dx*(.69f*f/len);by=ay+dy*(.69f*f/len);
        }
        auto clip=[](float v,float span,float margin){return std::clamp(v,margin,max(margin,span-margin));};
        bx=clip(bx,w.w,.55f);by=clip(by,w.h,.55f);
        bx=mix(ax,bx,size);by=mix(ay,by,size);
        dx=bx-ax;dy=by-ay;
        auto c=layer(.5f*(ax+bx),.5f*(ay+by),fabsf(dx)+1.54f,fabsf(dy)+1.65f);
        float angle=atan2f(dy,dx);
        float ux=cosf(angle),uy=sinf(angle);
        float r=.838f*f*size;
        float cx=-.5f*dx,cy=.5f*dy;
        float travel=max(.001f,hypotf(dx,dy)-.326f*r);
        float slack=.206f*(1-sat(hand.pull))*size;
        // Shade the entire cross-section in one pass. The three yarns wind
        // around the tube, so the far end cannot overpaint the near one.
        float dx0=c.px(cx),dy0=c.py(cy);
        float length=travel*unit,radius=.087f*f*size*unit;
        float dip=slack*ux*unit;
        float margin=radius+fabsf(dip)+2.f;
        int x0=max(0,int(min(dx0,dx0+ux*length)-margin));
        int y0=max(0,int(min(dy0,dy0+uy*length)-margin));
        int x1=min(detail.w,int(max(dx0,dx0+ux*length)+margin));
        int y1=min(detail.h,int(max(dy0,dy0+uy*length)+margin));
        float fine=step(8,19,radius);
        for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
            float u=i+.5f-dx0,v=j+.5f-dy0;
            float q=(u*ux+v*uy)/length;
            if(q<0||q>1)continue;
            float a=(-u*uy+v*ux-4*dip*q*(1-q))/radius;
            if(fabsf(a)>1.34f)continue;
            float phase=12*q+.288f*a;
            float rib=fract(phase);
            int strand=(int(floorf(phase))+12)%3;
            float round=4*rib*(1-rib);
            float width=.881f+.126f*round;
            float edge=sat(.5f+radius*(width-fabsf(a)));
            if(edge<.001f)continue;
            constexpr uint32_t yarn[]={0xff7845,0xffe2a0,0xffb03a};
            float normal=a*std::copysign(1.f,ux);
            float light=sat(.802f+.194f*round-.2f*normal-.17f*a*a);
            uint32_t shade=scalePixel(yarn[strand],int(256*light));
            shade=blendPixel(shade,0xfffbe4,int(256*sat(.63f-3.29f*fabsf(normal+.382f))*
                                            (.47f+.29f*fine)*round));
            paint(detail.at(i,j),scalePixel(0xff000000|shade,int(256*edge)));
        }
        c.sprite(Knot,cx,cy,.293f*size*f,angle*.44f);
        bool grab=w.stage==1&&t>=.18f;
        if(grab||hand.holding){
            auto h=knob(bx,by,.481f*f,true);
            h.sprite(Ring,0,0,r,angle);
        }else c.sprite(Ring,-cx,-cy,r,angle);
        if(effects&&grab){
            float a=.54f+.38f*cosf(5.66f*t);
            c.sparkle(-cx+.337f*s,-cy+.309f,.113f,a);
            c.sparkle(-cx+.437f*s,-cy+.131f,.066f,a);
        }
        return;
    }
    bool treat=w.playing(MouseGame::Treat);
    if((w.stage<=1&&treat)||w.stage==3){
        if(w.stage==3&&t>.84f)return;
        if(w.stage<3&&!w.overDesktop())return;
        float q=w.stage==3?step(.002f,.289f,t):0;
        float px=w.stage==3?hand.fromX:w.mouseX;
        float py=w.stage==3?hand.fromY:w.mouseY;
        float centerX=mix(px,lipX,q),centerY=mix(py,lipY,q)-.23f*sinf(pi*q);
        float bite=w.stage==3?step(.236f,.383f,t):0;
        float appear=treat?step(.0f,.18f,w.age):step(.0f,.125f,t);
        auto c=layer(centerX,centerY,1.57f,1.54f);
        float size=(treat?.59f:.516f)*f*appear*(1-bite);
        float tilt=(1-q)*(treat?-.36f+.105f*sinf(w.age*4.16f):-.28f*s);
        c.sprite(treat?Biscuit:Cookie,0,0,size,tilt);
        if(effects&&w.stage<3){
            c.sparkle(.276f,.201f,.085f,.76f+.21f*cosf(w.age*8.21f));
            c.sparkle(-.279f,-.17f,.051f);
        }
        if(effects&&w.stage==3&&t>.284f){
            float p=step(.284f,.84f,t);
            for(int j=0;j<7;j++){
                float x=(j%2?1.f:-1.f)*(.056f+p*(.22f+.121f*sinf(j*2.11f)));
                float height=p*(.316f+.212f*cosf(j*3.32f))-.92f*p*p;
                c.dot(x,height,.034f-.014f*p,j%3?0xffbd58:0xffe6b2,1-p);
            }
        }
        return;
    }
    if(w.playing(MouseGame::Paw)&&w.stage>0){
        if(w.stage==1&&t>=.438f){
            auto h=knob(pawX,pawY,.487f*f,true);
            float r=(.289f+.036f*sinf(t*6.93f))*f;
            for(int j=0;j<54;j++){
                float a=tau*j/54;
                h.dot(cosf(a)*r,sinf(a)*r,.028f*f,0xffac4b,.68f);
                h.dot(cosf(a)*r,sinf(a)*r,.016f*f,0xfff6ce,.97f);
            }
            if(effects)h.sparkle(r*.736f,r*.736f,.114f);
        }else if(effects&&w.stage==2&&t<.41f){
            auto c=layer(pawX,pawY,1.66f,1.62f);
            float p=t/.41f;
            for(int j=0;j<7;j++){
                float a=tau*j/7,r=.26f+.37f*p;
                c.sparkle(cosf(a)*r,sinf(a)*r,.087f,1-p,0xffad4c);
            }
        }
        return;
    }
    // A pulse just beside the cheek identifies the dog waiting for a cue.
    if(effects&&w.stage==1){
        auto c=layer(noseX+s*.652f,noseY+.387f,.75f,.75f);
        c.sparkle(0,0,.14f+.031f*cosf(t*5.6f),.88f,0xffac4a);
        c.sparkle(.186f,.168f,.073f,.72f);
    }
}
