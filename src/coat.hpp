#pragma once
#include "pose.hpp"

namespace pups {
// Stable roots in bind space, independent of time and camera. Distribute by
// triangle area and interpolate both shading normals and the skin envelope.
// No work per frame on the CPU. A prefix forms a lower density groom.
inline std::vector<Vertex> groom(const Shape& mesh,int dog,const Shape& other,std::vector<Vertex>& second) {
    std::vector<Vertex> roots;
    roots.reserve(155000);
    Random random{0x118713u+uint32_t(dog)};
    for(size_t i=0;i<mesh.indices.size();i+=3) {
        const Vertex* v[3];
        for(int k=0;k<3;k++)v[k]=&mesh.vertices[mesh.indices[i+k]];
        const int type=v[0]->color[3];
        if(type!=1&&type!=2&&type!=8&&type!=9)continue;
        if(v[0]->joints[0]==Hat||v[0]->joints[0]==Pom)continue;
        Vec a=v[1]->pos-v[0]->pos,b=v[2]->pos-v[0]->pos;
        float area=.5f*cross(a,b).len();
        int n=int(area*float(type>=8?8050:4760)+random.f(0,1));
        for(int j=0;j<n;j++){
            float u=random.f(0,1),t=random.f(0,1);
            if(u+t>1){u=1-u;t=1-t;}
            float factor[]={1-u-t,u,t};
            Vertex root=*v[0];
            root.pos+=a*u+b*t;
            if(root.pos.z<.036f)continue;
            if(type>=8&&root.pos.y<-.855f){
                float r=sqrtf(sq(root.pos.x/.426f)+sq((root.pos.z-1.225f)/.344f));
                if(r<random.f(.857f,1.124f))continue;
            }
            auto sample=[&](const Shape& surface){
            const Vertex* w[3];
            for(int k=0;k<3;k++)w[k]=&surface.vertices[mesh.indices[i+k]];
            Vertex fibre=*w[0];fibre.pos={};fibre.normal={};
            float weight[JointCount]{};
            for(int k=0;k<3;k++){
                fibre.normal+=w[k]->normal*factor[k];
                fibre.pos+=w[k]->pos*factor[k];
                for(int c=0;c<4;c++)weight[w[k]->joints[c]]+=factor[k]*w[k]->weights[c];
            }
            fibre.normal=fibre.normal.unit();
            int total=0;
            for(int k=0;k<4;k++){
                int slot=int(std::max_element(weight,weight+JointCount)-weight);
                fibre.weights[k]=uint8_t(weight[slot]+.5f);
                fibre.joints[k]=uint8_t(slot);
                total+=fibre.weights[k];
                weight[slot]=0;
            }
            fibre.weights[0]+=255-total;
            return fibre;
            };
            roots.push_back(sample(mesh));
            second.push_back(sample(other));
        }
    }
    for(int i=int(roots.size());i>1;--i){
        int j=random.pick(i);
        std::swap(roots[i-1],roots[j]);std::swap(second[i-1],second[j]);
    }
    return roots;
}
}

