#include "../src/panel.hpp"
#include <gdiplus.h>
using namespace pups;
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Gdiplus::GdiplusStartupInput gsi;ULONG_PTR gd;
    Gdiplus::GdiplusStartup(&gd,&gsi,nullptr);
    Bytes data=resource(101);Model model;model.read(data.data,data.size);
    Graphics graphics(model);Panel panel;Preferences prefs;
    prefs.outfit[0][0]=2;prefs.outfit[1][0]=5;prefs.outfit[1][1]=3;prefs.outfit[0][1]=1;
    for(float scale:{1.f,1.5f,2.f,.81f}){
        panel.scale=scale;
        for(int i=0;i<7;i++){
            panel.tab=std::array<Command,7>{ClosetTab,PlayTab,OptionsTab,ClosetTab,ScenesTab,MouseTab,MouseTab}[i];
            panel.choosing=i==3||i==6?1:0;
            panel.thumbnails(graphics,model,prefs);
            panel.draw(prefs,false,false);
            for(const auto& b:panel.buttons){
                if(panel.hit(int((b.x+b.w/2)*scale),int((b.y+b.h/2)*scale))!=b.command)
                    throw std::runtime_error("Unreachable menu action");
            }
            if(scale==1.5f){
                auto path=L"build/panel-"+std::to_wstring(i)+L".png";
                panel.content.png(path.c_str());
            }
        }
    }
    Gdiplus::GdiplusShutdown(gd);CoUninitialize();
}
