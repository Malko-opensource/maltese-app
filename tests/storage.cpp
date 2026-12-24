// Exercise the actual Windows profile reader under build, never the user's profile.
#include "../src/storage.hpp"
#include <filesystem>
using namespace pups;
int main(){
    auto require=[](bool pass){if(!pass)throw std::runtime_error("local resumption");};
    Storage store;
    store.path=std::filesystem::absolute("build/resume-test").wstring();
    Preferences one,two;
    one.size=3;one.energy=2;one.roam=true;one.onTop=false;one.economy=true;one.effects=false;
    one.outfit[0][0]=5;one.outfit[0][1]=1;one.outfit[1][0]=4;one.outfit[1][1]=2;
    one.pass=true;one.frequency=2;
    one.volume=3;one.muted=true;one.natural=true;
    Mind m,n;
    int display=0;
    m.dog[0].joy=83.576f;m.dog[1].thirst=33.04f;m.bond=71.87f;m.repeatPet[1]=4;
    m.began(Routine::Flower);
    store.save(one,2);store.remember(m);
    store.load(two,display,n);
    require(two.size==3&&two.energy==2&&two.roam&&!two.onTop&&two.economy&&!two.effects&&display==2);
    require(two.outfit[0][0]==5&&two.outfit[0][1]==1&&two.outfit[1][0]==4&&two.outfit[1][1]==2);
    require(two.frequency==2);
    require(two.sound()==0&&two.muted&&two.volume==3&&two.natural);
    two.muted=false;require(two.sound()==3);
    require(!two.pass&&!n.repeatPet[1]&&!n.cooldown[int(Routine::Flower)]);
    for(int i=0;i<2;i++)for(int j=0;j<countNeeds;j++)
        require(fabsf(m.dog[i].values()[j]-n.dog[i].values()[j])<.0051f);
    require(fabsf(m.bond-n.bond)<.0051f);
    auto file=store.path+L"\\preferences.ini";
    WritePrivateProfileStringW(L"Desktop",L"Scenes",nullptr,file.c_str());
    WritePrivateProfileStringW(L"Desktop",L"NaturalSounds",nullptr,file.c_str());
    WritePrivateProfileStringW(L"Pals",L"V1",L"corrupt",file.c_str());
    Mind original;
    store.load(two,display,original);
    require(two.frequency==1);
    require(!two.natural&&two.muted&&two.volume==3);
    require(original.bond==Mind{}.bond&&original.dog[0].joy==Mind{}.dog[0].joy);
    puts("Local profile round trip and damaged memory recovery OK");
}
