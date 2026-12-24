#include "../src/graphics.hpp"
using namespace pups;
int main(int argc,char** argv){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        Bytes data=resource(101);Model model;model.read(data.data,data.size);
        Graphics gfx(model,argc>1&&argv[1][0]=='w');
        printf("Direct3D 11 %s, %dx MSAA\n",gfx.software?"WARP":"GPU",gfx.samples);
        Image large(1136,683),sheet(1600,1660);
        auto t0=GetTickCount64();
        for(int k=0;k<22;++k){
            Motion m;m.id=k%2;m.clock=1;m.wag=.6f;m.tailTime=1.27f;
            m.yaw=m.id?-.33f:.36f;m.look=-m.yaw*.64f;m.tilt=m.id?-.075f:.073f;
            m.smile=m.id?0:1;
            switch(k){
                case 0:case 1: m.ears=.2f;m.perch=1; m.yaw*=.6f; m.look*=-.16f; m.smile=0;break;
                case 2: m.sit=1;m.blink=1;m.yaw=.41f;m.look=-.45f;break;
                case 3: m.sit=1;m.yaw=-1.1f;m.look=.61f;break;
                case 4: m.yaw=1.25f;m.look=-.57f;m.bow=1;m.ears=.73f;break;
                case 5: m.yaw=-1.17f;m.look=.61f;m.bow=1;m.ball=1;break;
                case 6: m.perch=1;m.wave=.86f;m.hat=1;m.glow=1;m.heart=.4f;break;
                case 7: m.perch=1;m.wave=.2f;m.hat=1;m.smile=1;break;
                case 8: m.down=1;m.asleep=1;m.yaw=1.04f;m.look=-.53f;break;
                case 9: m.down=1;m.asleep=1;m.yaw=-.59f;break;
                case 10: m.yaw=1.41f;m.sniff=1;m.look=-.4f;break;
                case 11: m.yaw=-1.38f;m.look=.40f;m.stepWeight=1;m.speed=2.9f;m.stride=.205f;break;
                case 12: m.sit=1;m.scratch=1;break;
                case 13: m.sit=1;m.scratch=1;m.blink=1;m.yaw=-1.1f;break;
                case 14: m.belly=1;m.down=1;m.yaw=.44f;break;
                case 15: m.belly=.5f;m.down=1;m.yaw=-.41f;break;
                case 16: m.hat=1;m.yaw=1.71f;m.look=-.454f;break;
                case 17: m.hat=1;m.yaw=-2.54f;break;
                case 18: m.surprise=1;m.dangle=1;m.air=.6f;m.tilt=.32f;break;
                case 19: m.jump=.53f;m.smile=1;m.ears=1;m.hat=1;break;
                case 20: m.perch=1;m.reach=1;m.surprise=1;m.joy=1;m.ears=1;m.glow=.88f;break;
                case 21: m.joy=1;m.yaw=-1.36f;m.look=.16f;break;
            }
            float unit=(k<2?201.f:87.f)*(m.id?1.085f:1.f);
            Frame f=Frame::pup(unit);
            Pose a=solve(model,m);
            Image p;
            gfx.draw(p,f,m,a);
            if(k<2)large.over(p,(k==0?309:859)-int(f.ox),633-int(f.oy));
            else sheet.over(p,200+(k-2)%4*400-int(f.ox),303+((k-2)/4)*332-int(f.oy));
        }
        printf("%llu ms\n",GetTickCount64()-t0);
        large.png(L"build/gpu.png");
        sheet.png(L"build/poses.png");
    }catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 2;}
    CoUninitialize();
}

