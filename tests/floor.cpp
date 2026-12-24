#include "../src/life.hpp"
#include <cstdio>
#include <fstream>
using namespace pups;
Vec skinPoint(const Mat* a,const Vertex &v){
    Vec x{};
    for(int j=0;j<4&&v.weights[j]!=0;j++)x+=(a[v.joints[j]]*v.pos)*(float(v.weights[j])/255.f);
    return x;
}
int main(){
    std::ifstream file("assets/pups.mesh",std::ios::binary);
    std::vector<char> data((std::istreambuf_iterator<char>(file)),{});
    Model m;m.read(data.data(),data.size());
    int sampled=0;float minZ=100,maxZ=-100;
    for(int scene=0;scene<countRoutines;scene++){
        if(scene==int(Routine::Carried))continue;
        World w(156);w.place(16,9,true);
        w.play(Routine(scene));
        w.dogs[0].x=w.anchor-1.35f;w.dogs[1].x=w.anchor+1.35f;
        float lo=100,hi=-100,lowAt=0,highAt=0;
        int count=0,below=0,over=0;std::string why,hover;
        for(int k=0;k<352;k++){
            w.tick(1/30.f);
            if(w.routine!=Routine(scene))break;
            for(int i=0;i<2;++i){
                Motion& motion=w.dogs[i].m;auto pose=solve(m,motion);
                if(motion.jump>.001f||motion.dangle>.01f)continue;
                auto& skin=m.mesh[i];
                float z=20;int low=-1;
                for(int j=0;j<int(skin.vertices.size());++j){
                    auto& v=skin.vertices[j];
                    if(v.joints[0]==Pom||v.joints[0]==Hat||v.joints[0]==Cape||v.joints[0]==Charm)continue;
                    Vec q=skinPoint(pose.joint,v);
                    if(pose.form>0)q=mix(q,skinPoint(pose.second,m.mesh[i+StandingMesh].vertices[j]),pose.form);
                    if(q.z<z){z=q.z;low=v.joints[0];}
                }
                if(z<lo){lo=z;lowAt=w.now;why=names[low];}
                if(z>hi){hi=z;highAt=w.now;hover=names[low];}
                count++;if(z<-.029f)below++;if(z>.045f)over++;
            }
        }
        printf("%2d min %.3f (%s,%.2f) max %.3f (%s,%.2f) extremes %d/%d of %d\n",
           scene,lo,why.c_str(),lowAt,hi,hover.c_str(),highAt,below,over,count);
        if(below||over||!count){fprintf(stderr,"Unsupported height, scene %d\n",scene);return 1;}
        sampled+=count;minZ=min(minZ,lo);maxZ=max(maxZ,hi);
    }
    printf("Foot contact %d samples %.4f to %.4f units OK\n",sampled,minZ,maxZ);
}

