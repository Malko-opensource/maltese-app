// Check the projected display meshes as well as their ground contacts.
// Sampling the root positions alone would miss a drooping ear or a tail.
#include "../src/life.hpp"
#include "../src/graphics.hpp"
#include <fstream>
#include <cstdio>
using namespace pups;
static Vec deformed(const Mat *bones,const Vertex& v){
    Vec result{};
    for(int k=0;k<4&&v.weights[k];++k)
        result+=(bones[v.joints[k]]*v.pos)*(v.weights[k]/255.f);
    return result;
}
int main(){
    Model model;
    std::ifstream handle("assets/pups.mesh",std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(handle)),{});
    model.read(bytes.data(),bytes.size());
    int poses=0,rolls[2]{};
    float clearance=100;
    for(int run=0;run<16;run++){
        World w(run*351+3537);
        w.roaming=(run%2);w.energy=run%3;
        w.place(run%4<2?7.65f:35.f,run%4<2?4.51f:15.4f,true);
        const int headwear[]={1,5,3,0,1,5,3,0};
        w.worn[0][0]=w.worn[1][0]=headwear[run/2];
        for(int k=0;k<(run<8?18000:2160);k++){
            if(run>=8){
                // Reversals at all four corners, a strong diagonal pull, and
                // every trick on alternating sides of a small or wide screen.
                int game=(k/180)%6,j=k%180,who=((run%2)+(k/1080))%2;
                if(j==0){
                    w.point(w.w*.48f,w.h*.58f);
                    w.mouseGame(MouseGame(game),who);
                }
                if(game==0)w.point((j/54)%2?w.w-.01f:.01f,(j/43)%2?w.h-.01f:.01f);
                if(w.stage==1&&w.time>.77f){
                    if(game==1)w.takeRing();
                    else w.mouseTap(who,true);
                }
                if(w.hand.holding){
                    w.point(w.hand.fromX+w.dir*1.75f,w.hand.fromY+1.78f*sinf(w.time*9.f));
                    if(w.time>2.f)w.releaseRing();
                }
            }
            w.tick(1/30.f);
            if(k%4!=1)continue;
            for(int i=0;i<2;++i){
                const auto& dog=w.dogs[i];const auto& m=dog.m;
                Pose pose=solve(model,m);
                float sc=dogScale(i);
                float left=100,right=-100,top=-100,bottom=100,ground=100;
                bool rolling=m.belly>.035f;
                for(int mesh:{i,m.headwear<2?-1:m.headwear+2}){
                    if(mesh<0)continue;
                    auto& vertices=model.mesh[mesh].vertices;
                    // Check every vertex in a roll. Else sample the surface.
                    for(size_t j=0;j<vertices.size();j+=rolling?1:mesh<2?11:3){
                        auto& v=vertices[j];int joint=v.joints[0];
                        if(m.hat<.01f&&(joint==Pom||joint==Hat||joint==Charm||joint==Cape))continue;
                        auto a=deformed(pose.joint,v);
                        float screen=projectUp(a);
                        left=min(a.x,left);right=max(a.x,right);
                        top=max(top,screen);bottom=min(bottom,screen);
                        ground=min(ground,a.z);
                    }
                }
                if(rolling){
                    rolls[i]++;
                    if(fabsf(ground-m.jump)>.033f){
                        fprintf(stderr,"Roll left floor, dog %d height %.4f\n",i,ground);
                        return 1;
                    }
                }
                float pad=min({dog.x+sc*left,w.w-dog.x-sc*right,dog.y-sc*top,
                    w.h-dog.y+sc*bottom,2.17f-max(-left,right),3.85f-top,.49f+bottom});
                if(pad<-.001f){
                    fprintf(stderr,"Clipped dog %d at sample %d of run %d, %.4f\n",i,k,run,pad);
                    return 1;
                }
                clearance=min(pad,clearance);poses++;
            }
        }
    }
    printf("Screen and layer bounds %d poses, %d and %d rolling, %.3f units clear\n",
           poses,rolls[0],rolls[1],clearance);
    return rolls[0]<10||rolls[1]<10;
}
