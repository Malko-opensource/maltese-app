#include "../src/graphics.hpp"
#include <fstream>
#include <iterator>
using namespace pups;
namespace {
Image small(const Image& src,int size){
    Image pic(size,size);
    int side=src.w/size;
    for(int y=0;y<size;y++)for(int x=0;x<size;x++){
        unsigned int sum[4]{},dst=0;
        for(int j=0;j<side;j++)for(int i=0;i<side;i++){
            unsigned p=src.get(x*side+i,y*side+j);
            for(int k=0;k<4;k++)sum[k]+=(p>>(k*8))&255;
        }
        for(int k=0;k<4;k++)dst|=unsigned((sum[k]+side*side/2)/(side*side))<<(k*8);
        pic.at(x,y)=dst;
    }
    return pic;
}
void cut(Model& m){
    for(int i=0;i<2;i++){
        auto& a=m.mesh[i];
        auto old=std::move(a.indices);
        for(size_t j=0;j<old.size();j+=3){
            auto bone=a.vertices[old[j]].joints[0];
            if(bone==Head||bone==EarL||bone==EarR||bone==TipL||bone==TipR)
                a.indices.insert(a.indices.end(),old.begin()+j,old.begin()+j+3);
        }
    }
}
Image draw(Model& m,Graphics& gpu,bool tiny){
    constexpr int N=768;
    Image canvas(N,N),p;
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        float u=(x+.5f)/N,v=(y+.5f)/N;
        float d=hypotf(max(0.f,fabsf(u-.5f)-.224f),max(0.f,fabsf(v-.5f)-.224f));
        float grad=.75f*v+.25f*u;
        float rim=step(.247f,.271f,d);
        auto pack=[&](float a,float b){return uint32_t(mix(a,b,grad)-rim*8);};
        canvas.at(x,y)=(d<.263f)?0xff000000u|(pack(128,40)<<16)|(pack(219,136)<<8)|pack(194,125):0;
    }
    if(!tiny)for(auto star:{Vec{141,182,75},Vec{638,538,78},Vec{555,639,33}}){
        for(int y=int(star.y-star.z);y<=star.y+star.z;y++)
            for(int x=int(star.x-star.z);x<=star.x+star.z;x++){
                float a=std::abs(x-star.x)/.809f,b=std::abs(y-star.y);
                if(a+b+sqrtf(2.31f*a*b)<star.z)canvas.at(x,y)=0xfffff0bc;
            }
    }
    for(int i:{1,0}){
        if(tiny&&i==1)continue;
        Motion a;a.id=i;a.perch=1;a.yaw=0;a.look=i?-.106f:.084f;
        a.tilt=i?.202f:-.145f;a.smile=i?0:1;a.ears=.11f;
        Pose pose=solve(m,a);
        auto unit=tiny?367.f:i?226.f:231.f;
        auto f=Frame::pup(unit);
        gpu.draw(p,f,a,pose);
        int cx=tiny?385:i?476:275,cy=tiny?366:i?232:548;
        int origin=cy-f.y(projectUp(pose.head));
        for(int j=f.y(.5f);j<p.h;j++)for(int x=0;x<p.w;x++)p.at(x,j)=0;
        canvas.over(p,cx-f.x(pose.head.x),origin);
    }
    return canvas;
}
}
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Model m;auto bytes=resource(101);m.read(bytes.data,bytes.size);
    cut(m);Graphics gpu(m);
    auto duo=draw(m,gpu,false),one=draw(m,gpu,true);
    std::ofstream ico("assets/app.ico",std::ios::binary);
    auto u16=[&](unsigned n){ico.put(char(n));ico.put(char(n>>8));};
    auto u32=[&](unsigned n){u16(n);u16(n>>16);};
    int sizes[]={256,128,96,64,48,32,24,16};
    std::vector<std::string> pngs;
    u16(0);u16(1);u16(std::size(sizes));
    int off=6+16*int(std::size(sizes));
    for(int s:sizes){
        auto pic=small(s<48?one:duo,s);
        auto target=L"build/mark"+std::to_wstring(s)+L".png";
        pic.png(target.c_str());
        std::ifstream input("build/mark"+std::to_string(s)+".png",std::ios::binary);
        std::string data((std::istreambuf_iterator<char>(input)),{});
        if(data.empty())return 1;
        ico.put(char(s));ico.put(char(s));u16(0);
        u16(1);u16(32);u32(unsigned(data.size()));u32(off);
        off+=int(data.size());pngs.push_back(std::move(data));
    }
    for(auto& data:pngs)ico<<data;
    CoUninitialize();
    return ico.good()?0:1;
}
