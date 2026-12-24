#include "panel.hpp"
#include "scenery.hpp"
#include <gdiplus.h>
namespace pups {
namespace gd=Gdiplus;
Command Panel::hit(int x,int y)const{
    for(auto b:buttons)if(b.hit(x/scale,y/scale))return b.command;
    return NoCmd;
}
void Panel::focusNext(int dir){
    int n=int(buttons.size());
    int i=0;
    while(i<n&&buttons[i].command!=focus)i++;
    focus=buttons[i==n?(dir>0?1:n-1):(i+dir+n)%n].command;
}
void Panel::thumbnails(Graphics& gpu,const Model& model,const Preferences& prefs){
    for(int j=0;j<2;j++){
        Motion m;
        m.id=j;m.yaw=j?-.36f:.318f;m.look=-.44f*m.yaw;
        m.perch=1;m.ears=j?.68f:.29f;m.joy=.42f;
        m.tilt=j?-.158f:.127f;m.smile=j?.0f:1.f;
        m.headwear=prefs.outfit[j][0];m.neckwear=prefs.outfit[j][1];
        m.hat=m.headwear==1;m.blush=.45f;
        Frame f=Frame::pup(93.f);
        gpu.draw(art[j],f,m,solve(model,m));
    }
    if(tab==MouseTab&&!tricks[choosing][0].w){
        // Portraits use the same skeleton, face and toys as the desktop.
        MouseArt play;
        for(int k=0;k<6;k++){
            int i=choosing;
            World w(5103);
            w.place(14,7,true);
            w.dogs[i].x=5.f;w.dogs[1-i].x=9.25f;
            w.point(6.f,4.96f);
            w.mouseGame(MouseGame(k),i);
            if(k>=4)w.mouseTap(i);
            float peak=std::array<float,6>{.54f,1.43f,.93f,1.31f,1.024f,1.59f}[k];
            for(int j=0;j<int(peak*60);j++)w.tick(1/60.f);
            auto& d=w.dogs[i];
            float u=k==1?36.5f:k==5?38.f:k==0?44.f:48.f;
            int side=151;
            Image& icon=tricks[i][k];
            icon.reset(side,side);icon.clear();
            if(k==0){
                d.m.yaw=.83f;d.m.look=-.387f;d.m.pitch=-.19f;
                d.m.stepWeight=1;d.m.stride=.22f;d.m.speed=3;
            }
            auto pose=solve(model,d.m);
            Frame f=Frame::pup(u*dogScale(i));
            Image p;gpu.draw(p,f,d.m,pose,true);
            int x=int(lroundf(side*.5f-(k==1?.734f:k==0?.367f:k==2?.158f:k==5?.159f:0.f)*u-u*d.x));
            int y=int(lroundf((k==5?109.f:k==1?121.f:134.f)-u*(d.y-d.height)));
            icon.over(p,x+int(lroundf(d.x*u-f.ox)),y+int(lroundf((d.y-d.height)*u-f.oy)));
            if(k==1||k==2){
                Landmarks marks;marks.update(w,i,pose);
                if(k==2)w.point(d.x+1.01f,d.y-1.295f);
                play.draw(w,marks,u);
                if(play.shown)icon.over(play.detail,x+play.x,y+play.y);
                if(play.canGrab)icon.over(play.handle,x+play.hx,y+play.hy);
            }
        }
    }
    if(tab==ScenesTab&&!scenes[placeCount-1].w){
        for(int k=0;k<placeCount;k++)Scenery::still(scenes[k],gpu,model,k,32.f);
    }
    if(tab==ClosetTab&&samples[choosing][0].w==0){
        for(int k=0;k<10;k++){
            Motion m;m.id=choosing;m.perch=1;m.ears=.32f;m.yaw=-.221f;
            m.look=.143f;m.blush=.5f;m.smile=choosing?.11f:.91f;
            m.headwear=k>=6?0:k;m.neckwear=k>=6?k-6:0;m.hat=m.headwear==1;
            m.tilt=-.041f;
            Frame f=Frame::pup(51.f);
            gpu.draw(samples[choosing][k],f,m,solve(model,m));
        }
    }
}
namespace {
using Point=gd::PointF;
using Color=gd::Color;
using Rect=gd::RectF;
constexpr int ink=0x392c28,soft=0x786963,accent=0x29675a,stroke=0x49342b;
Color tone(int hex,int a=255){return Color((BYTE)a,(hex>>16)&255,(hex>>8)&255,hex&255);}
void round(gd::GraphicsPath& p,float x,float y,float w,float h,float r){
    float d=2*r;
    p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
    p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
}
struct Paint{
    gd::Graphics& g;
    void circle(float x,float y,float r,int c,int a=255){
        gd::SolidBrush b(tone(c,a));g.FillEllipse(&b,x-r,y-r,r*2,r*2);
    }
    void oval(float x,float y,float w,float h,int c){
        gd::SolidBrush b(tone(c));g.FillEllipse(&b,x,y,w,h);
    }
    void pill(float x,float y,float w,float h,float r,int c,int a=255){
        gd::SolidBrush b(tone(c,a));gd::GraphicsPath path;
        round(path,x,y,w,h,r);g.FillPath(&b,&path);
    }
    void edge(float x,float y,float w,float h,float r,int c,float width=1,int alpha=255){
        gd::Pen pen(tone(c,alpha),width);gd::GraphicsPath p;
        round(p,x,y,w,h,r);g.DrawPath(&pen,&p);
    }
    void line(float x,float y,float ex,float ey,int c,float w){
        gd::Pen pen(tone(c),w);
        pen.SetStartCap(gd::LineCapRound);pen.SetEndCap(gd::LineCapRound);
        g.DrawLine(&pen,x,y,ex,ey);
    }
    void path(gd::GraphicsPath& p,int c,int outline=0,float thick=1.7f){
        gd::SolidBrush brush(tone(c));g.FillPath(&brush,&p);
        if(outline){
            gd::Pen pen(tone(outline),thick);
            pen.SetLineJoin(gd::LineJoinRound);
            g.DrawPath(&pen,&p);
        }
    }
    void word(const wchar_t* str,float x,float y,float w,float h,float size,int c,bool bold=false,bool centered=false){
        gd::FontFamily family(L"Malgun Gothic");
        const auto* familyPtr=family.IsAvailable()?&family:gd::FontFamily::GenericSansSerif();
        gd::Font font(familyPtr,size,bold?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
        gd::StringFormat fmt(gd::StringFormat::GenericTypographic());
        fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap|gd::StringFormatFlagsNoClip);
        fmt.SetAlignment(centered?gd::StringAlignmentCenter:gd::StringAlignmentNear);
        fmt.SetLineAlignment(gd::StringAlignmentCenter);
        gd::SolidBrush rgb(tone(c));
        g.DrawString(str,-1,&font,Rect(x,y,w,h),&fmt,&rgb);
    }
    void star(float x,float y,float r,int fill,int outline=0){
        gd::GraphicsPath p;
        p.AddBezier(x,y-r,x+r*.10f,y-r*.19f,x+r*.21f,y-r*.16f,x+r*.81f,y);
        p.AddBezier(x+r*.81f,y,x+r*.2f,y+.1f*r,x+.12f*r,y+.19f*r,x,y+r);
        p.AddBezier(x,y+r,x-.12f*r,y+.19f*r,x-.2f*r,y+.1f*r,x-.81f*r,y);
        p.AddBezier(x-.81f*r,y,x-.2f*r,y-.1f*r,x-.12f*r,y-.22f*r,x,y-r);
        p.CloseFigure();path(p,fill,outline,1.4f);
    }
    void petals(float x,float y,float r){
        for(int i=0;i<5;i++)circle(x+cosf(i*tau/5)*r*.72f,y+sinf(i*tau/5)*r*.72f,r*.57f,0xfffef6);
        circle(x,y,r*.44f,0xffbd44);
    }
    void icon(Command cmd,float x,float y,bool selected){
        float size=selected?23.f:21.f;
        if(cmd==Fetch){
            circle(x,y,size,0xffebd2);
            circle(x,y,13.f,stroke);circle(x,y,11.25f,0xf5874e);
            gd::Pen white(tone(0xfff2df),2.f);
            g.DrawBezier(&white,x-10.75f,y-.76f,x-5.f,y+1.46f,x-1.27f,y-5.f,x-2.43f,y-10.56f);
            g.DrawBezier(&white,x+10.75f,y+.76f,x+5.f,y-1.46f,x+1.27f,y+5.f,x+2.43f,y+10.56f);
        }else if(cmd==Feed){
            circle(x,y,size,0xffecd6);
            for(int i=-2;i<=2;i++){
                circle(x+4.91f*i,y-7.31f+abs(i)*1.78f,4.42f,stroke);
                circle(x+4.91f*i,y-7.31f+abs(i)*1.78f,3.02f,i!=1?0xf6ae57:0xf08549);
            }
            gd::GraphicsPath p;
            p.AddBezier(x-10,y-3,x-11,y-3,x-14,y+8,x-13,y+9);
            p.AddLine(x-13,y+9,x+13,y+9);
            p.AddBezier(x+13,y+9,x+14,y+8,x+11,y-3,x+10,y-3);
            p.CloseFigure();path(p,0xff9366,stroke);line(x-4,y+3,x+4,y+3,0xfff4d9,3);
        }else if(cmd==Water){
            circle(x,y,size,0xdaf3fd);
            gd::GraphicsPath p;p.AddBezier(x,y-13,x-7,y-4,x-11,y,x-9,y+6);
            p.AddBezier(x-9,y+6,x-6,y+14,x+6,y+14,x+9,y+6);
            p.AddBezier(x+9,y+6,x+11,y,x+7,y-4,x,y-13);
            path(p,0x76cdf1,stroke);line(x-4,y+3,x-2,y+6,0xf4ffff,2.6f);star(x+9,y-9,4,0x49a3cc);
        }else if(cmd==Walk){
            circle(x,y,size,0xdff2dc);
            gd::GraphicsPath p;
            p.AddBezier(x-9,y+8,x-17,y-12,x+4,y-9,x+11,y-13);
            p.AddBezier(x+11,y-13,x+14,y+4,x+6,y+13,x-9,y+8);path(p,0x88c86e,stroke);
            line(x-12,y+12,x+5,y-5,stroke,1.61f);line(x-1,y+1,x-1,y-4,stroke,1.41f);line(x-5,y+5,x+1,y+5,stroke,1.41f);
        }else if(cmd==Greet){
            circle(x,y,size,0xdff3ef);
            gd::GraphicsPath p;
            p.AddBezier(x,y+13,x-3,y+9,x-11,y+4,x-11,y-3);
            p.AddBezier(x-11,y-3,x-11,y-16,x+11,y-16,x+11,y-3);
            p.AddBezier(x+11,y-3,x+11,y+4,x+3,y+9,x,y+13);path(p,0x64c0a4,stroke);
            circle(x,y-3,5.16f,stroke);circle(x,y-3,3.68f,0xf8fcf0);
        }else if(cmd==Rise){
            circle(x,y,size,0xe6f0fd);
            for(int s:{-1,1}){
                float u=x+s*8.f,v=y+5.f;
                line(u+s*3.1f,v+4,u-s,v-1,stroke,12.44f);
                line(u+s*3.1f,v+4,u-s,v-1,s<0?0xfff9f4:0xffce67,9.2f);
                circle(u,v,2.2f,s<0?0xf8ba91:0xc77740);
            }
            line(x,y-11,x,y-1,stroke,2);line(x,y-11,x-4,y-7,stroke,2);line(x,y-11,x+4,y-7,stroke,2);
        }
    }
};
}


void Panel::draw(const Preferences& settings,bool paused,bool hidden){
    content.reset(int(ceilf(W*scale)),int(ceilf(H*scale)));content.clear();
    gd::Bitmap canvas(content.w,content.h,content.w*4,PixelFormat32bppPARGB,(BYTE*)content.pixels.data());
    gd::Graphics g(&canvas);
    g.ScaleTransform(scale,scale);
    g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
    g.SetInterpolationMode(gd::InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(gd::PixelOffsetModeHighQuality);
    Paint a{g};
    buttons.clear();
    auto picture=[&](Image& p,float x,float y,float unit,float original){
        if(p.w==0)return;
        float v=p.w*unit/original;
        gd::Bitmap pic(p.w,p.h,p.w*4,PixelFormat32bppPARGB,(BYTE*)p.pixels.data());
        g.DrawImage(&pic,Rect(x-v*.5f,y-v+.49f*unit,v,v));
    };
    auto add=[&](Command cmd,int x,int y,int w,int h){
        buttons.push_back({cmd,x,y,w,h});
        return cmd==hover||cmd==down;
    };
    auto edge=[&](Command cmd,int x,int y,int w,int h,bool checked=false){
        bool over=add(cmd,x,y,w,h);
        if(checked||over)a.pill(x,y,w,h,10,checked?0xe0f2e9:0xf3f1ea);
        if(checked)a.edge(x+.6f,y+.6f,w-1.2f,h-1.2f,10,0x40836c,1.2f);
        return over;
    };
    auto wordChip=[&](Command c,const wchar_t* str,int x,int y,int w,int h,bool selected){
        bool over=edge(c,x,y,w,h,selected);
        a.word(str,x,y,w,h,13,over||selected?accent:soft,selected||over,true);
    };
    auto toggle=[&](Command c,const wchar_t* name,const wchar_t* note,int y,bool on){
        bool hot=add(c,27,y,356,39);
        if(hot)a.pill(27,y,356,39,10,0xf4f1e9);
        a.word(name,35,y,132,39,13.8f,ink,true);
        a.word(note,148,y,166,39,11.5f,soft);
        a.pill(337,y+9,38,21,10.5f,on?0x34836e:0xd8d5ce);
        a.circle(356+(on?8:-8),y+19.5f,7.75f,0xffffff);
    };

    // Header. Keep all Korean labels as text drawn at the active display DPI.
    for(int i=10;i>=1;i--)a.pill(12.f-i,15.f-.64f*i,386.f+2*i,588.f+i*1.67f,21.f+i,0x34281b,(11-i)*2);
    a.pill(12,11,386,588,21,0xfffdf8);
    gd::GraphicsPath shell;
    round(shell,12,11,386,588,21);g.SetClip(&shell);
    gd::LinearGradientBrush sky(Point(18,11),Point(356,132),tone(0xf5f5d7),tone(0xbce9e2));
    g.FillRectangle(&sky,10,10,394,128);
    a.oval(111,92,343,125,0xacd8ad);a.oval(-70,111,510,109,0xd6e8b8);
    a.circle(353,75,19,0xffecaf);
    a.oval(330,78,67,13,0xfffdf0);a.circle(351,76,9.21f,0xfffdf0);a.circle(370,78,11,0xfffdf0);
    a.petals(177,116,4.61f);a.petals(366,115,5.38f);
    a.star(184,63,6.17f,0xfffdf5);a.star(287,36,4.38f,0xfffcf0);
    a.petals(64,125,4.22f);
    bool high=false;
    for(auto& worn:settings.outfit)high|=worn[0]==1||worn[0]==5;
    for(int i:{1,0}){
        float size=(high?33.1f:39.2f)*(i?1.082f:1.f);
        picture(art[i],i?308.f:233.f,i?123.f:126.f,size,93);
    }
    a.word(L"몰티즈랑",35,27,147,34,22.5f,ink,true);
    a.word(L"리트리버",35,56,147,34,22.5f,ink,true);
    auto status=paused?L"잠시 멈췄어요":hidden?L"숨어 있어요":L"함께 있어요";
    a.circle(41,104,3.45f,paused||hidden?0xc18356:0x3e896d);
    a.word(status,51,93,135,21,12.4f,accent,true);
    a.pill(8,136,401,475,.5f,0xfffdf8);
    bool overX=add(Close,355,19,32,32);
    a.circle(371,35,12,0xfffdf7,overX?255:198);
    a.line(367,31,375,39,ink,1.88f);a.line(367,39,375,31,ink,1.88f);
    const wchar_t* tabs[]={L"꾸미기",L"놀아 주기",L"마우스",L"장면",L"설정"};
    a.line(26,181,384,181,0xebe6dc,1);
    for(int i=0;i<5;i++){
        Command cmd=Command(ClosetTab+i);
        int x=25+72*i;bool active=tab==cmd;
        bool over=add(cmd,x,139,72,43);
        if(over&&!active)a.pill(x+1,144,70,31,12,0xf3f1ea);
        a.word(tabs[i],x,138,72,43,13.25f,active?accent:soft,active||over,true);
        if(active)a.pill(x+12,179,48,3.4f,1.7f,0x34836e);
    }
    if(tab==PlayTab){
        constexpr Command inputs[]={Feed,Water,Fetch,Walk,Greet,Rise};
        constexpr const wchar_t* labels[]={L"밥 주기",L"물 주기",L"공 던지기",L"산책 가자",L"이리 와",L"두 발 인사"};
        for(int j=0;j<6;j++){
            int x=29+180*(j%2),y=199+93*(j/2);
            Command cmd=inputs[j];
            bool over=add(cmd,x,y,172,83);
            a.pill(x,y,172,83,15,over?0xe5f4e9:0xf7f3eb);
            float shift=down==cmd?2.f:over?-1.f:0.f;
            a.icon(cmd,x+37,y+41.f+shift,over);
            a.word(labels[j],x+62,y,101,83,14.6f,over?accent:ink,true,true);
        }
        wordChip(GoToMouse,L"마우스로 놀기   ·   터그, 간식, 개인기  ›",29,486,352,36,true);
    }else if(tab==MouseTab){
        wordChip(Maltese,L"몰티즈",29,192,173,34,choosing==0);
        wordChip(Retriever,L"리트리버",208,192,173,34,choosing==1);
        const wchar_t* title[]={L"둘이 따라와",L"터그 놀이",L"간식 주기",L"손!",L"앉아!",L"빵야!"};
        const wchar_t* info[]={L"커서를 움직여요",L"고리를 당겨요",L"코에 가져가요",L"앞발을 클릭해요",L"강아지를 클릭해요",L"강아지를 클릭해요"};
        constexpr int colors[]={0xe5f3ef,0xffecdb,0xffefce,0xffe6e8,0xe8effc,0xefeafb};
        for(int j=0;j<6;j++){
            int x=29+180*(j%2),y=235+83*(j/2);
            Command cmd=Command(MouseFollow+j);
            bool over=!settings.pass&&add(cmd,x,y,172,75);
            a.pill(x,y,172,75,14,colors[j]);
            if(over)a.edge(x+1,y+1,170,73,13,accent,1.42f);
            auto& p=tricks[choosing][j];
            if(p.w){
                gd::Bitmap pic(p.w,p.h,p.w*4,PixelFormat32bppPARGB,(BYTE*)p.pixels.data());
                float offset=down==cmd?2.f:over?-2.f:0.f;
                g.DrawImage(&pic,Rect(x+1,y+3+offset,68,68));
                if(j==0){
                    gd::GraphicsPath pointer;
                    pointer.AddLine(x+49,y+11,x+52,y+27);
                    pointer.AddLine(x+52,y+27,x+56,y+22);
                    pointer.AddLine(x+56,y+22,x+63,y+21);
                    pointer.CloseFigure();a.path(pointer,0xffffff,stroke,1.52f);
                }
            }
            a.word(title[j],x+67,y+11,102,30,14.4f,over?accent:ink,true);
            a.word(info[j],x+67+(j==1?1:0),y+38,103,24,11.52f,0x644f47);
            if(settings.pass)a.pill(x,y,172,75,14,0xfffdf8,119);
        }
        if(settings.pass)wordChip(Pass,L"클릭 통과 끄고 놀기",29,488,352,35,true);
        else a.word(L"개인기에 성공하면 하트 간식을 받아요",28,488,354,35,12.4f,soft,false,true);
    }else if(tab==ScenesTab){
        static_assert(ToTrain-ToGarden+1==placeCount);
        constexpr const wchar_t* names[]={L"꽃잎이 간질간질",L"우산 하나로",L"눈강아지 만들기",
                                         L"팝콘 영화관",L"별똥별에 소원",L"꾸벅꾸벅 기차"};
        constexpr int skyColors[]={0xe4f3ed,0xe0f0fa,0xe3edff,0xffe7dc,0xece8fd,0xffefcf};
        for(int j=0;j<placeCount;j++){
            int x=29+180*(j%2),y=192+96*(j/2);
            auto cmd=Command(ToGarden+j);
            bool over=add(cmd,x,y,172,89);
            a.pill(x,y,172,89,13,skyColors[j]);
            if(over)a.edge(x+1,y+1,170,87,12,accent,1.5f);
            auto& p=scenes[j];
            if(p.w){
                gd::Bitmap pic(p.w,p.h,p.w*4,PixelFormat32bppPARGB,(BYTE*)p.pixels.data());
                float offset=down==cmd?2.f:over?-1.5f:0;
                g.DrawImage(&pic,Rect(x+36,y+4+offset,100,60));
            }
            a.word(names[j],x+3,y+63,166,23,12.6f,over?accent:ink,true,true);
        }
        a.word(L"자동 등장",33,486,89,36,13.6f,ink,true);
        for(int i=0;i<3;i++){
            const wchar_t* modes[]={L"직접만",L"가끔",L"자주"};
            wordChip(Command(ManualOnly+i),modes[i],124+87*i,487,81,34,settings.frequency==i);
        }
    }else if(tab==ClosetTab){
        wordChip(Maltese,L"몰티즈",29,194,173,35,choosing==0);
        wordChip(Retriever,L"리트리버",208,194,173,35,choosing==1);
        const wchar_t* hats[]={L"맨머리",L"고깔모자",L"데이지",L"딸기 모자",L"리본",L"새싹"};
        const wchar_t* collars[]={L"기본",L"소풍 가방",L"손수건",L"마린 리본"};
        a.word(L"머리 장식",33,233,121,22,12.6f,soft,true);
        a.word(L"목과 몸",33,386,130,22,12.6f,soft,true);
        for(int k=0;k<10;k++){
            bool top=k<6;int l=top?k:k-6;
            int x=top?28+119*(k%3):28+89*l;
            int y=top?258+64*(k/3):411;
            int w=top?115:86,h=top?60:71;
            Command c=Command(top?Head0+l:Neck0+l);
            bool on=settings.outfit[choosing][top?0:1]==l;
            a.pill(x,y,w,h,10,0xf6f3eb);
            bool picked=edge(c,x,y,w,h,on);
            auto state=g.Save();
            g.SetClip(Rect(float(x+2),float(y+2),float(w-4),float(h-4)),gd::CombineModeIntersect);
            if(top){
                picture(samples[choosing][k],x+29.f,y+56.4f,k==1||k==5?17.3f:20.82f,51);
                a.word(hats[l],x+53,y,w-55,h,12.5f,picked||on?accent:ink,true,true);
            }else{
                picture(samples[choosing][k],x+w*.5f,y+47.7f,18.3f,51);
                a.word(collars[l],x,y+47,w,21,12.3f,picked||on?accent:ink,true,true);
            }
            g.Restore(state);
        }
        wordChip(Surprise,L"랜덤으로 입히기",30,489,171,36,false);
        wordChip(ClearLook,L"기본으로",209,489,171,36,false);
    }else{
        auto group=[&](const wchar_t* label,int y,Command first,int selected,int count,const wchar_t** labels){
            a.word(label,35,y,83,36,14,ink,true);
            int unit=252/count;
            a.pill(122,y,252,37,10,0xf3f0e9);
            for(int j=0;j<count;j++){
                int x=122+j*unit;
                bool on=j==selected,over=add(Command(first+j),x,y,unit,37);
                if(on||over)a.pill(x+2,y+2,unit-4,33,9,on?0xffffff:0xebe6db);
                if(on)a.edge(x+2,y+2,unit-4,33,9,0xe8e1d5,.87f);
                a.word(labels[j],x,y,unit,37,13.3f,on?accent:soft,on,true);
            }
        };
        const wchar_t* sizes[]={L"작게",L"보통",L"크게",L"최대"};
        const wchar_t* energy[]={L"차분하게",L"보통",L"활발하게"};
        const wchar_t* sound[]={L"끄기",L"작게",L"보통",L"크게"};
        const wchar_t* style[]={L"말랑하게",L"자연스럽게"};
        group(L"크기",192,Small,settings.size,4,sizes);
        group(L"활동량",236,Quiet,settings.energy,3,energy);
        group(L"소리 크기",280,SoundOff,settings.sound(),4,sound);
        group(L"소리 느낌",324,SoftSound,settings.natural,2,style);
        a.line(32,370,377,370,0xebe5da,1);
        toggle(Roam,L"화면 전체 산책",L"끄면 화면 아래에서만",375,settings.roam);
        toggle(UseEffects,L"감정 효과",L"하트와 반짝임",414,settings.effects);
        toggle(Economy,L"절전 모드",L"움직임을 초당 24장으로",453,settings.economy);
        toggle(Pass,L"클릭 통과",L"트레이 아이콘에서 해제",492,settings.pass);
    }
    a.line(30,538,380,538,0xebe6dc,1);
    for(int i=0;i<4;i++){
        Command cmd=std::array<Command,4>{Pause,Hide,OnTop,Exit}[i];
        int x=std::array<int,4>{28,130,224,317}[i],w=std::array<int,4>{97,88,88,64}[i],y=550;
        bool hot=add(cmd,x,y,w,36);
        if(!i){
            a.pill(x,y,w,36,11,hot?0x245f51:0x337965);
            if(paused){
                gd::GraphicsPath tri;tri.AddLine(x+17,y+12,x+17,y+24);tri.AddLine(x+17,y+24,x+26,y+18);
                tri.CloseFigure();a.path(tri,0xffffff);
            }else{
                a.line(x+17,y+13,x+17,y+23,0xffffff,2.4f);
                a.line(x+22,y+13,x+22,y+23,0xffffff,2.4f);
            }
            a.word(paused?L"재생":L"멈추기",x+26,y,w-30,36,13,0xffffff,true,true);
        }else{
            if(hot||cmd==Hide)a.pill(x,y,w,36,11,hot?0xece8df:0xf3f0e9);
            auto label=cmd==Hide?(hidden?L"보이기":L"숨기기"):cmd==OnTop?(settings.onTop?L"항상 위 ✓":L"항상 위"):L"종료";
            a.word(label,x,y,w,36,13,cmd==Exit?0xa34740:soft,true,true);
        }
    }
    for(auto& b:buttons)if(focus==b.command)a.edge(b.x+1,b.y+1,b.w-2,b.h-2,9,accent,1.5f);
    g.ResetClip();a.edge(12,11,386,588,21,0x625548,.87f,45);
}
}

