#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <wrl/client.h>
#include <stdexcept>
#include <cstdint>
#include <vector>
#include <string>
#include <cstdio>
#include "math.hpp"
namespace pups {
using Microsoft::WRL::ComPtr;
struct Bytes {const unsigned char* data; size_t size;};
inline Bytes resource(int id){
    HRSRC res=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!res)throw std::runtime_error("Missing packaged resource "+std::to_string(id));
    return {(const unsigned char*)LockResource(LoadResource(nullptr,res)),SizeofResource(nullptr,res)};
}
inline void check(HRESULT hr,const char* what){
    if(FAILED(hr)){
        char buf[240];
        snprintf(buf,sizeof(buf),"%s (0x%08lX)",what,(unsigned long)hr);
        throw std::runtime_error(buf);
    }
}
// Top-down, premultiplied BGRA for both WIC and Win32 layered windows.
struct Image {
    int w=0,h=0;
    std::vector<uint32_t> pixels;
    Image()=default;
    Image(int w,int h){reset(w,h);}
    void reset(int width,int height){
        w=width;h=height;pixels.resize(w*h);
    }
    uint32_t& at(int x,int y){return pixels[y*w+x];}
    uint32_t get(int x,int y)const{return x>=0&&x<w&&y>=0&&y<h?pixels[y*w+x]:0u;}
    void clear(uint32_t argb=0){std::fill(pixels.begin(),pixels.end(),argb);}
    void over(const Image& a,int x,int y){
        for(int j=max(0,-y);j<min(a.h,h-y);j++)
            for(int i=max(0,-x);i<min(a.w,w-x);i++){
                uint32_t src=a.pixels[j*a.w+i], f=255-(src>>24);
                auto &dst=at(x+i,y+j);
                if(!f){dst=src;continue;}
                if(f==255)continue;
                uint32_t lo=(((dst&0x00ff00ff)*f+0x800080)>>8)&0x00ff00ff;
                uint32_t hi=((((dst>>8)&0x00ff00ff)*f+0x800080)>>8)&0x00ff00ff;
                dst=src+lo+(hi<<8);
            }
    }
    void png(const wchar_t* path)const;
};
}

