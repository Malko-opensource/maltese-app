#pragma once
#include "math.hpp"
#include <map>

namespace pups {
// Names and bind points are shared by the Blender asset, the preview exporter and the live rig.
constexpr int MaxBones=40, MeshCount=17, StandingMesh=13;
enum Joint {
    Hip,Chest,Head,Tail1,Tail2,Tail3,Hat,Pom,Collar,Charm,Cape,
    EarL,TipL,ArmFL,BendFL,PawFL,ArmBL,BendBL,PawBL,
    EarR,TipR,ArmFR,BendFR,PawFR,ArmBR,BendBR,PawBR,
    Hairpin,Beret,Bow,Sprout,Leaf,Belt,Bag,Lapel,Tie,JointCount
};
const char* const names[]={
    "Hip","Chest","Head","Tail.1","Tail.2","Tail.3","Hat","Pom","Collar","Charm","Cape",
    "Ear.L","Tip.L","Arm.FL","Bend.FL","Paw.FL","Arm.BL","Bend.BL","Paw.BL",
    "Ear.R","Tip.R","Arm.FR","Bend.FR","Paw.FR","Arm.BR","Bend.BR","Paw.BR",
    "Hairpin","Beret","Bow","Sprout","Leaf","Belt","Bag","Lapel","Tie"
};
struct Vertex {
    Vec pos,normal;
    uint8_t color[4],joints[4],weights[4];
};
static_assert(sizeof(Vertex)==36);
struct Shape {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};
struct Model {
    Vec rest[JointCount]{},upright[JointCount]{};
    Shape mesh[MeshCount];
    void read(const void* data,size_t bytes){
        auto p=(const unsigned char*)data;
        auto take=[&](void* dst,size_t n){
            if(n>bytes)throw std::runtime_error("Truncated Blender mesh");
            memcpy(dst,p,n);
            p+=n;bytes-=n;
        };
        auto u32=[&](){uint32_t n;take(&n,4);return n;};
        if(u32()!=0x3550524Du||u32()!=JointCount)throw std::runtime_error("Incompatible Blender mesh");
        for(int i=0;i<JointCount;i++){
            char name[17]={};take(name,16);
            if(strcmp(name,names[i]))throw std::runtime_error(std::string("Unknown joint ")+name);
            take(&rest[i],sizeof(Vec));
        }
        take(upright,sizeof(upright));
        for(Shape& s:mesh){
            uint32_t n=u32(),k=u32();
            if(n>200000||k>1200000||!k||!n||k%3)throw std::runtime_error("Invalid mesh size");
            s.vertices.resize(n);s.indices.resize(k);
            take(s.vertices.data(),n*sizeof(Vertex));take(s.indices.data(),k*4);
            for(auto v:s.vertices)for(auto b:v.joints)if(b>=JointCount)throw std::runtime_error("Unknown vertex group");
            for(auto ix:s.indices)if(ix>=n)throw std::runtime_error("Invalid face");
        }
        if(bytes)throw std::runtime_error("Unexpected mesh data");
        for(int j=0;j<2;j++){
            const Shape& twin=mesh[j+StandingMesh];
            if(twin.vertices.size()!=mesh[j].vertices.size()||twin.indices!=mesh[j].indices)
                throw std::runtime_error("Standing cage topology mismatch");
        }
    }
};

struct Motion {
    int id=0,headwear=0,neckwear=0;
    float clock=0,yaw=0,turn=0,stride=0,speed=0,stepWeight=0;
    float perch=0,reach=0,showPaw=0,doze=0,sway=0;
    float breath=0,sit=0,down=0,bow=0,sniff=0,wave=0,belly=0,scratch=0;
    float asleep=0,shake=0,dangle=0,air=0,squash=0,jump=0;
    float look=0,tilt=0,pitch=0,blink=0,smile=0,joy=0,ears=0,flop=0;
    float wag=0,tailTime=0,curiosity=0,hat=0,stretch=0,hug=0,lean=0;
    // The optional stationary greeting uses the second rig. All travel stays on four paws.
    float tuck=0,rise=0,openArms=0,wrist=0;
    float meal=0,food=0,sip=0,eat=0,chew=0,lick=0,swallow=0;
    float brace=0,shakePaw=0;
    float offer=0,high=0,reachOut=0,sideLook=0,beckon=0;
    float wink=0,worry=0,sulk=0,squeeze=0,yawn=0,shine=0;
    float dig=0,groom=0;
    Vec planted[4]{};
    float voice=0,pant=0,ball=0,heart=0,glow=0,gaze=0,happy=0,surprise=0,blush=0;
};
struct PawStep {
    float phase,duty,swing,arc;
    Vec offset;
};
inline PawStep pawStep(const Motion& m,int i){
    bool front=i<2;
    float side=(i&1)?1.f:-1.f;
    float run=step(1.48f,2.95f,m.speed);
    // Keep four distinct contacts at a stroll, then pair the diagonals.
    float trot=step(1.34f,2.04f,m.speed);
    float phase=fract(m.stride+((i&1)?.5f:0.f)+(front?mix(.75f,.48f,trot):0.f));
    float duty=mix(.705f,.446f,trot);
    float swing=sat((phase-duty)/(1.f-duty));
    float reach=mix(.883f,1.593f,run)*duty;
    float arc=sq(sinf(pi*(swing+.054f*sinf(pi*swing))));
    float travel=phase<duty?phase/duty-.5f:.5f-smooth(swing);
    float landing=m.stepWeight;
    float lift=(.119f+.10f*run)*(front?1.f:.915f);
    Vec offset=Vec{side*.031f*arc,reach*travel,lift*arc}*landing;
    return {phase,duty,swing,arc,offset};
}
struct Pose {
    Mat joint[MaxBones],second[MaxBones];
    float form=0;
    Vec feet[4]{};
    Vec occ[14]{};
    float radius[14]{};
    Vec snout,head,chest,rump,ball;
};
constexpr int feetJoints[4]={PawFL,PawFR,PawBL,PawBR};
// During a roll the support changes from paw to flank to back. The large
// plush head can rock without lifting the whole body onto the tip of an ear.
// Use the actual skinned envelope; this pass runs only while the dog rolls.
inline void supportRoll(Pose& pose,const Shape& shape,float amount,float floor){
    auto& bones=pose.joint;
    enum Part {Trunk,Skull,Left,Right,Tail,Skip};
    auto part=[](int j){
        if(j==Head)return Skull;
        if(j==EarL||j==TipL)return Left;
        if(j==EarR||j==TipR)return Right;
        if(j==Hat||j==Pom||j==Cape||j==Charm)return Skip;
        if(j>=Tail1&&j<=Tail3)return Tail;
        return Trunk;
    };
    float low[5]={10,10,10,10,10};
    for(const auto& v:shape.vertices){
        Part body=part(v.joints[0]);
        if(body==Skip)continue;
        float z=0;
        for(int i=0;i<4&&v.weights[i];i++){
            const Mat& b=bones[v.joints[i]];
            z+=v.weights[i]*(b.t.z+b.x.z*v.pos.x+b.y.z*v.pos.y+b.z.z*v.pos.z);
        }
        low[body]=min(low[body],z/255.f);
    }
    float trunk=(floor-low[Trunk])*amount;
    float head=max(floor-low[Skull],min(.085f,trunk));
    // A soft cushion at the temple takes part of the load before the ear folds.
    head+=.31f*max(0.f,floor-min(low[Left],low[Right])-head);
    head*=amount;
    for(int i=Hip;i<=PawBR;i++){
        auto& bone=bones[i];auto region=part(i);
        if(region==Skull||i==Hat||i==Pom)bone.t.z+=head;
        else if(region==Left||region==Right||region==Tail){
            bool tail=region==Tail;
            float dz=tail?trunk:head;
            float pressure=max(0.f,floor-low[region]-dz)*amount;
            float flatten=std::clamp(pressure*(tail?.75f:1.13f),0.f,.41f);
            bone.t.z+=dz+pressure;
            if(pressure>.0001f)bone=Mat::around({0,0,floor},Mat::scale(1+.19f*flatten,1+.19f*flatten,1-flatten))*bone;
        }else bone.t.z+=trunk;
    }
    pose.head.z+=head;pose.snout.z+=head;pose.ball.z+=head;
    pose.rump.z+=trunk;pose.chest.z+=trunk;
    for(Vec& v:pose.feet)v.z+=trunk;
}
inline Pose solve(const Model& model,const Motion& m){
    using M=Mat;
    const bool big=m.id!=0;
    const auto& b=model.rest;
    Pose out;
    auto& A=out.joint;
    const float time=m.clock;
    float nap=m.asleep, wig=m.joy, hang=m.dangle, bow=m.bow, run=step(1.48f,2.95f,m.speed);
    float seated=m.perch, up=seated;
    float rest=m.down, sit=m.sit*(1-up), sniff=m.sniff, str=m.stretch;
    const float gait=m.stride*tau;
    float footfall=cosf(gait*2-.6f)*m.stepWeight;
    float bob=(.027f+.062f*run)*footfall+.051f*m.stepWeight*run;
    float rock=sinf(gait-.33f)*m.stepWeight;
    float breath=m.breath*(1+.53f*nap);
    float roll=sinf(m.belly*pi*.5f);
    float yawn=m.shake*sinf(time*35);
    float slump=m.squash*.20f;
    float h=m.air+m.jump;
    float dip=sinf(gait*2.f-.4f)*m.stepWeight;
    float gaitPush=run*m.stepWeight;
    Vec hp=b[Hip]+Vec{.027f*rock,.044f*dip*run,bob+.008f*breath+.020f*dip};
    Vec ch=b[Chest]+Vec{-.036f*rock,-.048f*dip*run,bob+.014f*breath-.023f*dip};
    Vec hd=b[Head]+Vec{-.029f*rock,-.10f*gaitPush,bob*.66f+.018f*breath-.024f*dip-.09f*gaitPush};
    // The haunches go down before the front paws come off the ground.
    // A single wrist can also turn its pads forward for a handshake.
    hp+=Vec{.021f*m.sway,-.323f,-.323f}*seated;
    ch+=Vec{.062f*m.sway,.399f,.166f}*seated;
    hd+=Vec{.126f*m.sway,.609f,.168f}*seated;
    hd.y-=m.doze*.127f;
    hd.z-=m.doze*.155f;
    ch.y-=m.doze*.075f;
    ch.z-=m.doze*.068f;
    float rise=m.rise*seated,tuck=m.tuck*seated;
    out.form=step(.09f,.98f,max(tuck*.93f,rise));
    float crouch=tuck-rise;
    hp+=Vec{0,-.127f,.173f}*rise;
    ch+=Vec{0,-.056f,.151f}*rise+Vec{0,-.067f,-.063f}*crouch;
    hd+=Vec{0,-.031f,.193f}*rise+Vec{0,-.132f,-.104f}*crouch;
    hp+=Vec{0,-.145f,-.270f}*sit;
    ch+=Vec{0,.184f,.152f}*sit;
    hd+=Vec{0,.301f,.196f}*sit;
    hp+=Vec{0,.021f,-.263f}*rest+Vec{0,.023f,.096f}*bow;
    ch+=Vec{0,-.042f,-.311f}*rest+Vec{0,-.062f,-.325f}*bow;
    hd+=Vec{0,-.209f,-.577f}*rest+Vec{0,-.260f,-.537f}*bow;
    hd+=Vec{0,-.059f,-.092f}*nap;
    hp+=Vec{0,.064f,.019f}*sniff;
    ch+=Vec{0,-.038f,-.156f}*sniff;
    hd+=Vec{0,-.237f,-.512f}*sniff;
    // A pull shifts the weight back through the pelvis, with the front
    // toes still planted. The elastic return then reaches forward again.
    hp+=Vec{0,.088f,-.069f}*m.brace;
    ch+=Vec{0,.117f,-.113f}*m.brace;
    hd+=Vec{0,.23f,-.127f}*m.brace;
    hd+=Vec{0,-.061f,-.096f}*m.eat+Vec{0,.008f,.029f}*m.chew;
    hd.z-=.031f*m.swallow;
    hd.z+=.039f*m.yawn;
    hp+=Vec{0,.028f,-.028f}*str;
    hd+=Vec{0,.138f,.082f}*str;
    hp+=Vec{0,.02f,.045f}*m.jump;
    ch+=Vec{0,.066f,.082f}*m.jump;
    hd+=Vec{0,.149f,.093f}*m.jump;
    hd.z+=.024f*wig*sin(m.tailTime*.89f)+.033f*m.curiosity;
    hp.z-=slump*.71f;ch.z-=slump;hd.z-=slump*1.15f;
    ch.x+=m.lean*.10f-.071f*m.beckon;
    hd.x-=.047f*m.beckon;
    hd.x+=m.lean*.167f+.022f*yawn;
    hd.z-=m.scratch*.164f;
    hd.x+=m.scratch*.182f;
    ch.z+=hang*.005f;
    hp+=Vec{0,-.36f,-.232f}*hang;
    ch+=Vec{0,.159f,-.031f}*hang;
    hd+=Vec{0,.335f,.005f}*hang;
    hd.z+=.211f*roll;
    hp.z+=.20f*roll;ch.z+=.21f*roll;
    // The shoulder leads, with a low pivot along the spine.
    M root=M::move(Z*h)*M::Rz(m.yaw)*M::around({0,0,.668f},M::Ry(m.belly*pi));
    float seq=atan2f(ch.z-hp.z,hp.y-ch.y)-.05227f;
    M curve=M::Rx(-seq)*M::Ry(-rock*.031f);
    M body=curve*M::scale(1+.041f*m.squash+.068f*up+.048f*rest,1-.117f*up,.999f+.014f*breath-.061f*m.squash-.115f*rest);
    A[Hip]=root*M::bind(b[Hip],hp,body*M::Rz(.032f*rock));
    A[Chest]=root*M::bind(b[Chest],ch,body);
    float fog=1-m.asleep;
    float pitch=-.126f+m.pitch-.026f*dip+.037f*gaitPush+.43f*sniff+.042f*bow+.16f*nap
                +.401f*m.doze-.045f*m.curiosity+.043f*m.squash+.115f*hang-.16f*str-.119f*m.yawn+.068f*m.eat-.032f*m.chew+.05f*m.swallow;
    float tilt=m.tilt+.175f*m.sway+.033f*rock+.046f*breath-.125f*m.lean+.245f*m.scratch+.116f*yawn;
    M face=M::Rz(m.look+.154f*yawn)*M::Rx(pitch)*M::Ry(tilt);
    A[Head]=root*M::bind(b[Head],hd,face*M::scale(1+slump*.105f,1,1-slump*.21f));
    out.head=A[Head]*b[Head];
    out.rump=root*hp;out.chest=root*ch;
    out.snout=A[Head]*Vec{0,-1.401f,1.30f};
    out.ball=A[Head]*Vec{0,-1.467f,1.042f};
    for(int j=0;j<2;j++){
        float s=j?1.f:-1.f;
        int ear=j?EarR:EarL,tip=ear+1;
        float lag=m.flop+.11f*wig*sinf(m.tailTime-.41f+j*.29f)+.066f*rock;
        float flop=big?(.41f*m.ears+.21f*lag+.28f*m.jump):(.075f-.34f*m.ears+.162f*lag+.53f*m.asleep+.31f*hang);
        float angle=s*flop+.18f*yawn+fog*.038f*sinf(3.5f*time+j*1.9f)+.128f*m.turn;
        A[ear]=A[Head]*M::around(b[ear],M::Ry(angle)*M::Rx((big?.23f:-.21f)*lag));
        A[tip]=A[ear]*M::around(b[tip],M::Ry(s*(big?-.55f:.42f)*lag+.33f*yawn));
    }
    A[Hat]=A[Head]*M::around(b[Hat],M::Ry(.05f*m.turn-.05f*rock)*M::scale(m.hat));
    A[Pom]=A[Hat]*M::around(b[Hat],M::Ry(-.05f*m.turn+.08f*m.flop));
    Vec band=mix(ch+body.dir(b[Collar]-b[Chest]),ch+Vec{0,-.018f,.003f},up);
    A[Collar]=root*M::bind(b[Collar],band,M::Rx(mix(-seq,-.459f,up))*M::scale(1+.17f*up,1+.183f*up,1-.18f*up));
    A[Charm]=A[Collar]*M::around(b[Charm],M::Ry(.17f*rock+.27f*m.turn)*M::scale(m.hat));
    Mat cape=M::Rx(.063f+.094f*run+.089f*m.flop);
    A[Cape]=A[Chest]*M::around(b[Cape],cape*M::scale(m.hat));
    for(int j=0;j<3;j++){
        float beat=sinf(m.tailTime-.428f*j);
        float wag=(.052f+.33f*m.wag)*beat;
        float dip=-.135f*nap+.083f*m.ears-.102f*run*footfall+.041f*wig*cosf(m.tailTime+.7f*j);
        float lift=j?0.f:(.68f*sit+.38f*hang-.227f*bow);
        Mat anchor=j?A[Tail1+j-1]:A[Hip];
        if(!j&&up>0){
            Vec p=mix(A[Hip]*b[Tail1],root*(hp+Vec{0,.352f,-.123f}),up);
            anchor=M::bind(b[Tail1],p,root*M::Rx(-seq+1.462f*up));
        }
        A[Tail1+j]=anchor*M::around(b[Tail1+j],M::Rx(lift)*M::Rz(wag)*M::Rx(dip));
    }


    // Four-beat walk blends into a diagonal two-beat trot. The stance moves back
    // at the body's forward velocity. Swing has a shorter, rounded return arc.
    for(int i=0;i<4;i++){
        bool front=i<2;
        int p=feetJoints[i],mid=p-1,arm=p-2;
        float side=(i&1)?1.f:-1.f;
        PawStep cycle=pawStep(m,i);
        float swing=cycle.swing,arc=cycle.arc;
        Vec end=b[p]+cycle.offset+m.planted[i];
        Vec base=front?ch:hp;
        Vec shoulder=base+curve.dir(b[arm]-b[front?Chest:Hip]);
        shoulder.x+=.012f*side;
        float footRot=.77f*m.stepWeight*arc*(.596f-swing);
        float relax=rest+bow*.71f;
        if(front){
            float signal=(i==0?m.wave:m.wave*.13f);
            float hello=(.5f+.5f*sinf(time*9.f-.61f))*signal;
            float armSwing=.206f*m.stepWeight*side*sinf(gait+.64f);
            float liftPaw=m.showPaw*((i==0)?1.f:.39f);
            float touch=m.reach;
            Vec hand={side*(.583f+.067f*hello-.338f*touch-.057f*liftPaw),
                       -.228f-.286f*signal-.384f*touch-.308f*liftPaw+armSwing,
                       .785f+.374f*signal+.207f*hello+.24f*touch+.247f*liftPaw+.051f*m.joy*sinf(m.tailTime*.73f+i)};
            hand+=Vec{-.053f*side,-.152f-.036f*m.doze,-.151f}*seated;
            hand=mix(hand,Vec{side*.718f,-.145f,.598f+.039f*side*sinf(time*4.8f)},tuck);
            hand.z-=.063f*crouch;
            shoulder=mix(shoulder,ch+Vec{side*.438f,-.147f+.17f*tuck,-.237f+.098f*seated},up);
            end=mix(end,hand,step(.254f,1.f,up));
            footRot=mix(footRot,-.02f-1.32f*signal-.413f*touch-.845f*liftPaw,up);
            end.y-=rest*.678f+bow*.644f+sniff*.242f;
            end.x+=side*(.127f*relax+.062f*sniff);
            end.z+=.001f*relax;
            end.y+=.074f*sit;
            end.z+=wig*.032f*(1+sinf(m.tailTime+pi*i))*seated;
            end.z+=.157f*m.jump;
            end.y-=.098f*m.jump;
            float ask=sat(side*m.beckon);
            if(ask>0){
                // Keep the far forepaw under the shoulder while the near
                // wrist curls up, reaches out and lands ahead of the toes.
                end+=Vec{side*.128f,-.431f,.328f}*ask;
                footRot-=.942f*ask;
            }
            if(m.dig>.0001f){
                float r=time*13.1f+pi*i;
                end+=Vec{.027f*side,.194f*sinf(r),.081f*(1+cosf(r))}*m.dig;
                footRot-=m.dig*.29f*sinf(r);
            }
            if(i==0&&m.groom>0){
                end=mix(end,Vec{-.247f,-.987f,.943f+.054f*cosf(10.77f*time)},m.groom);
                footRot-=1.12f*m.groom;
            }
            float show=sat(side*m.shakePaw);
            if(show>0){
                // Reach toward the viewer and turn the pads forward, keeping
                // the other front leg under the shoulder for balance.
                end=mix(end,Vec{side*.669f,-.796f,.675f+.128f*m.high},show);
                footRot=mix(footRot,-1.392f-.21f*m.high,show);
            }
            float outHand=sat(side*m.offer);
            if(outHand>.0001f){
                Vec waveEnd{side*(.782f+.168f*m.reachOut),-.539f,.646f+.312f*m.high};
                end=mix(end,waveEnd,outHand);
                footRot=mix(footRot,-.924f-.357f*m.high,outHand);
            }

        }else{
            end.x-=side*.046f*up;
            end.y-=.501f*up;
            end+=Vec{side*.189f,-.59f+.047f*side*m.sway,.106f+.034f*side*m.sway}*seated;
            footRot+=(-1.76f+.089f*side-.147f*m.sway)*(seated-tuck);
            end+=Vec{side*-.175f,.505f,-.106f-.034f*side*m.sway}*tuck;
            end.z+=.012f*sinf(pi*tuck);
            shoulder=mix(shoulder,hp+Vec{side*.278f,-.028f,-.033f},up);
            end.y-=.494f*sit+.18f*rest;
            end.x+=side*(.168f*sit+.152f*rest);
            end.z+=.033f*sit;
            footRot-=.81f*sit;
            if(i==3){
                float rub=sinf(27.f*time);
                end=mix(end,Vec{.61f,-.166f,1.046f+.108f*rub},m.scratch);
                footRot-=m.scratch*.927f;
            }
            end.z+=.081f*m.jump;
            end.y+=.177f*m.jump;
        }
        end.y+=.051f*roll*cosf(11*time+i)+.119f*roll;
        end.z+=.074f*roll*sinf(11*time+i*.73f);
        end.x+=side*roll*.062f;
        float back=step(.43f,.967f,m.belly);
        float paddle=back>0?sinf(time*7.19f+(i&1)*pi+(front?0.f:1.43f)):0.f;
        if(back>0){
            // Tuck both forelegs toward the brisket, then let the feet
            // alternate as the elbows relax. Roll the pads into view.
            end.y+=back*((front?.76f:.078f)+.108f*paddle);
            end.z+=back*((front?-.161f:-.237f)+.067f*cosf(time*7.19f+1.94f*i));
            end.x-=back*side*.105f;
        }
        end=mix(end,shoulder+Vec{.057f*side,.114f*sinf(time*5.2f+i),-.557f},hang);
        Vec axis=end-shoulder;
        // Flexible elbow and wrist controls, with opposite elbow/knee bends.
        Vec elbow=mix(shoulder,end,.474f)+Vec{.008f*side,(front?.034f:-.05f),.015f};
        elbow.y+=(front?1.f:-1.f)*(.039f*arc*m.stepWeight+.036f*m.squash);

        if(!front)elbow.z-=.034f*seated;
        if(!front)elbow.z+=.08f*sit;
        elbow.z-=.092f*relax;
        // A continuous pole direction avoids an abrupt 90 degree elbow flip.
        float lower=atan2f(axis.y,max(.096f,-axis.z));
        float sideRoll=-atan2f(axis.x,max(.345f,-axis.z));
        float upper=atan2f(elbow.y-shoulder.y,max(.091f,shoulder.z-elbow.z));
        float bendWeight=step(.198f,.588f,axis.len());
        Mat bend=M::Rx(mix(lower*.61f,lower,bendWeight))*M::Ry(sideRoll*.93f);
        Mat armRot=M::Rx(upper*.691f)*M::Ry(sideRoll*.77f);
        float fold=step(.432f,.11f,-axis.z)*step(.22f,.65f,fabsf(axis.y));
        footRot=mix(footRot,lower,.36f*fold*(1-seated));
        A[arm]=root*M::bind(b[arm],shoulder,armRot);
        A[mid]=root*M::bind(b[mid],elbow,bend);
        footRot=mix(footRot,(front?-.864f:-.624f)+.23f*paddle,back);
        float paw=front?up:0.f;
        float outward=front?sat(side*m.offer):0.f;
        A[p]=root*M::bind(b[p],end,M::Rz(.892f*side*outward+.69f*m.yaw*back)*M::Ry(side*.15f*seated*(front?0.f:1.f))*M::Rx(footRot)*M::Ry(-(.177f+.49f*tuck)*side*paw)
            *M::scale(1-.103f*paw+.082f*seated,1-.227f*paw,1-.019f*paw));
        out.feet[i]=root*end;
    }
    if(m.belly>.0001f&&out.form<.001f)
        supportRoll(out,model.mesh[m.id],step(.0001f,.021f,m.belly)*(1-hang),h-.002f);
    // Both rigs solve in their native rest pose. Only placed surfaces blend.
    if(out.form>0){
        auto& U=out.second;
        const auto& k=model.upright;
        const float u=out.form;
        float balance=.024f*sinf(3.61f*time)+.072f*m.lean;
        Vec pelvis=k[Hip]+Vec{balance,.077f*crouch,-.151f*crouch+.004f*breath-.48f*slump};
        Vec bust=k[Chest]+Vec{balance*1.36f,-.025f*crouch,-.138f*crouch+.011f*breath-.72f*slump};
        Vec skull=k[Head]+Vec{balance*1.47f+.07f*m.lean,-.101f*crouch,
                      -.172f*crouch+.016f*breath+.018f*wig*cosf(time*5.6f)-slump};
        M waist=M::Ry(.14f*balance)*M::scale(1+.032f*crouch,1+.045f*crouch,1-.069f*crouch);
        M chestM=M::Rx(.115f*crouch)*M::Ry(.088f*m.lean+.011f*breath)*M::scale(1+.013f*breath);
        U[Hip]=root*M::bind(k[Hip],pelvis,waist);
        U[Chest]=root*M::bind(k[Chest],bust,chestM);
        U[Head]=root*M::bind(k[Head],skull,face);
        for(int side=0;side<2;side++){
            int e=side?EarR:EarL;
            int s=side?1:-1;
            float d=.19f*yawn+.088f*m.turn+.077f*s*sinf(time*4.39f+side*.6f);
            float a=(big?.27f:-.243f)*m.ears+s*.096f*breath;
            U[e]=U[Head]*M::around(k[e],M::Ry(d+s*(a+.118f*m.flop))*M::Rx((big?.28f:-.19f)*m.flop));
            U[e+1]=U[e]*M::around(k[e+1],M::Ry(s*(big?-.41f:.37f)*m.flop));
        }
        U[Hat]=U[Head]*M::around(k[Hat],M::Ry(.047f*m.turn)*M::scale(m.hat));
        U[Pom]=U[Hat]*M::around(k[Hat],M::Ry(.078f*m.flop));
        U[Cape]=U[Chest]*M::around(k[Cape],M::Rx(.11f*m.flop)*M::scale(m.hat));
        U[Collar]=U[Chest];
        U[Charm]=U[Collar]*M::around(k[Charm],M::Ry(.24f*balance+.19f*m.turn)*M::scale(m.hat));
        for(int j=0;j<3;j++)U[Tail1+j]=(j?U[Tail1+j-1]:U[Hip])*M::around(k[Tail1+j],
             M::Rz((.08f+.36f*m.wag)*sinf(m.tailTime-.413f*j))*M::Rx(.13f*wig*cosf(m.tailTime+.5f*j)));
        for(int i=0;i<4;i++){
            int p=feetJoints[i],mid=p-1,a=p-2;
            float s=(i&1)?1.f:-1.f;
            if(i<2){
                // Hands hang outside the ribs. The shoulder sweeps first, then
                // the wrist rounds the corner. Each side has its own timing.
                float beat=sinf(time*3.76f-1.62f*i);
                float lift=m.openArms*(.31f+.079f*beat)+.181f*crouch+.043f*breath;
                float salute=(i==0?m.wrist:0);
                U[a]=U[Chest]*M::around(k[a],M::Ry(-s*(lift+.601f*salute))
                           *M::Rx(-.073f-.115f*beat-.642f*salute));
                U[mid]=U[a]*M::around(k[mid],M::Ry(-s*(.19f*m.openArms+.044f*beat+.72f*salute))
                           *M::Rx(-.046f-.13f*sinf(time*3.76f-1.62f*i-.5f)));
                U[p]=U[mid]*M::around(k[p],M::Rx(-salute*(.911f+.337f*sinf(time*10.4f))));
            }else{
                // Short legs compress at the knees, feet stay in floor space.
                U[a]=U[Hip]*M::around(k[a],M::Rx(-.343f*crouch));
                U[mid]=root*M::bind(k[mid],k[mid]+Vec{balance*.57f+s*.052f*crouch,
                                  -.092f*crouch,-.075f*crouch},M::Rx(.088f*crouch));
                U[p]=root*M::around(k[p],M::Rz(s*.069f));
            }
            out.feet[i]=mix(out.feet[i],U[p]*k[p],u);
        }
        out.head=mix(out.head,U[Head]*k[Head],u);
        out.chest=mix(out.chest,U[Chest]*k[Chest],u);
        out.rump=mix(out.rump,U[Hip]*k[Hip],u);
        out.snout=mix(out.snout,U[Head]*(k[Head]+Vec{0,-.727f,-.132f}),u);
        out.ball=mix(out.ball,U[Head]*(k[Head]+Vec{0,-.778f,-.396f}),u);
    }
    // Shared costume controls receive the interpolated anchors in dog space.
    const float ready=out.form;
    M headAnchor=M::bind(b[Head],out.head,root*face*M::scale(1+.054f*ready,1+.02f*ready,1+.016f*ready));
    A[Hairpin]=headAnchor*M::move({-.026f,-.059f,.033f})*M::around(b[Hairpin],M::Rz(-.577f)*M::Rx(-.544f)*M::Ry(.068f*m.flop));
    A[Beret]=headAnchor*M::move({-.014f,-.084f,.036f})*M::around(b[Beret],M::Ry(.041f*m.turn+.039f*m.flop)*M::Rx(-.195f)*M::scale(1.f,1.f,1.108f));
    A[Bow]=headAnchor*M::move({-.016f,-.033f,.014f})*M::around(b[Bow],M::Rz(-.545f)*M::Rx(-.528f)*M::Ry(.329f+.09f*m.flop));
    A[Sprout]=headAnchor*M::around(b[Sprout],M::Ry(.089f*breath+.176f*m.flop-.19f*m.turn-.133f*rock));
    A[Leaf]=A[Sprout]*M::around(b[Leaf],M::Rx(.22f*m.flop-.116f*footfall)*M::Ry(.13f*cosf(4.9f*time)));
    Vec girth=mix(out.rump,out.chest,.51f)+root.dir(Vec{.004f*ready,-.061f*ready,-.011f*ready});
    A[Belt]=M::bind(b[Belt],girth,root*M::Rx(mix(-seq,-1.57f,ready))*M::scale(
                        1+.037f*ready,1-.284f*ready,1-.058f*ready));
    Vec shoulderBag=out.rump+root.dir(mix(Vec{.622f,-.22f,-.06f},Vec{.626f,-.212f,.026f},up));
    A[Bag]=M::bind(b[Bag],shoulderBag,root*M::Rz(mix(1.16f,.466f,up))*M::Ry(.14f*rock+.168f*m.turn-.087f+.188f*m.flop)
              *M::Rx(.038f+.142f*footfall)*M::scale(1-.167f*up));
    A[Lapel]=M::bind(b[Lapel],mix(A[Collar]*b[Lapel],out.chest+root.dir(Vec{0,0,.038f}),ready),
                    root*M::Rx(mix(mix(-seq,-.459f,up),-.53f,ready))*M::scale(1+.095f*up-.215f*ready,
                    1+.093f*up-.256f*ready,1-.22f*up));
    A[Tie]=A[Lapel]*M::move({.0f,-.009f,-.052f*up})*M::around(b[Tie],M::Rx(.408f*up)*M::Ry(.07f*rock+.11f*m.turn));
    if(m.neckwear>=2){
        for(int j:{Collar,Charm}){
            A[j]=A[j]*M::scale(0);
            out.second[j]=out.second[j]*M::scale(0);
        }
    }
    // Analytic diffuse occluders move with the skin. They also shade the gap
    // between the ears, scarf, head and chest at very small desktop sizes.
    auto sphere=[&](int j,Vec q,float r){out.occ[j]=q;out.radius[j]=r;};
    sphere(0,out.head,.671f);
    sphere(1,out.chest,.459f);
    sphere(2,out.rump,.454f);
    sphere(3,mix(out.rump,out.chest,.5f),.43f);
    for(int i=0;i<4;i++){
        sphere(4+i,out.feet[i],.185f);
        int j=feetJoints[i]-1;
        sphere(8+i,mix(A[j]*b[j],out.second[j]*model.upright[j],out.form),.19f);
    }
    for(int j=0;j<2;j++){
        int k=j?EarR:EarL;
        sphere(12+j,mix(A[k]*Vec{j?.731f:-.731f,-.645f,big?1.617f:1.873f},out.second[k]*model.upright[k],out.form),.178f);
    }
    return out;
}
}

