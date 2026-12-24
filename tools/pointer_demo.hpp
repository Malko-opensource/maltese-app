#pragma once
#include "../src/scenery.hpp"
#include <gdiplus.h>

namespace pups {
// Drive an isolated World with synthetic coordinates. The recorder never
// touches a real cursor, sends OS input or reads pixels from the desktop.
struct PointerDemo {
    MouseArt art;
    float click=-5;
    bool acted=false;
    void input(World& w,int k,int frame){
        float t=frame/30.f;
        auto& d=w.dogs[w.leader];
        float px=6.1f,py=4.16f;
        if(k==0){
            px=4.17f+4.12f*step(.38f,1.97f,t)-4.75f*step(2.48f,4.15f,t)+2.57f*step(4.84f,5.76f,t);
            py=5.1f-.714f*step(.1f,1.75f,t)+.761f*step(2.14f,3.63f,t)-.287f*step(4.36f,5.72f,t);
        }else if(k==1){
            if(art.canGrab&&!acted){
                px=mix(px,art.handleX,step(.59f,1.35f,t));
                py=mix(py,art.handleY,step(.59f,1.35f,t));
            }
            if(w.hand.holding){
                float pull=gate(t,1.48f,2.08f,2.34f,2.71f)+gate(t,2.69f,3.11f,3.17f,3.54f)*.81f
                          +step(3.63f,4.12f,t);
                px=w.hand.fromX+w.dir*pull*.843f;
                py=w.hand.fromY-pull*(.86f+.459f*sinf(t*9.18f));
                if(frame==135){w.releaseRing();click=t;}
            }
            if(frame>135){
                px=w.hand.fromX+w.dir*.84f;
                py=mix(w.hand.fromY-.56f,3.97f,step(4.51f,5.04f,t));
            }
        }else{
            float start=k==2?.86f:.67f,end=k==2?1.89f:k==3?1.703f:1.12f;
            float toX=k==2?art.noseX:k==3?art.pawX:d.x;
            float toY=k==2?art.noseY:k==3?art.pawY:d.y-1.37f;
            px=mix(px,toX,step(start,end,t));py=mix(py,toY,step(start,end,t));
            if(k==2)py-=.45f*gate(t,.36f,.72f,1.24f,1.73f);
            if(acted){
                float back=step(click,click+.53f,t);
                px=mix(px,6.1f,back);py=mix(py,4.37f,back);
            }
        }
        w.point(px,py);
        w.hand.nearNose=art.closeToNose(w);
        if(k==1&&frame==43){
            if(!art.canGrab||!w.takeRing())throw std::runtime_error("No ring in demo");
            acted=true;click=t;
        }else if((k==3&&frame==53)||(k>3&&frame==36)){
            bool hit=art.touchesPaw(w);
            if(k==3&&!hit)throw std::runtime_error("No paw in demo");
            w.mouseTap(w.leader,hit);
            acted=true;click=t;
        }else if(k==2&&!acted&&w.stage==3){
            acted=true;click=t;
        }
    }
    static void caption(Image& frame,int k){
        namespace g=Gdiplus;
        static const wchar_t* label[]={L"둘이 따라와",L"터그 놀이",L"간식 주기",L"손!",L"앉아!",L"빵야!"};
        static const wchar_t* help[]={L"커서를 천천히 움직여 보세요",L"고리를 잡고 당겼다 놓아 보세요",
                                      L"간식을 코앞에 잠깐 대 주세요",L"내민 앞발을 클릭해 주세요",
                                      L"강아지를 클릭해 보세요",L"강아지를 클릭해 보세요"};
        g::Bitmap image(frame.w,frame.h,4*frame.w,PixelFormat32bppPARGB,(BYTE*)frame.pixels.data());
        g::Graphics pen(&image);
        pen.SetTextRenderingHint(g::TextRenderingHintAntiAliasGridFit);
        g::FontFamily family(L"Malgun Gothic");
        g::Font title(&family,45.f,g::FontStyleBold,g::UnitPixel);
        g::Font hint(&family,26.f,g::FontStyleRegular,g::UnitPixel);
        g::StringFormat center;
        center.SetAlignment(g::StringAlignmentCenter);center.SetLineAlignment(g::StringAlignmentCenter);
        g::SolidBrush ink(g::Color(255,60,44,40)),soft(g::Color(255,67,64,46));
        pen.DrawString(label[k],-1,&title,g::RectF(0,28,frame.w,74),&center,&ink);
        pen.DrawString(help[k],-1,&hint,g::RectF(0,99,frame.w,48),&center,&soft);
    }
    void cursor(Image& frame,const World& w,float x,float y,float t,int k){
        namespace g=Gdiplus;
        g::Bitmap image(frame.w,frame.h,4*frame.w,PixelFormat32bppPARGB,(BYTE*)frame.pixels.data());
        g::Graphics pen(&image);
        pen.SetSmoothingMode(g::SmoothingModeAntiAlias);
        float p=step(click,click+.448f,t);
        if(p<1&&k!=2){
            g::Pen ring(g::Color(BYTE(238*(1-p)),255,250,224),4.f);
            float r=13+49*p;pen.DrawEllipse(&ring,x-r,y-r,r*2,r*2);
        }
        float alpha=1.f;
        if(k>0&&acted&&!w.hand.holding)alpha=1-step(click+.102f,click+.735f,t);
        if(alpha<.003f)return;
        pen.TranslateTransform(x,y);
        float scale=w.hand.holding?.826f:1-.159f*sinf(pi*p);
        pen.ScaleTransform(scale,scale);
        g::PointF points[]={{0,0},{4,39},{13,30},{20,44},{28,40},{21,26},{34,25}};
        g::Pen border(g::Color(BYTE(255*alpha),60,42,32),3.15f);
        border.SetLineJoin(g::LineJoinRound);
        g::SolidBrush white(g::Color(BYTE(255*alpha),255,w.hand.holding?211:255,w.hand.holding?102:255));
        pen.FillPolygon(&white,points,7);pen.DrawPolygon(&border,points,7);
    }
};
}
