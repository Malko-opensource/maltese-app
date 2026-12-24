#include "../src/graphics.hpp"
#include "../src/props.hpp"
#include <string>
#include <cstdio>
using namespace pups;
struct Review {
    Model m;
    std::unique_ptr<Graphics> gfx;
    explicit Review(bool sw=false){
        Bytes blob=resource(101);m.read(blob.data,blob.size);gfx.reset(new Graphics(m,sw));
    }
    void stamp(Image& image,World& w,int x,int y,float u,bool center=false){
        int top=w.dogs[0].y>=w.dogs[1].y?0:1;
        if(center)x-=int(.5f*(w.dogs[0].x+w.dogs[1].x)*u);
        Image pic;
        Vec mouth[2]{};
        for(int i:{1-top,top}){
            auto& a=w.dogs[i];
            Frame f=Frame::pup(u*dogScale(i));
            Pose pose=solve(m,a.m);
            mouth[i]=pose.ball;
            gfx->draw(pic,f,a.m,pose,w.toy.visible);
            image.over(pic,x+int(a.x*u-f.ox),y+int((a.y-w.floor-a.height)*u-f.oy));
        }
        auto prop=presentedToy(w,mouth);
        if(prop.visible){
            Frame f=Frame::toy(u,prop.h,prop.mesh);
            gfx->toy(pic,f,prop.h,prop.rotation,prop.size,prop.mesh,prop.flaps);
            image.over(pic,x+int(prop.x*u-f.ox),y+int((prop.y-w.floor)*u-f.oy));
        }
    }
    void render(Routine r,int id,float step=.26f,bool party=false){
        const bool close=r==Routine::Snooze||r==Routine::Nuzzle||r==Routine::Welcome||r==Routine::Nap||r==Routine::Trick||(int(r)>=9&&int(r)!=12&&int(r)!=17);
        const int width=close?476:714;
        int count=close?15:20,col=close?3:2;
        int hei=close?266:217;
        Image im(width*col,hei*(count/col));
        im.clear(0xffd3d9e8);
        World w(156);
        w.place(14.f,8.f,true);
        w.party=party;
        for(int i=0;i<2;i++){
            w.dogs[i].x=(close?7.f:9.84f)+(i-.5f)*(r==Routine::Dash?3.82f:2.79f);
            w.dogs[i].y=w.floor-.267f;
        }
        w.play(r);
        if(r==Routine::Trick)w.mark=0;
        printf("\n%d\n",id);
        for(int a=0;a<count;a++){
            int t=int((a?step:.08f)*120+.5f);
            for(int j=0;j<t;j++)w.tick(1.f/120.f);
            printf("t %5.2f stage %d x %5.2f %5.2f heading %5.2f %5.2f ball %5.2f %5.2f\n",w.now,w.stage,w.dogs[0].x,w.dogs[1].x,w.dogs[0].m.yaw,w.dogs[1].m.yaw,w.toy.x,w.toy.h);
            stamp(im,w,(a%col)*width+(close?width/2:0),(a/col+1)*hei-17,close?64.f:50.f,close);
        }
        auto path=L"build/sequence"+std::to_wstring(id)+L".png";im.png(path.c_str());
    }
};
int main(int argc,char**argv){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        int which=argc>1?atoi(argv[1]):-1;
        Review r;
        if(which==-1||which==0)r.render(Routine::Welcome,0,.279f);
        if(which==-1||which==1)r.render(Routine::Nuzzle,1,.334f);
        if(which==-1||which==2)r.render(Routine::Dash,2,.458f);
        if(which==-1||which==3)r.render(Routine::Fetch,3,.317f);
        if(which==-1||which==4)r.render(Routine::Nap,4,.231f);
        if(which==-1||which==5)r.render(Routine::Trick,5,.279f);
        if(which==-1||which==6)r.render(Routine::Snooze,6,.524f);
        if(which==-1||which==7)r.render(Routine::Snooze,7,.524f,true);
        for(int i=9;i<=int(Routine::Rise);i++){
            if(i==int(Routine::Carried))continue;
            if(which==-1||which==i)r.render(Routine(i),i,i==12?.825f:i==17?.77f:i==16?.65f:i==15?.41f:.586f);
        }
    }catch(std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
    CoUninitialize();
}

