// Render our actual desktop shaders to a neutral preview surface.
// No screen recording or user-desktop data is required.
#include "../src/graphics.hpp"
#include "playmates.hpp"
#include "track.hpp"
#include "pointer_demo.hpp"
#include "../src/props.hpp"
#include "../src/scenery.hpp"
#include <io.h>
#include <fcntl.h>
#include <cstdlib>
#include <iostream>
#include <string>
using namespace pups;
constexpr int W=1280,H=720;
namespace {
uint32_t color(uint32_t a,uint32_t b,float t){
    t=sat(t);uint32_t p=0xff000000;
    for(int k:{0,8,16})
        p|=unsigned(mix(float((a>>k)&255),float((b>>k)&255),t)+.5f)<<k;
    return p;
}
struct Meadow:Image{
    void dot(float x,float y,float rx,float ry,float angle,float blur,int tint,float alpha=1){
        float c=cosf(angle),s=sinf(angle);
        int r=int(max(rx,ry)+2.3f*blur)+1;
        for(int v=max(0,int(y)-r);v<=min(int(y)+r,h-1);v++)
            for(int u=max(0,int(x)-r);u<=min(int(x)+r,w-1);u++){
                float ax=u-x,ay=v-y;
                float d=hypotf((ax*c+ay*s)/rx,(-ax*s+ay*c)/ry);
                float a=alpha*step(blur,-blur,(d-1)*min(rx,ry));
                at(u,v)=color(at(u,v),tint,a);
            }
    }
    void daisy(float x,float y,float r,float b,float twist){
        dot(x,y+.8f*r,r*1.46f,r*.53f,0,r*.57f,0x659673,.178f);
        for(int j=0;j<7;j++){
            float theta=tau*j/7+twist;
            dot(x+cosf(theta)*r*.64f,y+sinf(theta)*r*.532f,.522f*r,.326f*r,theta,b,0xfffcef,.97f);
        }
        dot(x,y,r*.377f,r*.339f,.014f,b,0xffbb4d);
        dot(x-.092f*r,y-.066f*r,r*.174f,r*.115f,.313f,b,0xffde72);
    }
    Meadow(bool warm=false):Image(W,H){
        Random r{874};
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            float u=float(x)/w,v=float(y)/h;
            float bg=light(u,v);
            uint32_t sky=color(warm?0xffd3b7:0x9fdddb,warm?0xffeed2:0xfbf6ce,step(.0f,.604f,v));
            float ground=.53f-.109f*cosf(u*5.31f-.19f);
            uint32_t rear=color(0x95c99a,0xc9df9c,u);
            uint32_t front=color(0xd5e9af,warm?0xffdf9b:0xc0dc94,step(.57f,1.27f,v));
            float frontH=.621f+.028f*sinf(4.83f*u+.4f)-.137f*u*u;
            if(warm)front=color(0xffefbd,0xffcc9f,step(.57f,1.31f,v));
            int tone=color(sky,rear,step(ground-.037f,ground+.036f,v));
            tone=color(tone,front,step(frontH-.029f,frontH+.026f,v));
            at(x,y)=color(tone,0xfff8db,bg);
        }
        dot(1068,149,75,75,0,19,0xfff3ba,.78f);
        for(auto p:{Vec{107,197,71},Vec{985,184,39},Vec{1213,303,71}}){
            dot(p.x,p.y,p.z*1.47f,p.z*.44f,.01f,14,0xfffff3,.73f);
            dot(p.x-p.z*.42f,p.y-p.z*.32f,p.z*.63f,p.z*.57f,.01f,12,0xfffff3,.81f);
            dot(p.x+p.z*.38f,p.y-p.z*.33f,p.z*.706f,p.z*.699f,.01f,11,0xfffff3,.83f);
        }
        for(int i=0;i<119;i++){
            float rad=r.f(2.3f,14.f);
            dot(r.f(-2,w+12),r.f(80,494),rad,rad,0,rad*.79f,0xffffef,r.f(.08f,.47f));
        }
        for(int i=0;i<173;i++){
            float x=r.f(-2.f,w+2.f),y=r.f(447,725);
            if(x<231||x>w-241||y>655){
                float len=r.f(4.f,19.f);
                dot(x,y,len*.32f,len*.47f,r.f(-.71f,.81f),2.5f,
                    r.pick(3)?0x99b86e:0xfff9db,r.f(.22f,.52f));
            }
        }
        for(auto p:{Vec{48,615,17},Vec{159,542,10},Vec{192,662,22},Vec{1154,579,24},Vec{1211,523,13},
                    Vec{1021,690,12},Vec{86,462,8},Vec{245,470,7},Vec{1188,704,37},Vec{20,714,51}}){
            daisy(p.x,p.y,p.z,p.z>30?5.f:p.z<13?2.5f:1.34f,r.f(-1,1));
        }
        for(auto& p:pixels){
            float a=r.f(-.012f,.012f);p=color(p,a>0?0xffffff:0x614d55,fabsf(a));
        }
    }
    static float light(float u,float v){
        return .14f+.19f*expf(-sq((u-.26f)/.315f)-sq((v-.24f)/.55f))+
               .27f*expf(-sq((u-.51f)/.362f)-sq((v-.862f)/.189f));
    }
};
struct Movie {
    Track audio;
    Model model;
    std::unique_ptr<Graphics> gpu;
    Image pic;
    Scenery scenery;
    Movie(){
        auto data=resource(101);model.read(data.data,data.size);
        gpu=std::make_unique<Graphics>(model);
    }
    void stamp(Image& img,World& w,float u,float focus,float floor,PointerDemo* mouse=nullptr){
        int front=w.dogs[0].y>=w.dogs[1].y?0:1;
        float x=.5f*W-u*focus;
        Pose solved[]={solve(model,w.dogs[0].m),solve(model,w.dogs[1].m)};
        Vec mouth[2]{};
        Landmarks marks;
        for(int i=0;i<2;i++)marks.update(w,i,solved[i]);
        bool visible=scenery.draw(w,marks,u);
        auto insert=[&](Image& layer){
            int opacity=int(scenery.opacity*256);
            if(opacity<256)for(auto& p:layer.pixels){
                auto lo=(((p&0x00ff00ff)*opacity+0x800080)>>8)&0x00ff00ff;
                auto hi=(((p>>8&0x00ff00ff)*opacity+0x800080)>>8)&0x00ff00ff;
                p=lo|(hi<<8);
            }
            img.over(layer,int(lroundf(x+w.anchor*u-.5f*layer.w)),int(lroundf(floor+(w.lane-w.floor-placeTop)*u)));
        };
        if(visible)insert(scenery.back);
        for(int id:{1-front,front}){
            const auto& d=w.dogs[id];
            Frame f=Frame::pup(u*dogScale(id));
            const auto& rig=solved[id];
            mouth[id]=rig.ball;
            gpu->draw(pic,f,d.m,rig,true);
            img.over(pic,int(lroundf(x+d.x*u-f.ox)),int(lroundf(floor+(d.y-d.height-w.floor)*u-f.oy)));
        }
        if(visible)insert(scenery.front);
        if(mouse){
            auto& art=mouse->art;
            art.draw(w,marks,u);
            int ox=int(lroundf(x)),oy=int(lroundf(floor-w.floor*u));
            if(art.shown)img.over(art.detail,ox+art.x,oy+art.y);
            if(art.canGrab)img.over(art.handle,ox+art.hx,oy+art.hy);
        }
        auto prop=presentedToy(w,mouth);
        if(prop.visible){
            auto f=Frame::toy(u,prop.h,prop.mesh);
            gpu->toy(pic,f,prop.h,prop.rotation,prop.size,prop.mesh,prop.flaps);
            img.over(pic,int(lroundf(x+prop.x*u-f.ox)),int(lroundf(floor+(prop.y-w.floor)*u-f.oy)));
        }
    }
    static Image setting(int j,int width,int height){
        constexpr uint32_t sky[]={0xb8e2f5,0x9fc7e7,0x9bbddd,0x592545,0x252653,0x88cac1};
        constexpr uint32_t ground[]={0xffeed5,0xdef7ee,0xeaf4ff,0xf8bd88,0xc7bceb,0xffe5b6};
        Image matte(width,height);
        for(int y=0;y<height;y++){
            auto tint=color(sky[j],ground[j],step(-.02f,1.25f,float(y)/height));
            for(int x=0;x<width;x++){
                float light=sat(1.f-3.14f*sq(float(x)/width-.5f)-2.36f*sq(float(y)/height-.455f));
                matte.at(x,y)=color(tint,0xfff8eb,.31f*sq(light));
            }
        }
        return matte;
    }
    void album(){
        constexpr int width=540,height=338;
        Image page(width*3,height*2),scene;
        for(int j=0;j<placeCount;j++){
            auto tile=setting(j,width,height);
            Scenery::still(scene,*gpu,model,j,66.f);
            tile.over(scene,(width-scene.w)/2,(height-scene.h)/2);
            page.over(tile,(j%3)*width,(j/3)*height);
        }
        page.png(L"preview/scenes.png");
    }
    void mouseMovie(int probe){
        int number=0;
        Image frame,last;
        for(int k=0;k<6;k++){
            int count=std::array<int,6>{209,190,139,156,156,219}[k];
            if(probe>=number+count){number+=count;continue;}
            PointerDemo mouse;
            Meadow backdrop(k==1||k==3||k==5);
            mouse.caption(backdrop,k);
            World w(97+k*31);
            w.place(12.f,7.f,true);
            float gap=k==1?4.17f:k==0?3.22f:3.26f;
            for(int i=0;i<2;i++){
                w.dogs[i].x=(k==0?4.1f:6.f)+(i-.5f)*gap;
                w.dogs[i].y=w.floor-.13f;
            }
            if(k==0){w.worn[0][1]=1;w.worn[1][1]=2;}
            if(k==3){w.worn[0][0]=2;w.worn[1][1]=3;}
            int actor=std::array<int,6>{1,1,0,0,1,1}[k];
            w.mouseGame(MouseGame(k),actor);
            float u=k==0?109.f:k==1?142.f:151.f,ground=623.f;
            bool ate=false;
            for(int n=0;n<count;n++,number++){
                mouse.input(w,k,n);
                w.tick(1/30.f);
                ate|=w.hand.eaten;
                if(probe<0)audio.append(w.sounds,n,count);
                frame=backdrop;
                stamp(frame,w,u,6.f,ground,&mouse);
                if(probe>=0&&number!=probe)continue;
                mouse.cursor(frame,w,W*.5f+u*(w.mouseX-6.f),ground+u*(w.mouseY-w.floor),n/30.f,k);
                if(!last.pixels.empty()&&n<10){
                    float a=step(0,10,float(n));
                    for(int j=0;j<W*H;j++)frame.pixels[j]=color(last.pixels[j],frame.pixels[j],a);
                }
                if(probe>=0){frame.png(L"build/frame.png");return;}
                if(fwrite(frame.pixels.data(),4,W*H,stdout)!=W*H)throw std::runtime_error("Encoder stopped");
                if(n==count-1)last=frame;
            }
            if(k>=2&&!ate)throw std::runtime_error("No reward in demo");
        }
    }
    void outingsMovie(int probe){
        int number=0;
        Image shot,last;
        for(int j=0;j<placeCount;j++){
            auto bg=setting(j,W,H);
            World w(2913+j*37);
            w.place(12.f,7.f,true);
            for(int i=0;i<2;i++){
                w.dogs[i].x=6.f+(i-.5f)*outings[j].gap;
                w.dogs[i].y=w.floor-.28f;
            }
            w.play(inPlace(j),j%2);
            int count=int(ceilf(w.duration*30))+1;
            for(int n=0;n<count;n++,number++){
                w.tick(1/30.f);
                if(probe>=0&&number!=probe)continue;
                if(probe<0)audio.append(w.sounds,n,count);
                shot=bg;
                stamp(shot,w,143.f,6.f,642.f);
                if(!last.pixels.empty()&&n<13){
                    float a=step(0,13,float(n));
                    for(int k=0;k<W*H;k++)shot.pixels[k]=color(last.pixels[k],shot.pixels[k],a);
                }
                if(probe>=0){shot.png(L"build/frame.png");return;}
                if(fwrite(shot.pixels.data(),4,W*H,stdout)!=W*H)throw std::runtime_error("Encoder stopped");
                if(n==count-1)last=shot;
            }
        }
    }
    void stories(int probe){
        struct Scene{Routine mode;int leader;float duration,space,unit;int head[2],neck[2];};
        const Scene scenes[]={
            {Routine::Flower,1,6.84f,2.68f,181,{0,0},{0,0}},
            {Routine::Butterfly,0,7.64f,3.09f,171,{2,5},{0,3}},
            {Routine::Feast,0,8.39f,3.78f,161,{4,0},{0,0}},
            {Routine::HighFive,1,4.96f,2.4f,177,{0,3},{2,0}},
            {Routine::Yawn,0,5.95f,2.86f,181,{0,0},{0,0}},
            {Routine::Snooze,0,9.64f,2.32f,190,{0,0},{0,0}}
        };
        Meadow day(false),sunset(true);
        Image frame,last;int number=0;
        for(int j=0;j<6;j++){
            auto& clip=scenes[j];
            World w(153+j*78);
            w.place(12.f,7.f,true);
            for(int i=0;i<2;i++){
                w.dogs[i].x=6.f+(i-.5f)*clip.space;
                w.dogs[i].y=w.floor-.102f;
                w.worn[i][0]=clip.head[i];w.worn[i][1]=clip.neck[i];
            }
            w.play(clip.mode,clip.leader,true);
            int count=int(lroundf(clip.duration*30.f));
            for(int n=0;n<count;n++,number++){
                w.tick(1.f/30.f);
                if(probe>=0&&number!=probe)continue;
                if(probe<0)audio.append(w.sounds,n,count);
                frame=j<3?day:sunset;
                stamp(frame,w,clip.unit,6.f,612.f);
                if(probe>=0){frame.png(L"build/frame.png");return;}
                if(n<10&&last.w>0){
                    float a=step(0,9.f,float(n));
                    for(int i=0;i<W*H;i++)frame.pixels[i]=color(last.pixels[i],frame.pixels[i],a);
                }
                if(n==count-1)last=frame;
                if(fwrite(frame.pixels.data(),4,W*H,stdout)!=W*H)throw std::runtime_error("Encoder stopped");
            }
        }
    }
    void playmates(int probe){
        Meadow day(false),sunset(true);
        Image frame,last;
        int number=0,scene=0;
        for(const auto& clip:studies){
            World w=clip.scene();
            int count=int(lroundf(clip.seconds*30.f));
            float focus=w.w*.5f,unit=151;
            for(int n=0;n<count;n++,number++){
                clip.advance(w,n);
                float center=.5f*(w.dogs[0].x+w.dogs[1].x);
                float spread=fabsf(w.dogs[1].x-w.dogs[0].x);
                float reach=max({w.dogs[0].x+1.49f,w.dogs[1].x+1.53f,w.toy.visible?w.toy.x+.53f:0.f});
                float start=min({w.dogs[0].x-1.49f,w.dogs[1].x-1.53f,w.toy.visible?w.toy.x-.53f:w.w});
                float move=(w.routine==Routine::Fetch||w.routine==Routine::Dash||w.routine==Routine::Walk)?1.f:0.f;
                float zoom=min(160.f,W/(spread+3.84f));
                unit=mix(unit,mix(zoom,114.f,move),.119f);
                // Ease the camera behind a chase. Keep the ball in the frame.
                unit=min(unit,W/(reach-start+.29f));
                focus=mix(focus,mix(center,(reach+start)*.5f,.82f*move),.138f);
                focus=std::clamp(focus,reach-W*.5f/unit+.126f,start+W*.5f/unit-.126f);
                if(probe>=0&&number!=probe)continue;
                if(probe<0)audio.append(w.sounds,n,count);
                frame=scene<4?day:sunset;
                stamp(frame,w,unit,focus,597.f);
                if(probe>=0){frame.png(L"build/frame.png");return;}
                if(n<10&&last.w>0){
                    float a=step(0,9.f,float(n));
                    for(int i=0;i<W*H;i++)frame.pixels[i]=color(last.pixels[i],frame.pixels[i],a);
                }
                if(n==count-1)last=frame;
                if(fwrite(frame.pixels.data(),4,W*H,stdout)!=W*H)throw std::runtime_error("Encoder stopped");
            }
            scene++;
        }
    }
    void soundStudy(int probe,bool natural){
        // Same seed, stage and shot lengths for the two listening passes.
        // Positions and expressions come from real interactions in the app.
        Meadow field,evening(true);
        Image frame,last;
        constexpr int lengths[]={120,360,135,225};
        int number=0;
        for(int scene=0;scene<4;scene++){
            int count=lengths[scene];
            World w(43714);
            if(scene==1)w=studies[2].scene();
            else{
                w.place(scene==0?15.f:12.f,7.f,true);
                float space=scene==0?3.91f:scene==2?3.41f:2.6f;
                for(int i:{0,1}){
                    w.dogs[i].x=(scene==0?4.5f:6.f)+(i-.5f)*space;
                    w.dogs[i].y=w.floor-.12f;
                }
                w.play(scene==0?Routine::Walk:scene==2?Routine::Trick:Routine::Snooze,0);
                if(scene==2)w.mark=2;
                if(scene==3)w.duration=12.f;
            }
            w.sounds.natural=natural;
            float center=(w.dogs[0].x+w.dogs[1].x)*.5f;
            float zoom=scene==0?150.f:scene==1?143.f:scene==2?165.f:188.f;
            for(int n=0;n<count;n++,number++){
                if(scene==1)studies[2].advance(w,n);
                else w.tick(1.f/30.f);
                float left=min(w.dogs[0].x,w.dogs[1].x)-1.56f;
                float right=max(w.dogs[0].x,w.dogs[1].x)+1.56f;
                bool chase=w.routine==Routine::Dash&&w.stage>=2&&w.stage<4;
                float follow=chase?117.f:scene==0?150.f:scene==1?154.f:scene==2?165.f:188.f;
                zoom=mix(zoom,min(follow,W/(right-left+.54f)),.095f);
                zoom=min(zoom,W/(right-left+.24f));
                center=mix(center,.5f*(left+right),.156f);
                center=std::clamp(center,right-W*.5f/zoom+.1f,left+W*.5f/zoom-.1f);
                if(probe>=0&&number!=probe)continue;
                if(probe<0)audio.append(w.sounds,n,count);
                frame=scene<2?field:evening;
                stamp(frame,w,zoom,center,scene==2?621.f:606.f);
                if(probe>=0){frame.png(L"build/frame.png");return;}
                if(n<7&&last.w>0){
                    float a=step(0,6.f,float(n));
                    for(int k=0;k<W*H;k++)frame.pixels[k]=color(last.pixels[k],frame.pixels[k],a);
                }
                if(n==count-1)last=frame;
                if(fwrite(frame.pixels.data(),4,W*H,stdout)!=W*H)throw std::runtime_error("Encoder stopped");
            }
        }
    }
    void shoot(const std::string& name,int probe){
        if(name=="sounds"||name=="natural"){soundStudy(probe,name=="natural");return;}
        if(name=="mouse"){mouseMovie(probe);return;}
        if(name=="places"){outingsMovie(probe);return;}
        if(name=="playmates"){playmates(probe);return;}
        if(name=="together"){stories(probe);return;}
        bool rise=name=="rise";
        bool freeplay=name=="watch";
        if(!rise&&!freeplay&&name!="intro")throw std::runtime_error("Unknown shot");
        Meadow paper(rise);
        int count=freeplay?1080:rise?224:402;
        World w(freeplay?43714:823);
        w.place(freeplay?11.52f:12.f,freeplay?6.48f:7.f,true);
        if(!freeplay){
            for(int i=0;i<2;i++){
                w.dogs[i].x=6.f+(i-.5f)*(rise?2.937f:2.756f);
                w.dogs[i].y=w.floor-.131f;
            }
            if(rise)w.worn[0][1]=1;
            w.play(rise?Routine::Rise:Routine::Welcome);
        }
        Image movie;
        for(int n=0;n<count;n++){
            if(name=="intro"&&n==128){w.play(Routine::Snooze,0,false);w.duration=11.92f;}
            w.tick(1.f/30.f);
            if(probe>=0&&probe!=n)continue;
            if(probe<0)audio.append(w.sounds,n,count);
            movie=paper;
            if(freeplay)stamp(movie,w,W/w.w,w.w*.5f,655.f);
            else stamp(movie,w,rise?181.f:188.f,6.f,616.f);
            if(probe>=0){movie.png(L"build/frame.png");break;}
            if(fwrite(movie.pixels.data(),4,W*H,stdout)!=W*H)throw std::runtime_error("Encoder stopped");
        }
    }
};
}
int main(int argc,char**argv){
    _setmode(_fileno(stdout),_O_BINARY);
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token{};
    try{
        if(Gdiplus::GdiplusStartup(&token,&startup,nullptr)!=Gdiplus::Ok)throw std::runtime_error("GDI+");
        Movie movie;
        std::string name=argc>1?argv[1]:"intro";
        int probe=argc>2?atoi(argv[2]):-1;
        if(name=="album")movie.album();
        else{
            movie.shoot(name,probe);
            if(probe<0)movie.audio.save(name);
        }
    }catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
    Gdiplus::GdiplusShutdown(token);CoUninitialize();
}
