// Measures both character solves, drawing and GPU readback. This excludes
// the window manager, transparent window updates and frame-rate limiting.
#include "../src/graphics.hpp"
#include "../src/life.hpp"
#include <chrono>
using namespace pups;
using Timer=std::chrono::steady_clock;
static void measure(Model& model,Graphics& renderer,float unit,int frames){
    World w(784);
    w.place(22,12,true);
    w.worn[0][0]=2;w.worn[1][0]=3;w.worn[0][1]=1;w.worn[1][1]=3;
    Image image[2];
    std::vector<double> ms;
    int opaque=0;
    for(int f=-8;f<frames;++f){
        auto start=Timer::now();
        w.tick(1/30.f);
        for(int j=0;j<2;j++){
            auto& m=w.dogs[j].m;
            renderer.draw(image[j],Frame::pup(unit*dogScale(j)),m,solve(model,m));
        }
        if(f<0)continue;
        ms.push_back(std::chrono::duration<double,std::milli>(Timer::now()-start).count());
    }
    for(const auto& pet:image){
        opaque=0;
        for(auto p:pet.pixels)if((p>>24)>240)opaque++;
        if(opaque<unit*unit)throw std::runtime_error("Missing dog");
    }
    std::sort(ms.begin(),ms.end());
    printf("two pets %s %dx MSAA %.0fpx/unit, %d frames median %.3f ms, p95 %.3f ms\n",
        renderer.software?"WARP":"hardware",renderer.samples,unit,frames,ms[frames/2],ms[int(.95*frames)]);
}
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        auto bytes=resource(101);Model m;m.read(bytes.data,bytes.size);
        Graphics renderer(m);
        for(float unit:{45.f,71.f,98.f,134.f})
            measure(m,renderer,unit,renderer.software?32:260);
        if(!renderer.software){Graphics backup(m,true);measure(m,backup,71.f,36);}
    }catch(const std::exception& e){
        fprintf(stderr,"%s\n",e.what());return 1;
    }
    CoUninitialize();
}
