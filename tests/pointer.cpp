#include "../src/scenery.hpp"
#include <cstdio>
using namespace pups;
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void pixels(const Image& p){
    int count=0;
    require(!p.get(0,0)&&!p.get(p.w-1,p.h-1),"Rectangular click trap");
    for(auto v:p.pixels){
        unsigned a=v>>24;
        require((v&255)<=a&&((v>>8)&255)<=a&&((v>>16)&255)<=a,"Premultiplication");
        count+=a>8;
    }
    require(count>3,"Empty painted target");
}
static void test(const Model& model){
    MouseArt art;
    int runs=0,checks=0;
    for(float u:{45.f,71.f,134.f,223.f})
    for(int i:{0,1})for(int flip:{0,1})for(int k=0;k<6;k++){
        World w(7545+11*i+19*k+flip);
        w.place(10,6,true);
        w.point(4.6f,2.f);
        if(flip)std::swap(w.dogs[0].x,w.dogs[1].x);
        if(flip)w.worn[i][0]=3;
        w.mouseGame(MouseGame(k),i);
        auto draw=[&](bool fx=true){
            Landmarks points;
            for(int n=0;n<2;n++)points.update(w,n,solve(model,w.dogs[n].m));
            art.draw(w,points,u,fx);
            if(art.shown)pixels(art.detail);
            if(art.canGrab){
                pixels(art.handle);
                require(art.handle.get(art.handle.w/2,art.handle.h/2)>>24,"Missing click center");
                require(art.hx>=0&&art.hy>=0&&art.hx+art.handle.w<=w.w*u+2&&art.hy+art.handle.h<=w.h*u+2,"Offscreen grip");
            }
            checks++;
        };
        for(int j=0;j<95&&(w.stage==0||w.time<.94f);j++)w.tick(.053f);
        if(k==0)w.point(4.7f,1.49f);
        draw();
        require(art.canGrab==(k==1||k==3),"Hit mask on wrong game");
        if(k==0){draw(false);require(!art.shown&&!art.canGrab,"Follow effects off");}
        if(k==1){
            w.point(art.handleX,art.handleY);
            require(w.takeRing(),"Unreachable ring");
            for(int j=0;j<6;j++){
                w.point(w.hand.fromX+w.dir*(j%2?3.f:-2.f),w.hand.fromY+(j%3-1)*2.f);
                w.tick(.081f);draw(j%2);
                require(art.canGrab&&art.shown,"Missing tension response");
            }
            w.releaseRing();w.tick(.083f);draw();require(!art.canGrab,"Still clickable");
        }else if(k==2){
            w.point(art.noseX+2,art.noseY);
            require(!art.closeToNose(w),"Loose treat trigger");
            for(int j=0;j<17&&w.stage==1;j++){
                w.point(art.noseX,art.noseY);
                w.hand.nearNose=art.closeToNose(w);
                w.tick(.0167f);draw(false);
            }
            require(w.stage==3,"No contact at muzzle");
            w.tick(.326f);require(w.hand.eaten,"No bite");
        }else if(k==3){
            require(art.pawX-art.handleX==0&&art.pawY-art.handleY==0,"Handle not centered on paw");
            w.point(art.pawX+.849f,art.pawY);require(!art.touchesPaw(w),"Distant paw");
            w.point(art.pawX,art.pawY);require(art.touchesPaw(w),"Failed to hit paw");
            w.mouseTap(i,art.touchesPaw(w));w.tick(.102f);draw();
            require(!art.canGrab&&w.stage==2,"Did not greet");
        }else if(k>=4){
            w.mouseTap(i);w.tick(.125f);
            for(int j=0;j<400&&w.stage==2;j++)w.tick(1/60.f);
            require(w.stage==3,"Missed cookie");w.tick(.167f);draw(false);require(art.shown,"No cookie");
        }
        w.stopMouse();draw();require(!art.canGrab&&!art.shown,"Stale input layer");runs++;
    }
    printf("%d interactive overlays, %d frame checks, contacts and premultiplied alpha OK\n",runs,checks);
}
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        auto data=resource(101);Model model;model.read(data.data,data.size);
        test(model);
    }catch(const std::exception& e){
        fprintf(stderr,"FAIL: %s\n",e.what());CoUninitialize();return 1;
    }
    CoUninitialize();
}
