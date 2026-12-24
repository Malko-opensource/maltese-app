#pragma once
#include "panel.hpp"
#include "mind.hpp"
#include <shlobj.h>
namespace pups {
struct Storage {
    std::wstring path;
    // Only lasting feelings and affinity cross sessions. Never save a future
    // action, cursor coordinates, wall-clock timestamps or a gesture history.
    using Memory=std::array<uint16_t,countNeeds*2+1>;
    void init(Preferences& prefs,int& monitor,Mind& mind){
        wchar_t dir[MAX_PATH]={};
        if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,dir)))return;
        path=std::wstring(dir)+L"\\MalteseRetriever";
        load(prefs,monitor,mind);
    }
    void load(Preferences& prefs,int& monitor,Mind& mind)const{
        if(path.empty())return;
        auto file=path+L"\\preferences.ini";
        Memory data{};
        if(GetPrivateProfileStructW(L"Pals",L"V1",data.data(),sizeof(data),file.c_str())&&
           std::all_of(data.begin(),data.end(),[](uint16_t x){return x<=10000;})){
            for(int i=0;i<2;++i){
                std::array<float,countNeeds> values{};
                for(int j=0;j<countNeeds;++j)values[j]=data[i*countNeeds+j]*.01f;
                mind.dog[i].read(values);
            }
            mind.bond=data.back()*.01f;
        }
        auto read=[&](const wchar_t* key,int def){return int(GetPrivateProfileIntW(L"Desktop",key,def,file.c_str()));};
        prefs.size=std::clamp(read(L"Size",1),0,3);
        prefs.energy=std::clamp(read(L"Energy",1),0,2);
        prefs.volume=std::clamp(read(L"Volume",1),1,3);
        prefs.muted=read(L"Muted",0)!=0;
        prefs.natural=read(L"NaturalSounds",0)==1;
        prefs.frequency=std::clamp(read(L"Scenes",1),0,2);
        prefs.roam=read(L"Roaming",0)!=0;
        prefs.effects=read(L"Effects",1)!=0;prefs.economy=read(L"Eco",0)!=0;
        for(int i=0;i<2;i++){
            prefs.outfit[i][0]=std::clamp(read(i?L"RHead":L"MHead",read(L"Hat",0)),0,5);
            prefs.outfit[i][1]=std::clamp(read(i?L"RNeck":L"MNeck",0),0,3);
        }
        prefs.onTop=read(L"Topmost",1)!=0;
        monitor=std::clamp(read(L"Display",0),0,32);
        // Showing, pausing and mouse pass-through are limited to this run.
    }
    void remember(const Mind& mind)const{
        if(path.empty())return;
        if(!CreateDirectoryW(path.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
        auto file=path+L"\\preferences.ini";
        Memory data{};
        auto encode=[](float x){return uint16_t(std::lround(std::clamp(x,0.f,100.f)*100));};
        for(int i=0;i<2;++i){
            auto values=mind.dog[i].values();
            for(int j=0;j<countNeeds;++j)data[i*countNeeds+j]=encode(values[j]);
        }
        data.back()=encode(mind.bond);
        WritePrivateProfileStructW(L"Pals",L"V1",data.data(),sizeof(data),file.c_str());
    }
    void save(const Preferences& prefs,int monitor)const{
        if(path.empty())return;
        if(!CreateDirectoryW(path.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
        auto file=path+L"\\preferences.ini";
        auto write=[&](const wchar_t* key,int val){WritePrivateProfileStringW(L"Desktop",key,std::to_wstring(val).c_str(),file.c_str());};
        write(L"Size",prefs.size);write(L"Energy",prefs.energy);
        write(L"Volume",prefs.volume);write(L"Muted",prefs.muted);
        write(L"NaturalSounds",prefs.natural);
        write(L"Scenes",prefs.frequency);
        write(L"Roaming",prefs.roam);write(L"Effects",prefs.effects);write(L"Eco",prefs.economy);
        for(int i=0;i<2;i++){
            write(i?L"RHead":L"MHead",prefs.outfit[i][0]);
            write(i?L"RNeck":L"MNeck",prefs.outfit[i][1]);
        }
        write(L"Topmost",prefs.onTop);write(L"Display",monitor);
    }
};

}
