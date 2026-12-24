// Printable look sheets, made from the packaged desktop meshes and shaders.
#include "../src/graphics.hpp"
#include <gdiplus.h>
#include <memory>
using namespace pups;
namespace gd=Gdiplus;
void label(Image& im,const wchar_t* str,float x,float y,float w,float h,float size,int c,bool bold=true,bool center=true){
    gd::Bitmap canvas(im.w,im.h,im.w*4,PixelFormat32bppPARGB,(BYTE*)im.pixels.data());
    gd::Graphics g(&canvas);
    g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
    gd::FontFamily family(L"Malgun Gothic");
    gd::Font f(&family,size,bold?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
    gd::StringFormat fmt(gd::StringFormat::GenericTypographic());
    fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap|gd::StringFormatFlagsNoClip);
    fmt.SetAlignment(center?gd::StringAlignmentCenter:gd::StringAlignmentNear);
    fmt.SetLineAlignment(gd::StringAlignmentCenter);
    gd::SolidBrush brush(gd::Color(255,(c>>16)&255,(c>>8)&255,c&255));
    g.DrawString(str,-1,&f,gd::RectF(x,y,w,h),&fmt,&brush);
}
struct Studio {
    Model model;
    std::unique_ptr<Graphics> gpu;
    Studio(){
        auto data=resource(101);
        model.read(data.data,data.size);
        gpu=std::make_unique<Graphics>(model);
    }
    void pup(Image& target,Motion m,int x,int y,float u){
        Image pic;Frame f=Frame::pup(u);
        gpu->draw(pic,f,m,solve(model,m));
        target.over(pic,x-int(f.ox),y-int(f.oy));
    }
    void heads(){
        for(int j=0;j<2;j++){
            Image icon(196,224);icon.clear();
            Motion m;
            m.id=j;m.perch=1;m.smile=j?0:1;m.tilt=(j?-.144f:.117f);
            m.ears=.53f;m.look=j?-.14f:.14f;m.breath=.31f;
            m.blush=.68f;m.tailTime=1.1f;m.wag=.24f;
            pup(icon,m,98,206,83);
            icon.png(j?L"build/friend1.png":L"build/friend0.png");
        }
    }
    static void block(Image& image,int x,int y,int w,int h,int c){
        for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)image.at(i,j)=c|0xff000000u;
    }
    void emotions(){
        constexpr int C=303,R=315;
        Image sheet(C*4,R*3+90);
        sheet.clear(0xfffffcf4);
        label(sheet,L"오늘은 어떤 기분이야?",38,12,600,66,32,0x382c2c,true,false);
        label(sheet,L"몰티즈랑 리트리버  /  표정 모음",807,19,367,55,21,0x376856);
        const wchar_t* moods[]={L"편안해",L"놀자!",L"궁금해",L"깜짝이야",L"나만 봐",L"시무룩해",
           L"에취!",L"맛있다",L"조금 삐쳤어",L"하아암",L"졸려",L"기분 최고"};
        for(int k=0;k<12;k++){
            int i=k%4,j=k/4,x=i*C,y=90+j*R;
            bool pale=(i+j)%2==0;
            int color=pale?0xcfeae0:0xffe7c8;
            block(sheet,x,y,C,R,color);
            Motion m;m.id=pale?0:1;m.perch=1;m.clock=1.6f;m.ears=.268f;
            m.yaw=pale?.127f:-.148f;m.look=-m.yaw*.54f;m.tilt=pale?.061f:-.068f;
            switch(k){
                case 0:break;
                case 1:m.smile=1;m.happy=1;m.wave=.93f;m.tilt=-.181f;m.blush=.92f;break;
                case 2:m.shine=1;m.tilt=.29f;m.ears=.71f;m.sideLook=.42f;m.curiosity=1;break;
                case 3:m.surprise=1;m.ears=.941f;m.tilt=-.183f;m.showPaw=.751f;break;
                case 4:m.smile=1;m.wink=1;m.blush=.897f;m.showPaw=.78f;m.tilt=-.164f;break;
                case 5:m.worry=1;m.tilt=.139f;m.ears=-.49f;m.pitch=.025f;break;
                case 6:m.squeeze=1;m.tilt=.144f;m.showPaw=.524f;m.ears=-.39f;break;
                case 7:m.lick=1;m.happy=1;m.blush=.743f;break;
                case 8:m.sulk=1;m.look=-.252f;m.ears=-.41f;m.tilt=.141f;break;
                case 9:m.yawn=1;m.blink=1;m.pitch=-.101f;m.showPaw=.477f;break;
                case 10:m.doze=.733f;m.blink=1;m.tilt=.31f;m.ears=-.23f;break;
                case 11:m.shine=1;m.smile=1;m.wave=.783f;m.blush=1;m.tilt=-.201f;break;
            }
            pup(sheet,m,x+C/2,y+245,93);
            label(sheet,moods[k],x,y+255,C,44,22,0x41332d);
        }
        sheet.png(L"preview/expressions.png");
    }
    void wardrobe(){
        constexpr int C=552,R=385;
        Image sheet(C*2,R*3+90);
        sheet.clear(0xfffffcf4);
        label(sheet,L"둘이서 맞춰 입은 날",38,12,600,66,32,0x382c2c,true,false);
        label(sheet,L"몰티즈랑 리트리버  /  옷장",735,18,355,56,21,0x376856);
        const int looks[][4]={{2,1,5,3},{3,3,2,2},{4,0,4,2},{1,0,1,0},{0,2,3,1},{5,1,0,3}};
        int colors[]={0xe1ecde,0xffe8da,0xf6dede,0xe5e2f8,0xffedc5,0xd6eaf0};
        const wchar_t* text[]={L"소풍 가는 길",L"딸기와 데이지",L"커플 리본",L"생일 파티",L"오후 산책",L"처음 만난 새싹"};
        for(int k=0;k<6;k++){
            int x=k%2*C,y=k/2*R+90;
            block(sheet,x,y,C,R,colors[k]);
            for(int j=1;j>=0;j--){
                Motion m;m.id=j;m.headwear=looks[k][2*j];m.neckwear=looks[k][2*j+1];
                m.hat=m.headwear==1;
                m.perch=k==4?0:1;m.smile=(j==k%2)?1:0;m.blush=.648f;
                m.rise=m.tuck=k==0||k==5?1:0;
                m.clock=1.7f;m.ears=.38f;m.tailTime=1.6f;m.tilt=(j?-.092f:.131f);
                m.yaw=j?-.316f:.231f;m.look=-m.yaw*.567f;
                m.happy=(k==2&&j==0)||(k==3&&j==1);
                m.wink=(k==5&&j==1)?1:0;
                m.wave=(k==3&&j==0)?.69f:0.f;
                if(k==4){m.yaw=.792f;m.look=-.66f;m.stepWeight=1;m.speed=.91f;m.stride=.12f+.48f*j;}
                float u=(k==3?92.f:k==0||k==5?91.8f:106.f)*(j?1.064f:1.f);
                pup(sheet,m,x+(j?389:164)-(k==4?32:0),y+310-6*j,u);
            }
            label(sheet,text[k],x,y+321,C,47,22,0x41332d);
        }
        sheet.png(L"preview/wardrobe.png");
    }
};
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    gd::GdiplusStartupInput init;ULONG_PTR gdToken;
    gd::GdiplusStartup(&gdToken,&init,nullptr);
    try{Studio s;s.heads();s.emotions();s.wardrobe();}
    catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
    gd::GdiplusShutdown(gdToken);CoUninitialize();
}

