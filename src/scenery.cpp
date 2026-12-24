#include "scenery.hpp"
#include <wincodec.h>
#include <cmath>

namespace pups {
namespace {
// Decode only the set that is in use. The backdrop is scaled just once per
// size; all the small props share one transparent, premultiplied atlas.
void decode(Image& out,int id,int width=0,int height=0){
    auto bytes=resource(id);
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> convert;
    ComPtr<IWICBitmapScaler> scaled;
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)),"Set decoder");
    check(factory->CreateStream(&stream),"Set stream");
    check(stream->InitializeFromMemory(const_cast<BYTE*>(bytes.data),DWORD(bytes.size)),"Set bytes");
    check(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder),"PNG decoder");
    check(decoder->GetFrame(0,&frame),"Set frame");
    check(factory->CreateFormatConverter(&convert),"Set colors");
    check(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,
                              WICBitmapPaletteTypeCustom),"Set premultiplication");
    UINT w,h;
    check(convert->GetSize(&w,&h),"Set size");
    IWICBitmapSource* pixels=convert.Get();
    if(width&&height){
        w=width;h=height;
        check(factory->CreateBitmapScaler(&scaled),"Set scaler");
        check(scaled->Initialize(convert.Get(),w,h,WICBitmapInterpolationModeFant),"Scale set");
        pixels=scaled.Get();
    }
    out.reset(w,h);
    check(pixels->CopyPixels(nullptr,w*4,w*h*4,(BYTE*)out.pixels.data()),"Set scanlines");
}

inline uint32_t scalePixel(uint32_t v,int a){
    uint32_t lo=(v&0x00ff00ff)*a+0x800080;
    uint32_t hi=((v>>8)&0x00ff00ff)*a+0x800080;
    return ((lo>>8)&0x00ff00ff)|(hi&0xff00ff00);
}
inline uint32_t blendPixel(uint32_t a,uint32_t b,int weight){
    // Two-channel integer lerp. One rounding operation keeps RGB <= alpha.
    uint32_t lo=(a&0x00ff00ff)*(256-weight)+(b&0x00ff00ff)*weight+0x800080;
    uint32_t hi=((a>>8)&0x00ff00ff)*(256-weight)+((b>>8)&0x00ff00ff)*weight+0x800080;
    return ((lo>>8)&0x00ff00ff)|(hi&0xff00ff00);
}
inline void paint(uint32_t& dst,uint32_t src){
    int a=src>>24;
    if(a==255)dst=src;
    else if(a)dst=src+scalePixel(dst,255-a);
}

enum Prop { SnowPup, Tub, Kernel, Petal, BallOfSnow, Comet, Strap, Bloom, Canopy, Ring=12, Knot, Biscuit, Cookie };
struct Canvas {
    Image& dst;
    const Image& pieces;
    float u,top=placeTop;
    float px(float x)const{return dst.w*.5f+u*x;}
    float py(float h)const{return (top-h)*u;}
    void oval(float x,float h,float rx,float ry,uint32_t color,float alpha=1,bool glow=false){
        if(alpha<.003f||rx<=0||ry<=0)return;
        x=px(x)-.5f;h=py(h)-.5f;
        rx=max(.56f,rx*u);ry=max(.56f,ry*u);
        int x0=max(0,int(floorf(x-rx))),x1=min(dst.w,int(ceilf(x+rx+1)));
        int y0=max(0,int(floorf(h-ry))),y1=min(dst.h,int(ceilf(h+ry+1)));
        float band=.5f*min(rx,ry);
        uint32_t solid=0xff000000|color;
        for(int j=y0;j<y1;j++){
            float q=1-sq((j-h)/ry);
            for(int i=x0;i<x1;i++){
                float v=q-sq((i-x)/rx);
                float a=glow?sq(max(0.f,v)):sat(.5f+band*v);
                if(a>0)paint(dst.at(i,j),scalePixel(solid,int(256*sat(a*alpha))));
            }
        }
    }
    void dot(float x,float h,float r,uint32_t c,float a=1){
        oval(x,h,r,r,c,a);
    }
    void segment(float x,float h,float x2,float h2,float width,uint32_t color,float alpha=1){
        float du=x2-x,dv=h2-h;
        int count=max(1,int(ceilf(hypotf(du,dv)/max(.56f*width,.54f/u))));
        for(int i=0;i<=count;i++){
            float v=float(i)/count;
            dot(x+du*v,h+dv*v,width*.5f,color,alpha);
        }
    }
    void sparkle(float x,float h,float r,float light=1,uint32_t tint=0xffe6a3){
        if(r<.001f||light<=0)return;
        oval(x,h,2.08f*r,2.08f*r,tint,.47f*light,true);
        oval(x,h,.19f*r,r,0xfffde8,light);
        oval(x,h,.74f*r,.21f*r,0xfff8ca,light);
        dot(x,h,.317f*r,0xfffef1,light);
    }
    void sprite(Prop which,float x,float h,float size,float rotation=0,float alpha=1,float aspect=1){
        if(alpha<=.002f||size<.01f||aspect<=.01f)return;
        int tile=pieces.w/4;
        int sx=which==Canopy?0:int(which)%4*tile;
        int sy=which>=Canopy?0:(1+int(which)/4)*tile;
        int sw=which==Canopy?pieces.w:tile;
        float scale=u*size/tile;
        float c=cosf(rotation),s=sinf(rotation);
        float dx=.5f*scale*(fabsf(c)*sw*aspect+fabsf(s)*tile);
        float dy=.5f*scale*(fabsf(s)*sw*aspect+fabsf(c)*tile);
        x=px(x)-.5f;h=py(h)-.5f;
        int x0=max(0,int(floorf(x-dx))),x1=min(dst.w,int(ceilf(x+dx)));
        int y0=max(0,int(floorf(h-dy))),y1=min(dst.h,int(ceilf(h+dy)));
        float xc=sx+.5f*sw-.5f,yc=sy+.5f*tile-.5f;
        int opacity=int(sat(alpha)*256);
        for(int j=y0;j<y1;j++){
            float ax=xc+((x0-x)*c+(j-h)*s)/(scale*aspect);
            float ay=yc+((j-h)*c-(x0-x)*s)/scale;
            for(int i=x0;i<x1;i++,ax+=c/(scale*aspect),ay-=s/scale){
                if(ax<sx||ax>=sx+sw-1||ay<sy||ay>=sy+tile-1)continue;
                int xx=int(ax),yy=int(ay);
                const uint32_t* top=&pieces.pixels[yy*pieces.w+xx];
                int a=int((ax-xx)*256),b=int((ay-yy)*256);
                uint32_t fg=blendPixel(blendPixel(top[0],top[1],a),
                    blendPixel(top[pieces.w],top[pieces.w+1],a),b);
                if(fg)paint(dst.at(i,j),opacity==256?fg:scalePixel(fg,opacity));
            }
        }
    }
};
using Spot=Landmarks::Point;
Spot lerp(Spot a,Spot b,float t){return {mix(a.x,b.x,t),mix(a.h,b.h,t)};}
void burst(Canvas& dst,Spot origin,float age,float duration,uint32_t color,bool flakes=false){
    if(age<0||age>duration)return;
    float t=age/duration;
    for(int j=0;j<13;j++){
        float a=pi*(j+.5f)/13;
        float speed=1.1f+.43f*cosf(8.125f*j);
        float x=origin.x+cosf(a)*t*speed;
        float h=origin.h+sinf(a)*t*speed*1.87f-1.31f*t*t;
        float r=(.031f+.033f*sq(sinf(17.f*j)))*(1-.41f*t);
        if(flakes)dst.sprite(Petal,x,h,r*3.34f,9*t+j,1-t);
        else dst.dot(x,h,r,color,1-t);
    }
}


void petals(Canvas& back,Canvas& front,const World& w,const Landmarks& m,bool fx){
    float t=w.time;
    if(fx)for(int j=0;j<15;j++){
        float q=fract(.618f*j+.163f*t);
        float x=-3.23f+.432f*j+.351f*sinf(q*tau+j);
        float h=3.78f-3.946f*q;
        back.sprite(Petal,x,h,.162f+.034f*cosf(17*j),q*9+j,gate(q,0,.19f,.81f,1),
                    .34f+.68f*fabsf(sinf(4*t+j)));
    }
    int i=w.leader;
    auto nose=m.nose[i];
    float u=step(.476f,2.406f,t),away=step(3.484f,4.271f,t);
    float oscillate=sinf(u*pi);
    float x=mix(-1.94f,nose.x,u)+.527f*sinf(t*4.24f)*oscillate;
    float h=mix(2.72f,nose.h+.093f,u)+.5f*oscillate+.112f*cosf(11*u)*oscillate;
    float side=i==w.left?1.f:-1.f;
    x+=side*1.733f*away;
    h+=away*(2.74f-1.73f*away);
    front.sprite(Petal,x,h,.283f,-.32f+.74f*sinf(t*5.11f)*oscillate+9.85f*away,
                 gate(t,.28f,.83f,3.89f,4.21f));
    if(fx){
        burst(front,nose,t-3.49f,.87f,0xffc1c6,true);
        if(w.echo)burst(front,m.nose[1-i],t-5.116f,.66f,0xffdde4,true);
    }
    if(!w.echo){
        int pal=1-i;
        auto paw=m.hand[pal];
        front.sprite(Bloom,paw.x,paw.h+.125f,.373f,.32f*cosf(t*4),gate(t,4.32f,4.83f,5.19f,5.62f));
    }
}
void showerScene(Canvas& back,Canvas& front,const World& w,const Landmarks& m,bool fx){
    float t=w.time,b=umbrella(t),wet=shower(t);
    float rainbow=step(6.195f,7.363f,t);
    if(rainbow>0){
        constexpr uint32_t hue[]={0xff8a8b,0xffc664,0xffeb93,0x8be2b5,0x89c6fb,0xc5a2ef};
        for(int j=0;j<6;j++){
            float r=2.417f-j*.113f;
            for(int k=0;k<=int(119*rainbow);k++){
                float a=.324f+k*(pi-.648f)/119;
                back.dot(-r*cosf(a),1.13f+r*sinf(a),.066f,hue[j],.96f);
            }
        }
        if(fx)for(int j=0;j<5;j++)back.sparkle(1.97f-j,2.89f+.64f*cosf(.711f*(j-2)),
                                               .069f+.058f*sq(sinf(t*5+j)),rainbow);
    }
    if(wet>.01f)for(int j=0;j<(fx?45:14);j++){
        float v=fract(t*(.79f+.172f*fract(j*.384f))+j*.753f);
        float x=-3.17f+6.79f*fract(j*.618f)-.381f*v;
        float h=3.71f-3.77f*v;
        if(h<.24f){
            if(fabsf(x)>1.89f* b)front.oval(x,-.107f,.131f*v,.023f,0xf4fdff,.68f*wet);
        }else if(fabsf(x)>2.72f*b||h>2.5f+.73f*b){
            Canvas& dst=(j%5==0&&fabsf(x)>2.62f)?front:back;
            float a=gate(v,0,.14f,.87f,1)*wet;
            dst.segment(x,h,x+.026f,h+.132f,.033f,0x86c5f6,a*.82f);
        }
    }
    if(b>.001f){
        float drift=.027f*sinf(4.9f*t);
        float tilt=.038f*sinf(3.41f*t);
        float high=2.678f+.277f*b+.046f*sinf(t*2.71f);
        auto paw=m.hand[w.leader];
        float x=mix(0.f,paw.x,.93f*b);
        float base=paw.h-.076f;
        back.segment(x,base,drift,high+.12f,.074f,0x995738,b);
        back.segment(x-.009f,base,drift-.009f,high,.029f,0xf9aa52,b);
        back.sprite(Canopy,drift,high,1.832f,tilt,step(0,.36f,b),.046f+.954f*b);
        float side=w.leader==w.left?1.f:-1.f;
        for(int k=0;k<=13;k++){
            float a=pi*k/13;
            front.dot(x+.09f*side*(1-cosf(a)),base-.103f*sinf(a),.039f,0xf6a544,b);
        }
        front.dot(x+.18f*side,base,.048f,0xffc768,b);
    }
    if(fx){
        float d=w.leader==w.left?1.f:-1.f;
        if(w.echo)burst(front,{1.73f*d,1.84f},t-6.342f,.61f,0x8bcdf8);
        burst(front,{-1.78f*d,1.84f},t-6.841f,.57f,0xb4e3fc);
    }
}

void snowScene(Canvas& back,Canvas& front,const World& w,const Landmarks& m,bool fx){
    float t=w.time;
    if(fx)for(int j=0;j<43;j++){
        float q=fract(t*(.161f+.081f*fract(5.331f*j))+.391f*j);
        float x=-3.322f+6.668f*fract(.618f*j)+.221f*sinf(7*q+j);
        float h=3.81f-3.975f*q;
        float r=.021f+.04f*fract(j*.271f);
        float a=.89f*gate(q,0,.093f,.87f,1);
        auto& dst=j%6==0&&fabsf(x)>2.3f?front:back;
        dst.dot(x,h,r+.012f,0xb5d8fc,a*.86f);
        dst.dot(x,h,r,0xfefeff,a);
    }
    int i=w.leader;
    float s=i==w.left?1.f:-1.f;
    float transfer=snowPass(t),turn=s*transfer;
    float grow=gate(t,.32f,.96f,5.724f,6.032f);
    auto paw=m.hand[transfer<=0?i:1-i];
    // The visible ball sits one radius above the same plane as its shadow.
    // Its edge meets the paw, and each roll picks up a little more snow.
    float radius=.196f+.042f*step(1.89f,3.07f,t)+.044f*step(3.52f,4.57f,t)+.052f*step(4.98f,5.65f,t);
    float contact=paw.x-(turn>0?1.f:-1.f)*(radius+.122f);
    float x=mix(.594f*turn,contact,sq(transfer));
    float h=radius*grow-.114f;
    float pup=step(5.675f,6.131f,t);
    float bounce=.263f*gate(t,5.69f,6.044f,6.119f,6.459f);
    float twist=.096f*sinf(13*t)*gate(t,5.79f,6.006f,6.54f,7.38f);
    float shadow=gate(t,.32f,.96f,8.13f,8.68f);
    front.oval(x,-.126f,radius*1.76f,.093f,0x415178,.49f*shadow,true);
    front.sprite(BallOfSnow,x,h,2.46f*radius*grow,turn*.581f/radius);
    if(fx)for(float tap:{1.906f,3.54f,5.021f}){
        float q=(t-tap)/.455f;
        if(q<0||q>=1)continue;
        float sign=tap==3.54f?-s:s;
        for(int k=0;k<6;k++){
            float px=x-sign*(radius+.071f*k*q);
            float py=h+.032f*k+q*(1.544f+.073f*k-2.18f*q);
            front.dot(px,py,.038f*(1-.56f*q),0xffffff,1-q);
        }
    }
    float size=1.492f*(pup+.068f*bounce);
    front.sprite(SnowPup,0,.532f*pup+bounce,size,twist,gate(t,5.69f,5.937f,8.31f,8.77f));
    if(fx){
        burst(front,{0,.68f},t-5.816f,.727f,0xe7f6ff);
        for(float sign:{-1.f,1.f})front.sparkle(.587f*sign,1.076f+.071f*sign,.128f,
                                                 gate(t,6.31f,6.65f,7.287f,7.92f));
    }
}

void cinemaScene(Canvas& back,Canvas& front,const World& w,const Landmarks& m,bool fx){
    float t=w.time;
    if(fx){
        for(int j=0;j<18;j++){
            float x=(j-8.5f)*.351f;
            float glow=.17f+.76f*sq(sat(cosf(2.941f*t-j*1.47f)));
            back.oval(x,3.225f,.227f,.227f,0xffbd54,.76f*glow,true);
            back.dot(x,3.225f,.071f,0xfff6d9,glow);
        }
        float light=gate(t,2.424f,2.732f,2.87f,3.472f);
        back.oval(0,1.76f,2.38f,1.177f,0xffdeb2,.34f*light,true);
    }
    float rock=gate(t,2.5f,2.808f,2.837f,3.146f)+.74f*gate(t,4.654f,4.956f,5.012f,5.311f);
    float tub=gate(t,.28f,.93f,7.503f,8.179f);
    front.oval(0,-.196f,.673f,.132f,0x611629,.639f*tub,true);
    front.sprite(Tub,0,.476f+.133f*rock,1.48f*tub,.094f*rock);
    for(int k=0;k<2;k++){
        float a=t-catchCorn[k]+1.f;
        if(a<0||a>1.104f)continue;
        int who=k==0?w.leader:1-w.leader;
        // Parabola ends at the solved mouth, even when the user pets a dog.
        auto p=lerp({0,1.021f},m.mouth[who],sq(sat(a)));
        float arc=sat(a)*(1-sat(a));
        p.x+=(who==w.left?1.f:-1.f)*.407f*arc;
        p.h+=3.598f*arc;
        float size=.404f*gate(a,0,.091f,.94f,1.062f);
        front.oval(p.x+.014f,p.h-.017f,.633f*size,.58f*size,0xb5532c,.585f,true);
        front.sprite(Kernel,p.x,p.h,size,a*8.38f);
        if(fx){
            float r=gate(a,.029f,.114f,.31f,.549f);
            for(float s:{-1.f,1.f})
                front.segment(s*.23f,1.04f+a*.439f,s*.37f,1.154f+a*.74f,.039f,0xffd969,r);
        }
    }
}
void starScene(Canvas& back,Canvas& front,const World& w,bool fx){
    float t=w.time,u=shootStar(t),s=w.leader==w.left?1.f:-1.f;
    if(fx)for(int i=0;i<14;i++){
        float a=2.395f*i;
        float blink=sq(sat(sinf(3.161f*t+i*7.644f)));
        back.sparkle(2.969f*cosf(a),1.65f+1.34f*sinf(a),.047f+.068f*blink,.52f+.47f*blink);
    }
    float light=gate(t,1.043f,1.48f,3.43f,3.98f);
    if(light>0){
        auto at=[](float v)->Spot{return {2.393f-4.124f*v,3.279f-.78f*v+.139f*sinf(v*pi)};};
        for(int i=21;i>0;i--){
            float v=i/21.f;
            auto q=at(u-.177f*v);
            front.dot(q.x,q.h,.095f*(1-v),0xffdd91,.71f*(1-v)*light);
        }
        auto p=at(u);
        front.oval(p.x,p.h,.628f,.628f,0xffca53,.493f*light,true);
        front.sprite(Comet,p.x,p.h,.659f,-.378f+1.193f*u,light);
    }
    // A hand-drawn constellation grows in two arcs, then dissolves into pinlights.
    for(int k=0;k<=48;k++){
        float f=k/48.f,a=f*tau;
        float x=s*.581f*sinf(a)*sq(sinf(a));
        float h=2.948f+.0355f*(13*cosf(a)-5*cosf(2*a)-2*cosf(3*a)-cosf(4*a));
        float show=gate(t,4.147f+1.884f*f,4.536f+1.884f*f,7.663f+.311f*f,8.68f);
        if(k%6==0)front.sparkle(x,h,.104f,show,0xff9ea8);
        else front.dot(x,h,.035f,0xffb4bf,show);
    }
}

void railView(Canvas& dst,float t){
    // Integrate a linear deceleration before the chime. The strip stops
    // moving at the station rather than jumping to a new offset.
    float brake=std::clamp(t-4.925f,0.f,1.405f);
    float distance=min(t,4.925f)+brake-.5f*sq(brake)/1.405f;
    int lo=max(0,int(dst.px(-3.081f))),hi=min(dst.dst.w,int(dst.px(3.081f)));
    int top=max(0,int(dst.py(3.193f))),bottom=min(dst.dst.h,int(dst.py(.952f)));
    for(int j=top;j<bottom;j++){
        uint32_t color=blendPixel(0xff77c4eb,0xfffff1c3,(j-top)*256/max(1,bottom-top));
        std::fill_n(&dst.dst.at(lo,j),hi-lo,color);
    }
    dst.dot(1.991f-distance*.115f,2.743f,.234f,0xffe391);
    for(int i=0;i<5;i++){
        float x=7.8f*fract(.23f*i+.076f*distance)-3.9f;
        if(fabsf(x)>3.55f)continue;
        float h=2.634f+.26f*sinf(9.f*i);
        dst.oval(x,h,.43f,.085f,0xfff9ec);
        dst.oval(x-.147f,h+.065f,.181f,.103f,0xfff9ec);
        dst.dot(x+.068f,h+.09f,.163f,0xfff9ec);
    }
    for(int i=lo;i<hi;i++){
        float x=(i-dst.dst.w*.5f)/dst.u;
        float ridge=2.023f+.248f*sinf(x*2.042f+distance*1.079f)+.11f*cosf(x*4.164f+distance*2.2f);
        float hills=1.729f+.219f*cosf(x*2.87f+distance*3.851f);
        for(int j=max(top,int(dst.py(max(ridge,hills))));j<bottom;j++)
            dst.dst.at(i,j)=j>=dst.py(hills)?0xff70b990:0xff95d3b8;
    }
    for(int i=0;i<10;i++){
        float x=7.987f*fract(.1f*i+.34f*distance)-3.994f;
        if(fabsf(x)>3.45f)continue;
        float r=.241f+.101f*sinf(i*2.746f);
        dst.oval(x,1.244f,.044f,.298f,0x8a694e);
        dst.oval(x,1.531f,r,r*1.395f,i%2?0x307e71:0x5b9975);
    }
    for(int y=top;y<bottom;y++){
        auto row=dst.dst.pixels.begin()+y*dst.dst.w;
        std::fill(row,row+lo,0u);
        std::fill(row+hi,row+dst.dst.w,0u);
    }
}
void railHandles(Canvas& dst,float t){
    for(int j=0;j<4;j++){
        float a=.151f*sinf(t*3.711f+.332f*j)*(1-step(5.6f,6.746f,t))+.331f*railSwing(t);
        float x=(j>1?1:-1)*(j==0||j==3?2.614f:1.652f);
        dst.sprite(Strap,x-.327f*sinf(a),3.264f-.327f*cosf(a),.76f,a);
    }
}
}

#include "mouse_art.inl"

bool Scenery::draw(const World& w,const Landmarks& m,float unit,bool effects){
    opacity=0;
    if(!hasPlace(w.routine)||!w.stage)return false;
    opacity=gate(w.time,0,.635f,w.duration-.688f,w.duration);
    if(opacity<.002f)return false;
    int index=placeIndex(w.routine);
    int width=max(1,int(lroundf(unit*placeWidth))),height=max(1,int(lroundf(unit*placeHeight)));
    if(current!=index||plate.w!=width||plate.h!=height){
        decode(plate,111+index,width,height);
        current=index;
    }
    if(!pieces.w)decode(pieces,117);
    front.reset(width,height);front.clear();
    Canvas rear{back,pieces,unit},fore{front,pieces,unit};
    if(w.routine==Routine::Train){
        back.reset(width,height);back.clear();
        railView(rear,w.time);
        back.over(plate,0,0);
    }else back=plate;
    switch(w.routine){
    case Routine::Garden:petals(rear,fore,w,m,effects);break;
    case Routine::Rain:showerScene(rear,fore,w,m,effects);break;
    case Routine::Snow:snowScene(rear,fore,w,m,effects);break;
    case Routine::Cinema:cinemaScene(rear,fore,w,m,effects);break;
    case Routine::Stars:starScene(rear,fore,w,effects);break;
    case Routine::Train:railHandles(rear,w.time);break;
    default:break;
    }
    return true;
}

void Scenery::still(Image& img,Graphics& gpu,const Model& model,int index,float unit,float seconds,int lead){
    static constexpr float peaks[]={2.64f,3.47f,6.89f,3.52f,6.006f,5.15f};
    if(index<0||index>=placeCount)throw std::runtime_error("Unknown scene");
    World w(2913+index*37);
    w.place(12.f,7.f,true);
    for(int i=0;i<2;i++){
        w.dogs[i].x=6.f+(i-.5f)*outings[index].gap;
        w.dogs[i].y=w.floor-.28f;
    }
    w.play(inPlace(index),lead<0?index%2:lead);
    int n=int(lroundf((seconds>0?seconds:peaks[index])*60));
    for(int j=0;j<=n;j++)w.tick(1/60.f);
    Pose poses[2];
    Landmarks m;
    for(int id=0;id<2;id++){
        poses[id]=solve(model,w.dogs[id].m);
        m.update(w,id,poses[id]);
    }
    Scenery stage;
    if(!stage.draw(w,m,unit))throw std::runtime_error("Preview outside scene");
    img=stage.back;
    for(int id:{1,0}){
        auto& d=w.dogs[id];
        Frame f=Frame::pup(unit*dogScale(id));
        Image pic;
        gpu.draw(pic,f,d.m,poses[id]);
        img.over(pic,int(lroundf(img.w*.5f+(d.x-w.anchor)*unit-f.ox)),
                     int(lroundf((placeTop+d.y-d.height-w.lane)*unit-f.oy)));
    }
    img.over(stage.front,0,0);
}
}
