#pragma once
#include "mind.hpp"
namespace pups {
// Geometry is shared by the renderer, the simulation and the offline reel.
// The desktop bounds a full set to 7.5 x 4.5 dog units, including the floor.
struct Outing {
    float seconds,gap,angle;
};
constexpr Outing outings[]={
    {7.74f,2.59f,.24f}, {8.84f,2.34f,.16f}, {8.92f,3.19f,.34f},
    {8.32f,2.62f,.11f}, {9.44f,2.51f,.19f}, {9.27f,2.32f,.08f}
};
static_assert(sizeof(outings)/sizeof(*outings)==placeCount);
constexpr float placeWidth=7.5f,placeHeight=4.5f,placeTop=3.95f;
inline float shower(float t){return gate(t,.25f,1.36f,5.27f,6.52f);}
inline float umbrella(float t){return gate(t,1.35f,2.18f,6.37f,7.14f);}
inline float railBrake(float t){return gate(t,5.71f,6.16f,6.24f,6.96f);}
inline float railSwing(float t){
    return (.246f*sinf(t*3.71f)+.068f*sinf(t*7.42f))*(1-step(5.67f,6.38f,t))+
           .57f*railBrake(t)-.23f*gate(t,6.34f,6.77f,6.87f,7.47f);
}
// Parameter for the rolling snowball, negative near the first dog's paw.
inline float snowPass(float t){
    return -step(.92f,1.64f,t)+2*step(1.89f,3.07f,t)-
           2*step(3.52f,4.57f,t)+step(4.98f,5.65f,t);
}
constexpr float catchCorn[]={3.96f,5.99f};
inline float shootStar(float t){return step(1.12f,3.54f,t);}
}
