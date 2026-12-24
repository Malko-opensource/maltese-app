// Two always-on-top, non-activating Windows companions. All artwork and
// shaders live in the application resources. No browser, server or network.
#include "panel.hpp"
#include "life.hpp"
#include "audio.hpp"
#include "props.hpp"
#include "scenery.hpp"
#include <windowsx.h>
#include <shellapi.h>
#include <wtsapi32.h>
#include "storage.hpp"
#include <shellscalingapi.h>
#include <gdiplus.h>
#include <chrono>
#include <memory>
#include <cwchar>
#include <stdexcept>

namespace pups {
constexpr wchar_t brand[]=L"몰티즈랑 리트리버";
constexpr wchar_t windowType[]=L"MoonPalsDesktop.1.Overlay";
constexpr wchar_t ownerType[]=L"MoonPalsDesktop.1.Center";
constexpr UINT trayMsg=WM_APP+51, awaken=WM_APP+52;
using Clock=std::chrono::steady_clock;
using Time=Clock::time_point;
using Sec=std::chrono::duration<double>;
static double elapsed(Time a,Time b){return Sec(b-a).count();}
static int nearest(float x){return int(std::lround(x));}
static POINT cursor(){POINT pt{};GetCursorPos(&pt);return pt;}

struct Layer {
    HWND wnd=nullptr;
    HDC dc=nullptr;
    HGDIOBJ original=nullptr;
    HBITMAP surface=nullptr;
    uint32_t* pixels=nullptr;
    int w=0,h=0;
    bool shown=false;
    Layer()=default;
    Layer(const Layer&)=delete;
    Layer& operator=(const Layer&)=delete;
    ~Layer(){free();if(dc)DeleteDC(dc);}
    void free(){
        if(surface){
            SelectObject(dc,original);
            DeleteObject(surface);surface=nullptr;original=nullptr;
        }
    }
    void hide(){bool was=shown;shown=false;if(was)ShowWindow(wnd,SW_HIDE);}
    void pass(bool yes){
        LONG_PTR e=GetWindowLongPtrW(wnd,GWL_EXSTYLE);
        LONG_PTR dest=yes?e|WS_EX_TRANSPARENT:e&~LONG_PTR(WS_EX_TRANSPARENT);
        if(dest!=e)SetWindowLongPtrW(wnd,GWL_EXSTYLE,dest);
    }
    void top(bool yes){
        SetWindowPos(wnd,yes?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
    }
    void put(const Image& data,int x,int y,bool show=true,BYTE opacity=255){
        if(!dc)dc=CreateCompatibleDC(nullptr);
        if(!dc)throw std::runtime_error("Desktop DC");
        if(!surface||w<data.w||h<data.h||w>data.w*2){
            free();
            w=(data.w+15)/16*16;h=(data.h+31)/32*32;
            BITMAPINFO b{};
            b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
            b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
            surface=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
            if(!surface||!pixels)throw std::runtime_error("Transparent surface");
            original=SelectObject(dc,surface);
        }
        for(int j=0;j<data.h;j++)memcpy(pixels+w*j,data.pixels.data()+data.w*j,data.w*4);
        POINT screen{x,y},src{};
        SIZE size{data.w,data.h};
        BLENDFUNCTION blend{AC_SRC_OVER,0,opacity,AC_SRC_ALPHA};
        if(!UpdateLayeredWindow(wnd,nullptr,&screen,&size,dc,&src,0,&blend,ULW_ALPHA))
            throw std::runtime_error("Layered window update failed");
        if(!shown&&show){
            SetWindowPos(wnd,nullptr,0,0,0,0,SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
            shown=true;
        }
    }
};
struct Display {
    RECT work,bounds;
    HMONITOR id;
    float dpi;
    bool primary;
};
BOOL CALLBACK displayList(HMONITOR id,HDC,LPRECT,LPARAM data){
    auto& list=*reinterpret_cast<std::vector<Display>*>(data);
    MONITORINFO mi{sizeof(MONITORINFO),{},{},0};
    if(GetMonitorInfoW(id,&mi)){
        UINT dx=96,dy=96;
        if(FAILED(GetDpiForMonitor(id,MDT_EFFECTIVE_DPI,&dx,&dy)))dx=96;
        list.push_back({mi.rcWork,mi.rcMonitor,id,float(dx)/96,(mi.dwFlags&MONITORINFOF_PRIMARY)!=0});
    }
    return TRUE;
}
class Desktop {
    HINSTANCE instance=GetModuleHandleW(nullptr);
    HWND owner=nullptr;
    Layer dog[2],shade[2],backdrop,ball,knob,menu;
    MouseArt playArt;
    Scenery scene;
    Landmarks marks;
    Panel panel;
    Preferences prefs;
    Storage storage;
    Image dogImage[2],toyImage,ambient;
    Model model;
    std::unique_ptr<Graphics> gpu;
    World w;
    Audio audio;
    std::vector<Display> monitors;
    NOTIFYICONDATAW tray{};
    UINT shellReset=RegisterWindowMessageW(L"TaskbarCreated");
    int screen=0,front=-1,pressed=-1,retry=0;
    float unit=70;
    POINT downPt{},menuPt{};
    bool dragging=false,hidden=false,paused=false,zoomed=false,dirty=true;
    bool testing=false,hasTray=false,stopping=false,delayedResize=false,locked=false;
    bool trackLeave=false,registered=false;
    HANDLE frameTimer=nullptr;
    Time then=Clock::now(),systemCheck=then,soon=then;
    std::string fault;
    const Display& current()const{return monitors[screen];}
    const RECT& work()const{return current().work;}
    float localX(int x)const{return (x-work().left)/unit;}
    float localY(int y)const{return (y-work().top)/unit;}
    void initWindow(Layer& l,const wchar_t* name,bool accepts,bool panel=false){
        DWORD flags=WS_EX_LAYERED|WS_EX_TOPMOST|(panel?WS_EX_APPWINDOW:WS_EX_TOOLWINDOW);
        if(!panel)flags|=WS_EX_NOACTIVATE;
        if(!accepts)flags|=WS_EX_TRANSPARENT;
        l.wnd=CreateWindowExW(flags,windowType,name,WS_POPUP,0,0,1,1,nullptr,nullptr,instance,this);
        if(!l.wnd)throw std::runtime_error("Cannot create overlay window");
    }
    void openWindows(){
        WNDCLASSEXW wc{};
        wc.cbSize=sizeof(wc);wc.lpfnWndProc=route;wc.hInstance=instance;
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=ownerType;
        if(!RegisterClassExW(&wc))throw std::runtime_error("Window registration");
        wc.style=CS_DBLCLKS;wc.lpszClassName=windowType;
        if(!RegisterClassExW(&wc))throw std::runtime_error("Overlay registration");
        owner=CreateWindowExW(WS_EX_TOOLWINDOW,ownerType,brand,WS_POPUP,0,0,1,1,nullptr,nullptr,instance,this);
        if(!owner)throw std::runtime_error("Control window");
        initWindow(backdrop,L"작은 배경",false);
        initWindow(shade[0],L"몰티즈 그림자",false);
        initWindow(shade[1],L"리트리버 그림자",false);
        initWindow(dog[1],L"리트리버 · Retriever",true);
        initWindow(dog[0],L"몰티즈 · Maltese",true);
        initWindow(ball,L"장난감 공",false);
        initWindow(knob,L"터그 고리와 앞발",true);
        initWindow(menu,L"몰티즈랑 리트리버 · 설정",true,true);
    }
    void updateTray(bool create){
        if(testing)return;
        tray.cbSize=sizeof(tray);tray.hWnd=owner;tray.uID=1;
        tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
        tray.uCallbackMessage=trayMsg;
        tray.hIcon=(HICON)LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
        if(!tray.hIcon)tray.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
        std::wstring tip=brand;
        if(paused)tip+=L" · 멈춤";
        if(hidden)tip+=L" · 숨김";
        if(prefs.muted)tip+=L" · 음소거";
        if(prefs.pass)tip+=L" · 클릭 통과";
        wcsncpy(tray.szTip,tip.c_str(),std::size(tray.szTip)-1);
        hasTray=Shell_NotifyIconW(create?NIM_ADD:NIM_MODIFY,&tray);
        if(!hasTray&&!create)hasTray=Shell_NotifyIconW(NIM_ADD,&tray);
    }
    void arrange(){
        if(monitors.empty())return;
        bool top=prefs.onTop;
        backdrop.top(top);
        for(auto& l:shade)l.top(top);
        int f=(front==1?1:0);
        dog[1-f].top(top);dog[f].top(top);
        ball.top(top);knob.top(top);
        if(menu.shown)menu.top(true);
    }
    void displays(bool first=false){
        std::vector<Display> found;
        EnumDisplayMonitors(nullptr,nullptr,displayList,reinterpret_cast<LPARAM>(&found));
        if(found.empty())throw std::runtime_error("No Windows desktop");
        std::stable_sort(found.begin(),found.end(),[](const Display& a,const Display& b){
            if(a.primary!=b.primary)return a.primary;
            return a.bounds.left==b.bounds.left?a.bounds.top<b.bounds.top:a.bounds.left<b.bounds.left;
        });
        monitors.swap(found);
        if(screen>=int(monitors.size()))screen=0;
        float width=float(work().right-work().left),height=float(work().bottom-work().top);
        static const float sizes[]={45,71,98,134};
        unit=std::min({sizes[prefs.size]*current().dpi,width/7.65f,height/4.51f,223.f});
        if(hasPlace(w.routine))audio.silence();
        w.place(width/unit,height/unit,first);
        dirty=true;
        arrange();
    }


    void drawPanel(bool thumb=false){
        if(thumb||panel.art[0].w==0)panel.thumbnails(*gpu,model,prefs);
        panel.draw(prefs,paused,hidden);
        menu.put(panel.content,menuPt.x,menuPt.y,!testing);
    }
    void openPanel(POINT pt){
        if(testing)return;
        cancelGame();
        RECT r=work();
        float dpi=current().dpi;
        auto id=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
        for(auto& d:monitors)if(d.id==id){r=d.work;dpi=d.dpi;}
        panel.scale=std::min({dpi,float(r.right-r.left)/Panel::W,float(r.bottom-r.top)/Panel::H});
        int pw=int(ceilf(Panel::W*panel.scale)),ph=int(ceilf(Panel::H*panel.scale));
        menuPt.x=std::clamp<LONG>(pt.x-pw/2,r.left,max(r.left,r.right-pw));
        int above=pt.y-ph+int(7*panel.scale);
        menuPt.y=std::clamp<LONG>(above>=r.top?above:pt.y-int(22*panel.scale),r.top,max(r.top,r.bottom-ph));
        panel.hover=panel.focus=panel.down=NoCmd;
        drawPanel(true);
        menu.top(true);SetForegroundWindow(menu.wnd);SetFocus(menu.wnd);
    }
    void dismiss(){
        if(GetCapture()==menu.wnd)ReleaseCapture();
        menu.hide();panel.down=NoCmd;trackLeave=false;
    }
    void hideDogs(){
        audio.silence();
        for(auto& d:dog)d.hide();
        for(auto& s:shade)s.hide();
        ball.hide();backdrop.hide();knob.hide();
    }
    void dropRing(){
        w.releaseRing();
        if(GetCapture()==knob.wnd)ReleaseCapture();
        dirty=true;
    }
    void cancelGame(){
        if(w.playing()){
            w.stopMouse();dirty=true;
            knob.hide();ball.hide();
        }
        if(GetCapture()==knob.wnd)ReleaseCapture();
    }
    void samplePointer(float x,float y){
        w.point(x,y);
        w.hand.nearNose=playArt.closeToNose(w);
    }
    void endDrag(bool click=false){
        int which=pressed;pressed=-1;
        if(dragging){w.putDown();dirty=true;}
        else if(click&&which>=0){
            if(paused){paused=false;updateTray(false);}
            if(w.playing())w.mouseTap(which,playArt.touchesPaw(w));
            else w.tap(which);
            dirty=true;
        }
        dragging=false;
        if(GetCapture()==dog[0].wnd||GetCapture()==dog[1].wnd)ReleaseCapture();
    }
    void dress(){
        for(int i=0;i<2;i++){
            auto& m=w.dogs[i].m;
            m.headwear=w.worn[i][0]=prefs.outfit[i][0];
            m.neckwear=w.worn[i][1]=prefs.outfit[i][1];
            m.hat=m.headwear==1?1.f:0.f;
        }
    }
    void switchActivity(Routine r,int id=-1,bool manual=true){
        // Rain and wheel sounds may still be playing when an outing is
        // interrupted. Clear those voices immediately, including on a restart.
        if(hasPlace(w.routine))audio.silence();
        cancelGame();w.play(r,id,manual);
    }
    void perform(Command action){
        bool changed=false,close=false,newThumb=false;
        switch(action){
        case NoCmd:return;
        case Exit:
            audio.silence();stopping=true;
            PostQuitMessage(0);return;
        case Close:dismiss();return;
        case MouseFollow:case MouseTug:case MouseTreat:case MousePaw:case MouseSit:case MouseRoll:{
            if(prefs.pass)return;
            endDrag();cancelGame();
            paused=hidden=zoomed=false;
            if(hasPlace(w.routine))audio.silence();
            auto pt=cursor();w.point(localX(pt.x),localY(pt.y));
            w.mouseGame(MouseGame(action-MouseFollow),panel.choosing);
            close=true;break;
        }
        case Fetch:case Greet:case Feed:case Water:case Walk:case Rise:{
            paused=hidden=zoomed=false;
            endDrag();
            Routine r=action==Fetch?Routine::Fetch:action==Greet?Routine::Greet:action==Feed?Routine::Feast:
                      action==Water?Routine::Drink:action==Walk?Routine::Walk:Routine::Rise;
            POINT pt=cursor();
            if(action==Greet)w.point(localX(pt.x),localY(pt.y));
            switchActivity(r);close=true;break;
        }
        case Hide:
            endDrag();cancelGame();hidden=!hidden;if(hidden)hideDogs();
            close=true;break;
        case Pause:
            endDrag();cancelGame();paused=!paused;
            if(paused)audio.silence();
            if(hidden){hidden=false;paused=false;}
            break;
        case ToGarden:case ToRain:case ToSnow:case ToCinema:case ToStars:case ToTrain:
            paused=hidden=zoomed=false;
            endDrag();switchActivity(inPlace(action-ToGarden));close=true;break;
        case ManualOnly:case Sometimes:case Often:
            prefs.frequency=w.frequency=action-ManualOnly;changed=true;break;
        case GoToMouse:case MouseTab:case ScenesTab:case PlayTab:case ClosetTab:case OptionsTab:
            panel.tab=action==GoToMouse?MouseTab:action;panel.hover=NoCmd;
            if(action==GoToMouse)panel.focus=NoCmd;
            newThumb=panel.tab==ClosetTab||panel.tab==ScenesTab||panel.tab==MouseTab;break;
        case Maltese:case Retriever:
            panel.choosing=action==Retriever;newThumb=true;break;
        case SoftSound:case NaturalSound:
        case SoundOff:case SoundLow:case SoundMid:case SoundHigh:case ToggleSound:{
            bool style=action==SoftSound||action==NaturalSound;
            if(style)w.sounds.natural=prefs.natural=action==NaturalSound;
            else if(action==ToggleSound)prefs.muted=!prefs.muted;
            else if(action==SoundOff)prefs.muted=true;
            else {prefs.muted=false;prefs.volume=action-SoundOff;}
            if(!prefs.sound())audio.silence();
            else if(!testing&&!paused&&!hidden&&!locked&&!zoomed&&action!=ToggleSound){
                Sounds test;
                test.natural=prefs.natural;
                if(style)test.put(prefs.natural?Fx::Tread:Fx::Plip,0,.5f,.39f,1.047f,Sounds::Paws,0);
                else test.bark(0,.5f,true,.53f);
                audio.play(test,prefs.sound());
            }
            changed=true;break;
        }
        case UseEffects:prefs.effects=!prefs.effects;changed=true;break;
        case Economy:prefs.economy=!prefs.economy;changed=true;break;
        case Head0:case Head1:case Head2:case Head3:case Head4:case Head5:
        case Neck0:case Neck1:case Neck2:case Neck3:
        case ClearLook:case Surprise:{
            auto& gear=prefs.outfit[panel.choosing];
            if(action==ClearLook)gear[0]=gear[1]=0;
            else if(action==Surprise){
                gear[0]=1+w.random.pick(5);gear[1]=1+w.random.pick(3);
            }else if(action<Neck0)gear[0]=action-Head0;
            else gear[1]=action-Neck0;
            dress();changed=newThumb=true;break;
        }
        case Pass:
            endDrag();cancelGame();prefs.pass=!prefs.pass;
            for(auto& d:dog)d.pass(prefs.pass);
            break;
        case OnTop:
            prefs.onTop=!prefs.onTop;arrange();changed=true;break;
        case NextMonitor:
            endDrag();cancelGame();screen=(screen+1)%int(monitors.size());
            displays(true);changed=true;close=true;hidden=false;break;
        case Roam:
            w.roaming=prefs.roam=!prefs.roam;
            switchActivity(Routine::Roam,-1,false);
            for(auto& d:w.dogs)d.targetY=w.roaming?w.ground(w.floor*.67f):w.floor-.17f;
            changed=true;break;
        case Small:case Medium:case Large:case Huge:
            if(prefs.size!=action-Small){endDrag();cancelGame();prefs.size=action-Small;displays();changed=true;}break;
        case Quiet:case Normal:case Lively:
            w.energy=prefs.energy=action-Quiet;
            if(!paused)switchActivity(Routine::Roam,-1,false);
            changed=true;break;
        }
        if(changed&&!testing)storage.save(prefs,screen);
        if(close)dismiss();
        else if(menu.shown)drawPanel(newThumb);
        dirty=true;then=Clock::now();
        updateTray(false);
    }
    void trayMenu(){
        dismiss();cancelGame();
        HMENU popup=CreatePopupMenu();
        if(!popup)return;
        auto add=[&](int id,const wchar_t* a,bool checked=false){
            AppendMenuW(popup,MF_STRING|(checked?MF_CHECKED:0),id,a);
        };
        auto sep=[&]{AppendMenuW(popup,MF_SEPARATOR,0,nullptr);};
        add(200,L"꾸미기와 설정 열기");SetMenuDefaultItem(popup,200,FALSE);
        sep();
        add(ToggleSound,prefs.muted?L"소리 켜기":L"소리 끄기");
        add(Pass,L"클릭 통과",prefs.pass);
        add(OnTop,L"항상 위에 표시",prefs.onTop);
        if(monitors.size()>1)add(NextMonitor,L"다음 모니터로 이동");
        if(!hidden)add(Pause,paused?L"다시 놀기":L"잠시 멈추기");
        add(Hide,hidden?L"다시 보이기":L"숨기기");
        sep();add(Exit,L"종료");
        POINT pt=cursor();SetForegroundWindow(owner);
        int pick=TrackPopupMenuEx(popup,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY|TPM_BOTTOMALIGN,pt.x,pt.y,owner,nullptr);
        DestroyMenu(popup);
        PostMessageW(owner,WM_NULL,0,0);
        if(pick==200)openPanel(pt);else if(pick)perform(Command(pick));
        then=Clock::now();
    }
    Vec mouth[2]{};
    void drawDog(int id){
        auto& d=w.dogs[id];auto& p=dogImage[id];
        const Frame f=Frame::pup(unit*dogScale(id));
        auto pose=solve(model,d.m);
        Motion display=d.m;
        if(!prefs.effects)display.heart=display.glow=0;
        mouth[id]=pose.ball;
        if(hasPlace(w.routine)||w.playing())marks.update(w,id,pose);
        // The object at the lips always belongs to the separate prop layer.
        gpu->draw(p,f,display,pose,true);
        int x=work().left+nearest(d.x*unit-f.ox);
        int y=work().top+nearest((d.y-d.height)*unit-f.oy);
        // Put the soft shadow in a separate mouse-transparent layer. The
        // empty part of a pet's window has zero alpha and never steals input.
        int base=f.y(.43f);
        ambient.reset(p.w,p.h-base);
        for(int j=base;j<p.h;j++){
            for(int k=0;k<p.w;k++){
                auto& pixel=p.at(k,j);
                bool soft=(pixel>>24)<113;
                ambient.at(k,j-base)=soft?pixel:0;
                if(soft)pixel=0;
            }
        }
        if(d.height<.004f&&!d.held)shade[id].put(ambient,x,y+base,!testing);
        else shade[id].hide();
        dog[id].put(p,x,y,!testing);
    }
    void draw(){
        if(hidden||locked||zoomed){hideDogs();return;}
        drawDog(1);drawDog(0);
        auto prop=presentedToy(w,mouth);
        // The background and loose props never receive pointer input. Props
        // reuse the toy window because an outing never has a fetch ball.
        bool showing=scene.draw(w,marks,unit,prefs.effects);
        if(showing){
            int x=work().left+nearest(w.anchor*unit-scene.width()*.5f);
            int y=work().top+nearest((w.lane-placeTop)*unit);
            BYTE alpha=BYTE(nearest(255*scene.opacity));
            backdrop.put(scene.back,x,y,!testing,alpha);
            ball.put(scene.front,x,y,!testing,alpha);
        }else backdrop.hide();
        playArt.draw(w,marks,unit,prefs.effects);
        if(w.playing()&&playArt.canGrab&&!prefs.pass){
            knob.put(playArt.handle,work().left+playArt.hx,work().top+playArt.hy,!testing);
        }else{
            if(GetCapture()==knob.wnd)ReleaseCapture();
            knob.hide();
        }
        if(playArt.shown){
            ball.put(playArt.detail,work().left+playArt.x,work().top+playArt.y,!testing);
        }else if(!showing&&prop.visible&&prop.size>.01f){
            float u=unit;
            Frame f=Frame::toy(u,prop.h,prop.mesh);
            gpu->toy(toyImage,f,prop.h,prop.rotation,prop.size,prop.mesh,prop.flaps);
            ball.put(toyImage,work().left+nearest(prop.x*unit-f.ox),work().top+nearest(prop.y*unit-f.oy),!testing);
        }else if(!showing)ball.hide();
        int old=front;
        if(w.grip>=0)front=w.grip;
        else if(front<0||std::abs(w.dogs[0].y-w.dogs[1].y)>.064f)
            front=w.dogs[0].y>=w.dogs[1].y?0:1;
        if(front!=old)arrange();
        dirty=false;
    }


    bool fullScreen()const{
        HWND win=GetForegroundWindow();
        if(!win||win==GetShellWindow()||win==GetDesktopWindow()||!IsWindowVisible(win)||IsIconic(win))return false;
        DWORD pid=0;
        GetWindowThreadProcessId(win,&pid);
        if(pid==GetCurrentProcessId())return false;
        RECT r{};
        if(!GetWindowRect(win,&r))return false;
        RECT b=current().bounds;
        if(r.left>b.left||r.top>b.top||r.bottom<b.bottom||r.right<b.right)return false;
        wchar_t name[128]{};
        GetClassNameW(win,name,128);
        if(!wcscmp(name,L"Progman")||!wcscmp(name,L"WorkerW")||!wcscmp(name,L"Shell_TrayWnd"))return false;
        // A maximized document with a visible caption isn't a fullscreen game.
        if(IsZoomed(win)&&(GetWindowLongPtrW(win,GWL_STYLE)&WS_CAPTION))return false;
        return true;
    }
    void monitorDesktop(){
        if(delayedResize){
            delayedResize=false;
            endDrag();cancelGame();dismiss();displays();
        }
        if(!hasTray)updateTray(true);
        bool full=!menu.shown&&!dragging&&fullScreen();
        if(full!=zoomed){
            zoomed=full;dirty=true;
            if(full){endDrag();cancelGame();hideDogs();}
        }
    }
    void menuKey(WPARAM key){
        switch(key){
        case VK_ESCAPE:dismiss();return;
        case VK_RETURN:case VK_SPACE:if(panel.focus!=NoCmd)perform(panel.focus);return;
        case VK_TAB:case VK_DOWN:case VK_UP:case VK_RIGHT:case VK_LEFT:
            panel.focusNext(key==VK_UP||key==VK_LEFT||(key==VK_TAB&&GetKeyState(VK_SHIFT)<0)?-1:1);
            panel.hover=NoCmd;drawPanel();return;
        }
    }
    LRESULT events(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        if(stopping)return DefWindowProcW(h,msg,wp,lp);
        if(msg==WM_CLOSE){
            if(h==menu.wnd)dismiss();
            else perform(Exit);
            return 0;
        }
        if(msg==WM_QUERYENDSESSION)return TRUE;
        if(h==owner){
            if(shellReset&&msg==shellReset){hasTray=false;updateTray(true);return 0;}
            switch(msg){
                case WM_ENDSESSION:if(wp)perform(Exit);return 0;
                case WM_WTSSESSION_CHANGE:
                    if(wp==WTS_SESSION_LOCK||wp==WTS_REMOTE_DISCONNECT||wp==WTS_CONSOLE_DISCONNECT){
                        locked=true;endDrag();cancelGame();dismiss();hideDogs();
                    }else if(wp==WTS_SESSION_UNLOCK||wp==WTS_CONSOLE_CONNECT||wp==WTS_REMOTE_CONNECT){
                        locked=false;delayedResize=true;dirty=true;systemCheck=Time{};
                    }
                    return 0;
                case WM_DISPLAYCHANGE:case WM_SETTINGCHANGE:case WM_DPICHANGED:
                    delayedResize=true;systemCheck=Time{};return 0;
                case trayMsg:
                    if(lp==WM_RBUTTONUP||lp==WM_CONTEXTMENU)trayMenu();
                    else if(lp==WM_LBUTTONUP)openPanel(cursor());
                    return 0;
                case awaken:
                    hidden=paused=zoomed=false;dirty=true;updateTray(false);openPanel(cursor());
                    return 0;
            }
        }
        if(h==menu.wnd){
            auto at=[&](){return panel.hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));};
            switch(msg){
            case WM_ACTIVATE:
                if(LOWORD(wp)==WA_INACTIVE&&menu.shown)dismiss();
                return 0;
            case WM_KEYDOWN:menuKey(wp);return 0;
            case WM_MOUSEMOVE:{
                if(!trackLeave){
                    TRACKMOUSEEVENT e{sizeof(e),TME_LEAVE,h,0};
                    trackLeave=TrackMouseEvent(&e)!=0;
                }
                Command over=at();
                if(over!=panel.hover||panel.focus!=NoCmd){
                    panel.hover=over;panel.focus=NoCmd;drawPanel();
                }
                return 0;
            }
            case WM_MOUSELEAVE:trackLeave=false;panel.hover=NoCmd;if(menu.shown)drawPanel();return 0;
            case WM_SETCURSOR:
                SetCursor(LoadCursorW(nullptr,panel.hover!=NoCmd?IDC_HAND:IDC_ARROW));return TRUE;
            case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
                panel.down=at();
                if(panel.down!=NoCmd){SetCapture(h);drawPanel();}
                return 0;
            case WM_LBUTTONUP:{
                Command cmd=panel.down;
                panel.down=NoCmd;
                if(GetCapture()==h)ReleaseCapture();
                if(cmd!=NoCmd&&cmd==at())perform(cmd);
                else if(menu.shown)drawPanel();
                return 0;
            }
            case WM_CAPTURECHANGED:
                if(panel.down!=NoCmd){panel.down=NoCmd;if(menu.shown)drawPanel();}
                return 0;
            case WM_RBUTTONUP:dismiss();return 0;
            }
        }
        if(h==knob.wnd){
            // Only a visible loop or a raised paw has a nonzero hit mask.
            switch(msg){
            case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
            case WM_SETCURSOR:SetCursor(LoadCursorW(nullptr,w.hand.holding?IDC_SIZEALL:IDC_HAND));return TRUE;
            case WM_LBUTTONDBLCLK:case WM_LBUTTONDOWN:{
                if(prefs.pass||!playArt.canGrab||!w.playing())return 0;
                auto pt=cursor();samplePointer(localX(pt.x),localY(pt.y));
                if(w.takeRing(playArt.handleX,playArt.handleY))SetCapture(h);
                else if(playArt.touchesPaw(w))w.mouseTap(w.leader,true);
                dirty=true;return 0;
            }
            case WM_RBUTTONUP:cancelGame();return 0;
            case WM_LBUTTONUP:case WM_CANCELMODE:case WM_CAPTURECHANGED:
                if(w.hand.holding)dropRing();
                return 0;
            }
        }
        int id=h==dog[0].wnd?0:h==dog[1].wnd?1:-1;
        if(id>=0){
            if(msg==WM_NCHITTEST&&prefs.pass)return HTTRANSPARENT;
            switch(msg){
            case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
            case WM_SETCURSOR:SetCursor(LoadCursorW(nullptr,dragging?IDC_SIZEALL:IDC_HAND));return TRUE;
            case WM_RBUTTONUP:
                if(pressed<0&&!prefs.pass){
                    panel.choosing=id;
                    if(w.playing())cancelGame();
                    else openPanel(cursor());
                }
                return 0;
            case WM_LBUTTONDBLCLK:
                if(prefs.pass||w.playing())return 0;
                dismiss();endDrag();
                paused=false;switchActivity(Routine::Trick,id);updateTray(false);dirty=true;
                return 0;
            case WM_LBUTTONDOWN:
                if(!prefs.pass){
                    dismiss();pressed=id;downPt=cursor();
                    samplePointer(localX(downPt.x),localY(downPt.y));
                    SetCapture(h);
                }
                return 0;
            case WM_MOUSEMOVE:
                if(pressed==id&&(wp&MK_LBUTTON)){
                    POINT point=cursor();
                    if(!dragging&&hypotf(float(point.x-downPt.x),float(point.y-downPt.y))>4.f*current().dpi){
                        if(paused){paused=false;updateTray(false);}
                        dragging=true;
                        if(hasPlace(w.routine))audio.silence();
                        cancelGame();
                        w.carry(id,localX(downPt.x),localY(downPt.y));
                    }
                    if(dragging)w.carry(id,localX(point.x),localY(point.y));
                }
                return 0;
            case WM_LBUTTONUP:if(pressed==id)endDrag(true);return 0;
            case WM_CANCELMODE:case WM_CAPTURECHANGED:if(pressed==id)endDrag();return 0;
            }
        }
        return DefWindowProcW(h,msg,wp,lp);
    }
    static LRESULT CALLBACK route(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        auto self=reinterpret_cast<Desktop*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Desktop*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(!self)return DefWindowProcW(h,msg,wp,lp);
        try{return self->events(h,msg,wp,lp);}
        catch(const std::exception& e){self->fault=e.what();self->stopping=true;PostQuitMessage(2);return 0;}
    }


    void waitFor(double seconds){
        if(seconds<=0)return;
        DWORD ms=static_cast<DWORD>(ceil(seconds*1000));
        if(frameTimer&&ms<180){
            LARGE_INTEGER after;
            after.QuadPart=-std::max<LONGLONG>(1,LONGLONG(seconds*10000000.));
            if(SetWaitableTimer(frameTimer,&after,0,nullptr,nullptr,FALSE)){
                MsgWaitForMultipleObjectsEx(1,&frameTimer,ms+3,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                return;
            }
        }
        MsgWaitForMultipleObjectsEx(0,nullptr,ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    double rate()const{
        if(gpu->software)return prefs.size>1?14:21;
        if(prefs.economy)return (w.dogs[0].m.asleep>.94f&&w.dogs[1].m.asleep>.94f)?9:24;
        if(dragging||w.playing())return 60;
        if(w.dogs[0].m.asleep>.95f&&w.dogs[1].m.asleep>.95f)return 19;
        bool active=w.routine!=Routine::Roam;
        for(auto& d:w.dogs){
            if(d.m.speed>.13f||d.m.belly>.02f||d.m.scratch>.02f||d.m.shake>.02f||d.hop>=0||d.pet>.01f||d.lid>0)active=true;
        }
        return active?(prefs.energy==0?40:50):28;
    }
    void renderFrame(){
        try{draw();retry=0;}
        catch(const std::exception&){
            // Resume after a graphics adapter change. WARP works on desktops
            // where an accelerated Direct3D context is no longer available.
            if(++retry>2)throw;
            gpu.reset();
            gpu=std::make_unique<Graphics>(model,retry>1);
            dirty=true;
        }
    }
public:
    Desktop(bool test):w(test?763:GetTickCount()),testing(test){
        if(!testing)storage.init(prefs,screen,w.mind);
        auto data=resource(101);model.read(data.data,data.size);
        gpu=std::make_unique<Graphics>(model);
        w.frequency=prefs.frequency;
        w.energy=prefs.energy;w.roaming=prefs.roam;w.sounds.natural=prefs.natural;dress();
        openWindows();
        displays(true);
        if(!testing){
            registered=WTSRegisterSessionNotification(owner,NOTIFY_FOR_THIS_SESSION)!=0;
            frameTimer=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_MODIFY_STATE|SYNCHRONIZE);
            updateTray(true);
            monitorDesktop();
        }
        w.tick(1.f/120.f);
        draw();then=soon=systemCheck=Clock::now();
    }
    ~Desktop(){
        stopping=true;
        if(registered)WTSUnRegisterSessionNotification(owner);
        if(hasTray)Shell_NotifyIconW(NIM_DELETE,&tray);
        if(frameTimer)CloseHandle(frameTimer);
        for(auto wnd:{menu.wnd,knob.wnd,ball.wnd,dog[0].wnd,dog[1].wnd,shade[0].wnd,shade[1].wnd,backdrop.wnd,owner}){
            SetWindowLongPtrW(wnd,GWLP_USERDATA,0);
            DestroyWindow(wnd);
        }
        UnregisterClassW(windowType,instance);
        UnregisterClassW(ownerType,instance);
    }
    int checkDesktop(){
        auto require=[](bool ok){if(!ok)throw std::runtime_error("Desktop verification");};
        require(testing&&!IsWindowVisible(dog[0].wnd)&&!IsWindowVisible(dog[1].wnd));
        require(!monitors.empty()&&unit>=1);
        require(prefs.sound()==1);
        perform(SoundMid);perform(ToggleSound);require(!prefs.sound());
        perform(ToggleSound);require(prefs.sound()==2);
        perform(SoundHigh);perform(SoundOff);require(prefs.volume==3&&prefs.muted);
        perform(NaturalSound);require(w.sounds.natural&&prefs.natural&&prefs.muted&&!prefs.sound());
        perform(SoundLow);require(prefs.sound()==1&&w.sounds.natural);
        perform(SoftSound);require(!prefs.natural&&!w.sounds.natural&&prefs.sound()==1);
        for(auto action:{Small,Medium,Large,Huge,Quiet,Normal,Lively,Medium,Pass,Pass,
                         OnTop,OnTop,Roam,Roam,Fetch,Greet,Hide,Hide,Pause,Pause,Feed,Water,Walk,Rise,
                         UseEffects,Economy,ClosetTab,Head1,Head4,Neck3,Retriever,Surprise,ClearLook,OptionsTab,PlayTab}){
            perform(action);w.tick(.072f);draw();
            require(!IsWindowVisible(dog[0].wnd));
            require(bool(GetWindowLongPtrW(dog[1].wnd,GWL_EXSTYLE)&WS_EX_TRANSPARENT)==prefs.pass);
        }
        for(auto layer:{backdrop.wnd,ball.wnd})
            require(GetWindowLongPtrW(layer,GWL_EXSTYLE)&WS_EX_TRANSPARENT);
        perform(ScenesTab);drawPanel(true);
        for(auto b:panel.buttons)require(panel.hit(b.x+b.w/2,b.y+b.h/2)==b.command);
        for(auto rate:{Often,ManualOnly,Sometimes}){
            perform(rate);require(w.frequency==rate-ManualOnly&&w.frequency==prefs.frequency);
        }
        for(int k=0;k<placeCount;k++){
            perform(Command(ToGarden+k));
            for(int n=0;n<99&&(!w.stage||w.time<1.24f);n++)w.tick(.15f);
            draw();
            require(w.routine==inPlace(k)&&scene.opacity>.98f&&!IsWindowVisible(backdrop.wnd));
            require(!IsWindowVisible(ball.wnd)&&!IsWindowVisible(menu.wnd));
            perform(Pause);require(paused);perform(Pause);
            perform(Hide);draw();require(hidden&&!backdrop.shown&&!ball.shown);perform(Hide);draw();
        }
        for(int i=0;i<2;i++){
            w.carry(i,w.dogs[i].x,w.dogs[i].y-1.f);
            w.carry(i,2.f,w.h*.3f);w.tick(.6f);draw();w.putDown();
            for(int t=0;t<12;t++)w.tick(.22f);
            require(w.grip<0&&w.dogs[i].height<.002f);
        }
        perform(GoToMouse);drawPanel(true);require(panel.tab==MouseTab);
        for(auto b:panel.buttons)require(panel.hit(b.x+b.w/2,b.y+b.h/2)==b.command);
        for(int who:{0,1}){
            perform(who?Retriever:Maltese);
            for(auto action:{MouseFollow,MouseTug,MouseTreat,MousePaw,MouseSit,MouseRoll}){
                perform(action);require(w.playing()&&w.leader==who);
                samplePointer(w.w*.44f,w.h*.5f);
                for(int j=0;j<47&&(!w.stage||w.time<.97f);j++)w.tick(.123f);
                draw();
                require(!IsWindowVisible(knob.wnd)&&!IsWindowVisible(ball.wnd));
                if(action==MouseTug||action==MousePaw){
                    require(playArt.canGrab);
                    samplePointer(playArt.handleX,playArt.handleY);
                    if(action==MouseTug){
                        require(w.takeRing());
                        samplePointer(w.mouseX+w.dir,w.mouseY-.43f);w.tick(.18f);draw();
                        require(w.hand.holding&&w.hand.pull>.28f);
                        events(knob.wnd,WM_CANCELMODE,0,0);
                        require(!w.hand.holding);
                    }else{
                        require(playArt.touchesPaw(w));
                        pressed=who;endDrag(true);w.tick(.14f);
                        require(w.stage==2);
                    }
                }else if(action==MouseTreat){
                    samplePointer(playArt.lipX,playArt.lipY);w.tick(.181f);
                    require(w.stage==3);
                }else if(action!=MouseFollow){
                    pressed=who;endDrag(true);w.tick(.11f);require(w.stage==2);
                }
                events(dog[who].wnd,WM_RBUTTONUP,0,0);
                require(!w.playing()&&!w.hand.holding);
            }
        }
        perform(MouseTug);perform(Pass);perform(MousePaw);require(!w.playing()&&prefs.pass);
        drawPanel();require(panel.hit(int(151*panel.scale),int(502*panel.scale))==Pass);perform(Pass);
        perform(MouseFollow);perform(Pause);require(!w.playing()&&paused);perform(Pause);
        perform(MousePaw);perform(Hide);require(!w.playing()&&hidden);perform(Hide);
        perform(MouseTug);perform(Feed);require(w.routine==Routine::Feast);
        drawPanel(true);
        for(auto b:panel.buttons)require(panel.hit(b.x+b.w/2,b.y+b.h/2)==b.command);
        require(!menu.shown&&fault.empty());
        return 0;
    }
    int run(bool settings){
        if(testing)return checkDesktop();
        if(settings)openPanel(cursor());
        while(!stopping){
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT){stopping=true;break;}
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(stopping)break;
            auto now=Clock::now();
            if(now>=systemCheck){
                monitorDesktop();
                systemCheck=now+std::chrono::milliseconds(780);
            }
            bool off=hidden||locked||zoomed;
            if(off||paused){
                if(off)hideDogs();
                else if(dirty)renderFrame();
                then=soon=now;
                waitFor(elapsed(Clock::now(),systemCheck));
                continue;
            }
            if(dirty||now>=soon){
                auto pt=cursor();
                samplePointer(localX(pt.x),localY(pt.y));
                // A non-activating layered window can lose capture when the
                // pointer crosses another app. Only check the held button
                // for the duration of a grab that started on our ring.
                if(w.hand.holding){
                    int button=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
                    if(!(GetAsyncKeyState(button)&0x8000))dropRing();
                }
                w.tick(float(std::min(.088,elapsed(then,now))));
                audio.play(w.sounds,prefs.sound());
                then=now;
                renderFrame();
                auto budget=std::chrono::duration_cast<Clock::duration>(Sec(1./rate()));
                soon=now+budget;
                if(soon<Clock::now())soon=Clock::now()+std::chrono::milliseconds(3);
            }
            waitFor(elapsed(Clock::now(),soon));
        }
        if(!fault.empty())throw std::runtime_error(fault);
        storage.remember(w.mind);
        return 0;
    }
};
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR command,int){
    using namespace pups;
    bool testing=wcscmp(command,L"--check")==0;
    bool quit=wcscmp(command,L"--quit")==0;
    HANDLE guard=nullptr;
    if(!testing){
        guard=CreateMutexW(nullptr,FALSE,L"Local\\MaltesePals.Single.1");
        if(guard&&GetLastError()==ERROR_ALREADY_EXISTS){
            HWND parent=FindWindowW(ownerType,brand);
            if(parent){
                DWORD pid;GetWindowThreadProcessId(parent,&pid);
                if(quit)PostMessageW(parent,WM_CLOSE,0,0);
                else {
                    AllowSetForegroundWindow(pid);
                    PostMessageW(parent,awaken,0,0);
                }
            }
            CloseHandle(guard);return 0;
        }
        if(quit){if(guard)CloseHandle(guard);return 0;}
    }
    int result=1;
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Gdiplus::GdiplusStartupInput info;
    ULONG_PTR token=0;
    try{
        check(com,"Windows COM");
        if(Gdiplus::GdiplusStartup(&token,&info,nullptr)!=Gdiplus::Ok)throw std::runtime_error("GDI+");
        Desktop app(testing);
        result=app.run(wcscmp(command,L"--settings")==0);
    }catch(const std::exception& e){
        std::string details=e.what();
        if(!testing){
            std::wstring text=L"강아지를 화면에 표시할 수 없어요.\n다시 실행해 주세요.\n\n";
            text.append(details.begin(),details.end());
            MessageBoxW(nullptr,text.c_str(),brand,MB_OK|MB_ICONERROR);
        }else fprintf(stderr,"%s\n",e.what());
    }
    if(token)Gdiplus::GdiplusShutdown(token);
    if(SUCCEEDED(com))CoUninitialize();
    if(guard)CloseHandle(guard);
    return result;
}
