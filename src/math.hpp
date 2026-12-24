#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <array>
#include <string>
#include <utility>
#include <vector>
#include <stdexcept>
#include <cstring>

namespace pups {
constexpr float pi=3.14159265359f;
constexpr float tau=pi*2;
using std::min;
using std::max;
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float sq(float x){return x*x;}
inline float smooth(float t){t=sat(t);return t*t*(3-2*t);}
inline float step(float a,float b,float t){return smooth((t-a)/(b-a));}
inline float gate(float x,float a,float b,float c,float d){return step(a,b,x)*(1-step(c,d,x));}
inline float fract(float t){return t-std::floor(t);}
inline float ease(float k,float dt){return 1-std::exp(-k*dt);}
inline float wrap(float a){return std::remainder(a,tau);}
template<typename T> inline T mix(T a,T b,float u){return a+(b-a)*u;}

struct Vec {
    float x=0,y=0,z=0;
    Vec operator+(Vec b) const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b) const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator-() const{return {-x,-y,-z};}
    Vec operator*(float f) const{return {x*f,y*f,z*f};}
    Vec operator/(float f) const{return *this*(1.f/f);}
    Vec& operator+=(Vec b){return *this=*this+b;}
    Vec& operator-=(Vec b){return *this=*this-b;}
    float len() const{return sqrtf(x*x+y*y+z*z);}
    Vec unit() const{return *this/max(len(),.000001f);}
};
inline Vec operator*(float f,Vec a){return a*f;}
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a, Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
constexpr Vec X{1,0,0},Y{0,1,0},Z{0,0,1};

// Affine transforms apply to column vectors. Bind data for both characters stays in Blender space.
struct Mat {
    Vec x=X,y=Y,z=Z,t{};
    Vec dir(Vec v)const{return x*v.x+y*v.y+z*v.z;}
    Vec operator*(Vec v) const{return dir(v)+t;}
    Mat operator*(const Mat &b)const{return {dir(b.x),dir(b.y),dir(b.z),*this*b.t};}
    static Mat Rx(float a){float s=sinf(a),c=cosf(a);return {X,{0,c,s},{0,-s,c}};}
    static Mat Ry(float a){float s=sinf(a),c=cosf(a);return {{c,0,-s},Y,{s,0,c}};}
    static Mat Rz(float a){float s=sinf(a),c=cosf(a);return {{c,s,0},{-s,c,0},Z};}
    static Mat move(Vec v){return {X,Y,Z,v};}
    static Mat scale(float x,float y,float z){return {X*x,Y*y,Z*z};}
    static Mat scale(float f){return scale(f,f,f);}
    static Mat around(Vec pivot,Mat rot){rot.t+=pivot-rot.dir(pivot);return rot;}
    static Mat bind(Vec from,Vec to,Mat r){r.t=to-r.dir(from);return r;}
    static Mat aimDown(Vec towards){
        Vec d=-towards.unit(),i=cross(Y,d);
        if(i.len()<.1f) i=cross(Z,d);
        i=i.unit();
        return {i,cross(d,i),d};
    }
};
struct F4 {float x=0,y=0,z=0,w=0;};
inline F4 vec4(Vec v,float w){return {v.x,v.y,v.z,w};}
struct Xform {
    F4 row[3];
    Xform()=default;
    explicit Xform(const Mat& m){
        row[0]={m.x.x,m.y.x,m.z.x,m.t.x};
        row[1]={m.x.y,m.y.y,m.z.y,m.t.y};
        row[2]={m.x.z,m.y.z,m.z.z,m.t.z};
    }
};
struct Random {
    uint32_t seed=1;
    uint32_t raw(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
    float f(float a=0,float b=1){return mix(a,b,(raw()>>8)*(1.f/16777216));}
    int pick(int n){return int(raw()%uint32_t(n));}
    float sign(){return (raw()&1)?1.f:-1.f;}
};
}

