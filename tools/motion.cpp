// Export solved, independent poses for the two Blender animation scenes.
// The live simulation uses exactly the same 3x4 inverse-bind transforms.
#include "../src/life.hpp"
#include <fstream>
#include <iostream>
using namespace pups;
namespace {
struct Capture {
    Model model;
    Capture(){
        std::ifstream f("assets/pups.mesh",std::ios::binary);
        if(!f)throw std::runtime_error("Build Blender pack first");
        std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
        model.read(bytes.data(),bytes.size());
    }
    void take(bool standing){
        int count=standing?222:432;
        std::ofstream out(standing?"build/upright.take":"build/snooze.take",std::ios::binary);
        out.exceptions(std::ios::failbit|std::ios::badbit);
        auto write=[&](auto& data){out.write(reinterpret_cast<const char*>(&data),sizeof(data));};
        int header[]={count,int(JointCount),17};
        write(header);
        World world(823);
        world.place(12,7,true);
        for(int j=0;j<2;j++){
            world.dogs[j].x=6.f+2.756f*(j-.5f);
            world.dogs[j].y=world.floor-.131f;
        }
        world.play(Routine::Welcome);
        for(int f=0;f<count;++f){
            float t=f/30.f;
            // Only the authored short fixes a second beat after the greeting.
            if(f==128){world.play(Routine::Snooze,0,false);world.duration=11.92f;}
            world.tick(1.f/30.f);
            for(int j=0;j<2;j++){
                auto& d=world.dogs[j];
                Motion m=d.m;
                float scale=dogScale(j);
                float x=d.x-6, y=(world.floor-.13f-d.y);
                if(standing){
                    x=(j-.5f)*2.713f;y=0;
                    m={};m.id=j;m.clock=t;m.tailTime=7.321f*t+1.8f*j;
                    m.perch=m.tuck=m.rise=1;
                    float s=j?-1:1;
                    float v=t-.674f*j;
                    m.yaw=s*(.331f-.211f*gate(v,.684f,1.26f,5.53f,6.23f));
                    m.look=-m.yaw*.54f+s*.442f*gate(v,-.62f,.16f,.798f,1.33f);
                    m.lean=.22f*sinf(v*3.64f);
                    m.breath=sinf(v*(j?2.438f:2.96f));m.wag=.718f;
                    m.wrist=gate(v,2.08f,2.579f,3.623f,4.13f);
                    m.openArms=gate(v,.83f,1.27f,1.84f,2.231f);
                    m.tilt=.167f*s*gate(v,.16f,.44f,1.24f,1.642f)-.19f*s*m.wrist;
                    m.ears=.36f+.117f*m.breath;m.flop=.26f*sinf(t*6.15f-.43f*j);
                    m.surprise=gate(v,.22f,.45f,.82f,1.19f);
                    m.smile=gate(v,.919f,1.21f,4.21f,4.74f);
                    m.happy=gate(v,1.27f,1.457f,1.8f,2.135f);
                    m.wink=s*gate(v,2.681f,2.978f,3.286f,3.661f);
                    m.blush=.83f*gate(v,1.204f,1.549f,3.764f,4.48f);
                    m.blink=gate(v,4.278f,4.373f,4.411f,4.593f);
                    m.worry=.814f*gate(v,4.59f,4.77f,5.237f,5.572f);
                    m.sulk=gate(v,5.46f,5.72f,5.966f,6.194f);
                    m.shine=.92f*m.smile;
                    m.gaze=std::clamp(m.look*2.f,-1.f,1.f);
                }
                // The costume collection can be revealed in the saved file.
                m.hat=1;
                const auto pose=solve(model,m);
                float base[]={x,y,scale,m.clock};
                float controls[]={max(m.blink,m.asleep),m.smile*(1-m.asleep),m.happy,m.surprise,m.blush,
                    .5f+.5f*sinf(m.clock*10.f),max(m.doze,m.asleep),m.gaze,
                    m.wink,m.worry,m.sulk,m.squeeze,m.yawn,m.lick,m.shine,m.perch,m.rise};
                static_assert(std::size(controls)==17);
                write(base);write(controls);
                for(int k=0;k<JointCount;k++){
                    Xform transform(standing&&k<Hairpin?pose.second[k]:pose.joint[k]);
                    write(transform);
                }
            }
        }
        std::cout<<count<<" frames x 2 rigs x "<<int(JointCount)<<" controls\n";
    }
};
}
int main(){
    try{Capture shots;shots.take(false);shots.take(true);}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

