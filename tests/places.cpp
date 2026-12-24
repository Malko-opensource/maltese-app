#include "../src/scenery.hpp"
#include <cstdio>
#include <chrono>
using namespace pups;

static void require(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
static void checkPixels(const Image& img){
    for(int j=0;j<img.w*img.h;j+=7){
        auto p=img.pixels[j];auto a=p>>24;
        require((p&255)<=a&&((p>>8)&255)<=a&&((p>>16)&255)<=a,"Invalid premultiplied color");
    }
}
static void layers(const Model& model){
    using Clock=std::chrono::steady_clock;
    auto ms=[](auto start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};
    Scenery scenery;
    for(float unit:{45.f,71.f,134.f,223.f}){
        double cost=0,cold=0;
        for(int i=0;i<placeCount;i++){
            World w(412+i);
            w.place(7.65f,4.51f,true);
            w.play(inPlace(i),1-i%2);
            Landmarks marks;
            require(!scenery.draw(w,marks,unit),"Drew set before arrival");
            for(int k=0;k<88&&(!w.stage||w.time<.73f);k++)w.tick(.063f);
            require(w.stage&&hasPlace(w.routine),"No rendezvous");
            for(int n=0;n<=18;n++){
                for(int who=0;who<2;who++)marks.update(w,who,solve(model,w.dogs[who].m));
                auto begin=Clock::now();
                require(scenery.draw(w,marks,unit,(n%3)!=0),"Missing set");
                if(!n)cold+=ms(begin);
                else cost+=ms(begin);
                if(n%5==1){
                    checkPixels(scenery.back);checkPixels(scenery.front);
                    require(scenery.width()==lroundf(unit*placeWidth)&&scenery.height()==lroundf(unit*placeHeight),
                            "Incorrect layer dimensions");
                    require(scenery.back.get(0,0)==0&&scenery.front.get(0,0)==0,"Opaque corner");
                }
                w.tick(.368f);
            }
            w.carry(0,w.dogs[0].x,w.dogs[0].y);
            require(!scenery.draw(w,marks,unit)&&scenery.opacity==0,"Stale set after drag");
        }
        printf("%.0f px/unit scenery, cold %.3f ms, warm %.3f ms per frame\n",unit,cold/placeCount,cost/(18*placeCount));
    }
}
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        auto data=resource(101);
        Model model;model.read(data.data,data.size);
        Graphics gpu(model);
        layers(model);
        for(int n=0;n<placeCount;n++){
            Image pic;
            Scenery::still(pic,gpu,model,n,86.f);
            pic.png((L"build/set-"+std::to_wstring(n)+L".png").c_str());
            int visible=0;
            for(uint32_t p:pic.pixels)visible+=(p>>24)>96;
            if(visible<pic.w*pic.h*.19f||visible>pic.w*pic.h*.97f)
                throw std::runtime_error("Unexpected transparency");
            printf("Set %d: %d visible pixels\n",n+1,visible);
        }
    }catch(const std::exception& e){
        fprintf(stderr,"FAIL: %s\n",e.what());CoUninitialize();return 1;
    }
    CoUninitialize();
}
