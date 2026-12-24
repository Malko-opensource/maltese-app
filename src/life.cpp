#include "life.hpp"
#include "senses.inl"
#include "episodes.inl"
#include "outings.inl"
#include "mouse.inl"
#include "social.inl"
#include "fetch.inl"
namespace pups {
void World::place(float width,float height,bool reset){
    float before=w,groundWas=floor;
    w=max(4.86f,width);h=max(4.14f,height);floor=h-.355f;
    if(grip>=0) putDown();
    for(int i=0;i<2;i++){
        Dog& d=dogs[i];
        d.x=reset? safe(safe(w*.75f,1.65f+span()*.5f)+(i-.5f)*span(),1.5f):safe(d.x*w/before);
        d.y=reset?floor-.16f:ground(floor+d.y-groundWas);
        d.targetX=d.x;d.targetY=d.y;
        d.height=d.vx=d.vy=0;
    }
    play(reset?Routine::Welcome:Routine::Roam,-1,false);
}
void World::affection(int i){if(dogs[i].heart<.01f)dogs[i].heart=.01f;}
void World::startHop(int i,float height){
    Dog& d=dogs[i];
    if(d.held||d.height>.01f||d.hop>=0)return;
    d.hop=0;d.giggle=height;
}
void World::tap(int i){
    if(grip>=0)return;
    if(routine==Routine::Nap||routine==Routine::Snooze||routine==Routine::Carried)play(Routine::Roam);
    Dog& d=dogs[i];
    mind.pet(i);
    if(d.catnap){
        d.catnap=false;d.until=min(d.until,.79f);
    }
    d.pet=1.7f;
    d.direction=random.sign();
    d.m.ears=.87f;
    d.earSpeed=2.2f;
    affection(i);
    if(routine==Routine::Roam&&d.m.belly<.2f&&d.m.down<.4f&&d.m.perch<.04f&&d.m.sit<.17f)startHop(i,.224f);
    dogs[1-i].pause=.87f;
}
void World::point(float x,float y){
    if(fabsf(x-mouseX)+fabsf(y-mouseY)>.014f)lastMove=now;
    mouseX=x;mouseY=y;
}
void World::carry(int i,float x,float y){
    if(grip<0){
        play(Routine::Carried,i);
        grip=i;
        Dog& a=dogs[i];
        grabX=a.x-x;grabY=a.y-a.height-y;
        auto& n=mind.dog[i];n.anxiety+=nature[i].sensitive*3.1f;n.bound();
        a.held=true;a.hop=-1;a.height=0;a.earSpeed=1.65f;
    }
    Dog& d=dogs[grip];
    float old=d.x;
    d.x=safe(x+grabX,1.21f);
    d.y=std::clamp(y+grabY,min(floor,2.61f+.71f*d.m.hat),floor);
    d.skid=std::clamp(d.skid*.45f+(d.x-old)*6.f,-2.8f,2.8f);
    d.vx=d.vy=d.vertical=0;
}
void World::putDown(){
    if(grip<0)return;
    Dog& d=dogs[grip];
    d.held=false;
    float top=d.y;
    d.y=roaming?ground(top+.75f):floor-.12f;
    d.height=max(0.f,d.y-top);
    d.vertical=.20f;
    d.impact=d.height<.07f?.58f:0.f;
    d.m.flop=-.25f;
    time=0;stage=1;grip=-1;
}
void World::play(Routine mode,int who,bool manual){
    if(grip>=0)putDown();
    invitation={};hand={};
    routine=mode;
    left=dogs[0].x<=dogs[1].x?0:1;
    leader=who>=0?who:random.pick(2);
    stage=0;age=time=duration=0;
    mind.began(mode,frequency);
    echo=false;
    float mid=(dogs[0].x+dogs[1].x)*.5f;
    anchor=safe(mid,3.44f);
    lane=ground((dogs[0].y+dogs[1].y)*.5f);
    if(!roaming)lane=max(lane,floor-.955f);
    if(manual&&mode==Routine::Greet&&mouseX>=0&&mouseX<=w){
        anchor=safe(mouseX,3.28f);
        lane=roaming?ground(mouseY+1.39f):floor-.176f;
    }
    for(auto& d:dogs){
        d.targetX=d.x;d.targetY=d.y;
        d.wait=d.until=0;
        d.idle=Idle::Watch;
        d.catnap=false;d.leaveAlone=0;
        d.response=0;d.signaled=false;
        d.pause=0;
    }
    toy={};dir=anchor>w*.5f?-1.f:1.f;
    mark=0;
    if(mode==Routine::Roam){
        duration=energy==0?random.f(22.f,42.f):energy==1?random.f(10.4f,19.5f):random.f(6.f,11.5f);
        for(auto& d:dogs)d.until=random.f(.18f,2.24f);
    }
    if(mode==Routine::Dash){
        anchor=safe(anchor,min(4.f,w*.42f));
        lane=floor-random.f(.31f,.79f);
        leader=dir<0?left:1-left;
        turnPoint=safe(anchor+dir*random.f(6.7f,11.6f),1.97f);
    }
    if(mode==Routine::Fetch){
        float distLeft=dogs[left].x-1.73f,distRight=w-dogs[1-left].x-1.73f;
        dir=distRight>distLeft?1.f:-1.f;
        leader=dir>0?1-left:left;
        lane=ground(dogs[leader].y);
        if(!roaming)lane=max(lane,floor-.74f);
        if(w<10.f)dir=(dogs[leader].x<w*.5f)?1.f:-1.f;
    }
    if(hasPlace(mode)){
        const float pad=min(w*.5f,placeWidth*.5f+.018f);
        anchor=std::clamp(mid,pad,w-pad);
        lane=std::clamp(lane,min(placeTop+.01f,h-.56f),h-.56f);
        duration=outings[placeIndex(mode)].seconds;
    }
    if(mode==Routine::Walk)stroll();
    if(mode==Routine::Eat||mode==Routine::Drink||mode==Routine::Feast){
        const auto& a=mind.dog[0];const auto& b=mind.dog[1];
        if(who<0)leader=mode==Routine::Drink?(a.thirst>=b.thirst?0:1):(a.hunger>=b.hunger?0:1);
        mark=(mode==Routine::Feast|| (mode==Routine::Drink && (manual||min(a.thirst,b.thirst)>=43.f)))?1.f:0.f;
        duration=(mode==Routine::Drink?5.94f:7.62f);
    }
    if(mode==Routine::Care){
        if(who<0)leader=mind.dog[0].fatigue>=mind.dog[1].fatigue?0:1;
        duration=manual?22.5f:random.f(16.f,24.f);
    }
    if(mode==Routine::Quiet){
        duration=manual?12.5f:random.f(10.f,16.f);
        mark=min(5.56f,max(2.48f,w-3.72f));
    }
    if(mode==Routine::Snooze)duration=manual?45.f:random.f(13,energy==0?42.f:22.f);
    if(mode==Routine::Nap)duration=manual?64.f:random.f(17,energy==0?47.f:27.f);
    if(mode==Routine::Trick)mark=adorned(leader)?1.f:float(random.pick(4));
}
void World::choose(){
    const Forecast f=forecast();
    Choice c=f.select(random.f());
    if(c.what==Routine::Dash||c.what==Routine::Fetch){
        float p=interest(mind.dog[0],0)*(1+step(0,47,friendship.reconnect[0]));
        float q=interest(mind.dog[1],1)*(1+step(0,47,friendship.reconnect[1]));
        if(p+q>.02f)invite(random.f(0,p+q)<p?0:1,c.what);
        else play(Routine::Roam,-1,false);
    }else play(c.what,c.who,false);
}
void World::pair(Plan (&p)[2],float gap,float angle,float speed){
    gap=min(gap,max(1.48f,w-3.12f));
    for(int i=0;i<2;i++){
        float s=i==left?1.f:-1.f;
        aim[i]=safe(anchor-.5f*gap*s,1.52f);
        p[i].x=aim[i];p[i].y=lane+(i==0?.026f:-.026f);
        p[i].speed=speed;
        p[i].yaw=s*angle;p[i].face=-.44f*p[i].yaw;
    }
}
bool World::arrived(float accuracy)const{
    for(int i=0;i<2;i++)
        if(fabsf(aim[i]-dogs[i].x)>accuracy||fabsf(lane-dogs[i].y)>.24f)return false;
    return true;
}


void World::actIdle(int i,Plan& p,float dt){
    Dog& d=dogs[i];Dog& buddy=dogs[1-i];
    float side=i==left?1.f:-1.f;
    if(d.wait<=0&&d.until<=0){
        Idle choice=idleFor(i);
        d.last=d.idle=choice;d.signaled=false;
        d.catnap=false;d.leaveAlone=0;
        d.direction=random.sign();
        d.wait=random.f(2.47f,5.13f)*(energy==0?1.4f:energy==1?1.f:.74f);
        if(choice==Idle::Roll||choice==Idle::Scratch||choice==Idle::Groom||choice==Idle::Dig)d.wait=3.71f;
        if(choice==Idle::Rest||choice==Idle::Sit)d.wait+=random.f(2.8f,6.08f);
        d.until=d.wait;
        float maxTrip=choice==Idle::Scent?4.81f:energy==0?1.17f:3.44f;
        float nx=d.x;
        if(choice==Idle::Scent||random.pick(100)<(energy==0?18:51)){
            nx+=d.direction*random.f(.74f,maxTrip);
            nx+=std::clamp((buddy.x-d.x)*.172f,-1.56f,1.56f);
        }
        // A dog missing its friend drifts closer, still leaving room for a nap.
        const auto& own=mind.dog[i];
        const auto& other=mind.dog[1-i];
        float company=step(44.f,74.f,own.lonely)*step(40.f,18.f,max(other.anxiety,other.grump));
        nx=mix(nx,d.x+std::clamp(buddy.x-d.x-side*3.77f,-4.1f,4.1f),company);
        float low=side>0?1.81f:max(1.81f,buddy.x+2.81f);
        float high=side>0?min(w-1.81f,buddy.x-2.81f):w-1.81f;
        d.targetX=(low<high)?std::clamp(nx,low,high):safe(d.x,1.48f);
        float yRange=roaming?max(.41f,(floor-4.12f)*.72f):1.19f;
        d.targetY=ground(mix(floor-random.f(.09f,yRange),buddy.y+.22f*side,company));
        if(fabsf(d.targetX-d.x)<.81f&&fabsf(d.y-d.targetY)>1.55f)
            d.targetY=ground(d.y+random.f(-.47f,.63f));
    }
    p.x=d.targetX;p.y=d.targetY;
    p.speed=(d.idle==Idle::Scent?.871f:i?1.21f:1.45f)*(energy==0?.79f:1.f);
    float distance=hypotf(p.x-d.x,p.y-d.y);
    bool roaming=distance>.17f;
    if(!roaming||d.wait<=0)d.until-=dt;
    if(roaming&&d.wait>0&&d.until<d.wait-.03f){
        // New priority on a shared path. Finish standing up before moving.
        d.until=d.wait;
    }
    float t=d.wait-d.until;
    if(d.wait>0&&d.until<=0)d.wait=0;
    p.yaw=side*(.422f+.16f*sinf(now*.59f+i));
    p.face=-.42f*p.yaw+.126f*sinf(now*.95f+i*2.13f);
    float active=gate(t,0,.48f,d.wait-.53f,d.wait);
    if(d.idle==Idle::Scent){
        float snuffle=std::max(roaming?.75f:0.f,active);
        p.sniff=snuffle*(.88f+.127f*sinf(now*7.71f));
        p.wag=.58f;
        p.yaw=side*.791f;
        p.face=snuffle*.245f*sinf(now*3.4f);
    }
    if(roaming)return;
    switch(d.idle){
        case Idle::Dig:
            p.bow=.81f*active;
            p.dig=gate(t,.72f,1.1f,2.65f,3.19f);
            p.sniff=.26f*p.dig;p.ears=.63f;p.wag=.93f;
            p.sulk=.42f*p.dig;
            break;
        case Idle::Groom:
            p.perch=active;
            p.groom=gate(t,.84f,1.17f,2.35f,2.99f);
            p.pitch=p.groom*(.44f+.075f*sinf(10.77f*now));p.tilt=-.204f*p.groom;
            p.face=-.22f;p.blink=.97f*p.groom;p.lick=p.groom*(.5f+.5f*cosf(10.77f*now));
            break;
        case Idle::Yawn:
            p.sit=active;p.yawn=gate(t,.311f,.94f,1.56f,2.11f);
            p.pitch=-.237f*p.yawn;p.blink=active;p.wag=.19f;break;
        case Idle::Sneeze:
            p.squeeze=gate(t,.59f,.84f,1.24f,1.52f);
            p.pitch=-.27f*gate(t,0,.42f,.76f,.92f)+.365f*gate(t,.76f,.94f,1.07f,1.32f);
            p.shake=.26f*p.squeeze;p.surprise=gate(t,.04f,.33f,.78f,.944f);
            p.ears=.21f+.41f*gate(t,.84f,.94f,1.09f,1.39f);break;
        case Idle::Peek:
            p.sit=active;p.face=.61f*active*d.direction;
            p.tilt=-.21f*active*d.direction;p.wink=active*d.direction;
            p.blush=.76f*active;p.smile=active;p.wag=.69f;break;
        case Idle::Stretch:
            p.bow=active;
            p.stretch=gate(t,.61f,1.44f,d.wait-.72f,d.wait);
            p.blink=gate(t,.59f,.81f,1.55f,1.77f);
            p.smile=p.stretch;p.wag=.61f;break;
        case Idle::Scratch:
            p.sit=active;p.yaw=-.36f;p.face=.26f;
            p.scratch=gate(t,.86f,1.24f,2.41f,2.93f);p.blink=p.scratch;p.wag=.28f;break;
        case Idle::Listen:
            p.sit=.30f*active;p.ears=active;p.tilt=.404f*d.direction*active;
            if(t>d.wait*.54f)p.tilt*=-.68f;
            p.pitch=-.132f*active;p.wag=.57f;break;
        case Idle::Rest:
            p.down=active;p.wag=.167f;p.blink=gate(t,1,1.25f,d.wait-1,d.wait-.76f);
            if(d.catnap){
                p.nap=gate(t,-.04f,.67f,d.wait-1.24f,d.wait-.524f);
                p.blink=max(p.nap,p.blink);p.wag*=1-.9f*p.nap;
                p.pitch=.053f*p.nap;p.tilt=.138f*side*p.nap;
            }
            break;
        case Idle::Sit:
            p.perch=active;p.wag=.25f;
            p.smile=i==0?gate(t,.74f,1.f,2.04f,2.18f):0;
            p.tilt=d.direction*.13f*active;
            if(d.leaveAlone>0){
                d.leaveAlone=max(0.f,d.leaveAlone-dt);
                float away=step(0,1.76f,d.leaveAlone);
                p.yaw=mix(p.yaw,-side*.468f,away);
                p.face=mix(p.face,-side*.311f,away);
                p.sideLook=-side*away;p.smile*=1-away;
            }
            break;
        case Idle::Shake:
            p.shake=gate(t,.42f,.65f,1.03f,1.27f);
            p.blink=p.shake;p.wag=.58f;break;
        case Idle::Roll:
            p.down=active;p.belly=gate(t,.52f,1.18f,2.49f,3.21f);
            p.smile=p.belly;p.wag=.61f;break;
        default:
            p.tilt=.172f*d.direction*active;p.smile=(i==0?.96f:0)*active;break;
    }
}

void World::launch(){
    Dog& d=dogs[leader];
    toy.visible=true;
    toy.size=.05f;
    toy.x=safe(d.x+dir*(w<11.f?1.16f:2.21f),.43f);
    toy.y=lane;toy.h=1.82f;toy.dh=2.83f;
    float xStop=safe(d.x+dir*random.f(6.48f,10.86f),.784f);
    // Account for flight, two bounces and rolling drag.
    toy.dx=std::clamp((xStop-toy.x)/1.65f,-5.88f,5.88f);
    if(fabsf(toy.dx)<.44f)toy.dx=dir*.56f;
    toy.stop=0;
}
void World::plan(Plan (&g)[2],float dt){
    for(int i=0;i<2;i++){
        auto& p=g[i];
        p.x=dogs[i].x;p.y=dogs[i].y;
        p.yaw=(i==left?.39f:-.39f);p.face=-p.yaw*.51f;
    }
    const float t=time;
    const int other=1-leader;
    switch(routine){
    case Routine::Eat:case Routine::Feast:case Routine::Drink:case Routine::Walk:
    case Routine::Butterfly:case Routine::Flower:case Routine::HighFive:
    case Routine::Care:case Routine::Quiet:case Routine::Yawn:case Routine::Rise:
        episode(g,dt);break;
    case Routine::Garden:case Routine::Rain:case Routine::Snow:
    case Routine::Cinema:case Routine::Stars:case Routine::Train:
        outing(g,dt);break;
    case Routine::Mouse:mousePlan(g,dt);break;
    case Routine::Invite:interact(g,dt);break;
    case Routine::Count:break;
    case Routine::Welcome:
    case Routine::Greet:{
        const bool first=routine==Routine::Welcome;
        pair(g,span()+.14f,.31f,3.21f);
        if(stage==0){
            if(first||arrived()||t>6.f)next();
        }else{
            for(int i=0;i<2;i++){
                float u=t-.44f*i;
                auto& p=g[i];
                p.perch=gate(u,.148f,.824f,3.22f,3.93f);
                p.tilt=(i?-.31f:.29f)*gate(u,.16f,.52f,1.20f,1.55f);
                p.wave=gate(u,1.23f,1.62f,2.61f,3.02f);
                p.ears=.74f;p.wag=1;
                p.face=-.716f*p.yaw;
                p.smile=i?gate(u,.71f,.97f,2.97f,3.55f):1;
                p.joy=.61f;
                p.glow=.89f*gate(u,1.46f,1.67f,2.74f,3.01f);
                if(u>=1.68f && u-dt<1.68f)affection(i);
                if(i==leader&&u>=1.545f&&u-dt<1.545f)
                    sounds.bark(i,dogs[i].x/w,true,first?.49f:.64f);
            }
            if(t>4.28f){
                if(first)choose();
                else play(Routine::Roam,-1,false);
            }
        }
        break;
    }
    case Routine::Roam:{
        if(toy.visible){
            toy.stop+=dt;
            toy.size=1-step(min(duration-1.7f,5.4f),min(duration-.61f,6.49f),toy.stop);
            if(toy.size<.002f)toy={};
        }
        for(int i=0;i<2;i++)actIdle(i,g[i],dt);
        observe(g,dt);
        // Reserve two non-intersecting destinations before accelerating.
        // At a blocked path, the follower yields or takes one step away.
        int a=left,b=1-a;
        float space=min(3.648f,w-3.64f);
        float gap=g[b].x-g[a].x;
        if(gap<space&&fabsf(g[a].y-g[b].y)<2.22f){
            float center=.5f*(g[a].x+g[b].x);
            if(dogs[b].wait>0&&dogs[b].until<dogs[b].wait-.02f)center=g[b].x-space*.5f;
            else if(dogs[a].wait>0&&dogs[a].until<dogs[a].wait-.02f)center=g[a].x+space*.5f;
            center=safe(center,1.798f+space*.5f);
            g[a].x=dogs[a].targetX=center-.5f*space;
            g[b].x=dogs[b].targetX=center+.5f*space;
        }
        // Finish the current beat before committing to a shared scene.
        float urgent=0;
        for(auto& n:mind.dog)urgent=max(urgent,max({n.hunger,n.thirst,n.fatigue}));
        float due=min(duration,urgent>84.f?3.5f:urgent>70.f?8.f:duration);
        if(t<due&&considerPlay(dt))break;
        if(t>due&&grip<0&&(friendship.space<=0||urgent>=72.f)){
            bool ready=true;
            for(auto& d:dogs)if(d.pet>.2f||d.hop>=0||d.m.belly>.018f||d.m.scratch>.12f||d.m.groom>.1f||d.response>.13f)ready=false;
            if(ready||t>due+5.f)choose();
        }
        break;
    }
    case Routine::Carried:{
        Dog& d=dogs[leader];
        g[leader].yaw=std::clamp(-.23f*d.skid,-.54f,.54f);
        g[leader].tilt=.191f+.064f*d.skid;g[leader].smile=1;g[leader].wag=.77f;
        g[other].yaw=(d.x>dogs[other].x?.73f:-.73f);
        g[other].face=g[other].yaw*.24f;
        g[other].pitch=-.31f*sat((dogs[other].y-d.y+d.height)*.61f);
        g[other].tilt=-.213f;g[other].ears=.75f;
        if(stage && d.height<.015f && t>1.245f)play(Routine::Roam,-1,false);
        break;
    }


    case Routine::Snooze:{
        // Shift weight onto the haunches, nod off at different moments, and
        // let one head settle against the other. Keep the soles facing out.
        float close=stage==0?0:stage==1?step(2.98f,6.37f,t):1-step(.66f,2.04f,t);
        pair(g,1.955f,.169f,stage==0?2.087f:0.f);
        for(int i=0;i<2;i++){
            auto& p=g[i];
            float s=i==left?1.f:-1.f;
            p.face=-p.yaw*.467f;
            p.wag=.26f;
            if(!stage)continue;
            if(stage==1){
                float u=t-(i==leader?0.f:.263f);
                float nod1=gate(u,.91f,1.415f,1.61f,1.88f);
                float nod2=gate(u,2.31f,3.05f,3.18f,3.624f);
                float sleepy=step(3.33f,4.68f,u);
                float asleep=step(5.23f+(i==leader?0.f:.28f),6.6f+(i==leader?0.f:.5f),u);
                float gentle=sinf((u-4.f)*1.156f-.47f*i);
                p.perch=step(-.05f,.51f,u);
                p.dip=.57f*nod1+.83f*nod2+sleepy*(i?.19f:.33f)+.038f*gentle*asleep;
                p.blink=max(max(nod1,nod2),sleepy);
                p.ears=.27f*(1-sleepy);
                p.pitch=-.109f*p.perch+.068f*gentle*sleepy;
                p.sway=s*(.182f*nod1-.311f*nod2+close*(.524f+.083f*gentle));
                p.lean=s*(.409f+.032f*gentle)*close;
                p.tilt=s*(.145f*sleepy+.071f*gentle);
                p.face+=s*(i?.346f:.19f)*gate(u,1.31f,1.71f,2.412f,2.83f);
                p.nap=asleep;
                p.wag*=1-.879f*asleep;
                p.surprise=i!=leader?gate(u,1.678f,1.851f,2.295f,2.517f):0;
                p.paw=p.surprise*.524f;
                p.smile=i?0:gate(u,.03f,.37f,.82f,1.14f);
                if(i!=leader&&u>5.79f&&u-dt<=5.79f)affection(i);
            }else{
                float u=t-.23f*i;
                p.perch=1-step(.93f,1.68f,u);
                p.lean=s*.409f*close;
                p.sway=s*.524f*close;
                p.nap=1-step(.0f,.56f,u);
                p.tilt=.145f*s*close;
                p.blink=1-step(.38f,.74f,u);
                p.reach=gate(u,.34f,.61f,.974f,1.382f);
                p.dip=.21f*p.nap;
                p.pitch=-.29f*p.reach;
                p.smile=p.reach;p.ears=.57f;
            }
        }
        if(stage==0&&(arrived(.14f)||t>8.f))next();
        else if(stage==1&&t>duration)next();
        else if(stage==2&&t>2.68f)play(Routine::Roam,-1,false);
        break;
    }
    case Routine::Nuzzle:
    case Routine::Nap:{
        const bool nap=routine==Routine::Nap;
        float b=nap?.60f:.32f;
        float narrow=nap?2.69f:2.104f;
        if(stage==0){
            pair(g,narrow,.391f,2.21f);
            if(arrived()||t>8.45f)next();
        }else if(stage==1){
            float blend=step(.18f,1.36f,t);
            pair(g,narrow,b,0);
            for(int i=0;i<2;i++){
                auto& p=g[i];
                float s=(i==left?1.f:-1.f);
                float a=t-(i==leader?0.f:.32f);
                p.lean=s*(nap?.41f:.491f)*blend;
                p.tilt=s*(i==0?.096f:.21f)*blend;
                p.face=-p.yaw*.66f;
                p.wag=nap?.20f:.64f;
                if(nap){
                    p.down=step(0,.967f,a);
                    p.smile=gate(a,.354f,.722f,1.322f,1.812f);
                    p.stretch=p.smile;
                    p.blink=gate(a,.552f,.887f,1.48f,1.76f);
                    p.nap=step(1.716f,2.29f,a);
                    p.wag*=1-.86f*p.nap;
                    p.tilt=s*.127f;
                }else{
                    p.sit=step(.0f,1.18f,a);
                    p.blink=gate(a,1.23f,1.52f,3.40f,3.93f);
                    p.joy=.38f;
                    p.smile=i==0?gate(a,1.f,1.29f,3.42f,3.84f):0.f;
                    p.ears=.48f;
                    p.pitch=-.096f*blend;
                    if(a>1.72f&&a-dt<=1.72f)affection(i);
                }
            }
            if(t>(nap?duration:4.83f))next();
        }else{
            pair(g,narrow+.73f,.479f,.94f);
            for(int i=0;i<2;i++){
                float a=t-.244f*i;
                auto& p=g[i];
                if(nap){
                    p.nap=1-step(0,.48f,a);
                    p.down=1-step(.08f,.88f,a);
                    p.bow=gate(a,.38f,.98f,1.49f,1.87f);
                    p.stretch=p.bow;p.smile=p.bow;p.wag=.69f;
                }
            }
            if(t>(nap?2.39f:1.22f))play(Routine::Roam,-1,false);
        }
        break;
    }
    case Routine::Dash:{
        float gap=min(3.82f,max(1.8f,w-3.82f));
        if(stage<2){
            pair(g,gap,.93f,2.47f);
            if(stage==0){
                if(arrived()||t>7.47f)next();
            }else{
                for(int i=0;i<2;i++){
                    auto& p=g[i];
                    float u=t-i*.346f;
                    p.bow=gate(u,.13f,.473f,.99f,1.233f);
                    p.wag=1;p.joy=.44f;p.ears=.8f;
                    p.smile=1;
                    p.tilt=(i?-.32f:.149f)*gate(u,0,.24f,.73f,1.19f);
                }
                if(t>1.58f)next();
            }
        }else if(stage<4){
            int front=dir>0?1-left:left;
            for(int i=0;i<2;i++){
                bool before=i==front;
                Plan& p=g[i];
                float target=turnPoint-(before?0:3.64f)*dir;
                aim[i]=p.x=safe(target,1.77f);
                p.y=lane+(before?-.185f:.166f);
                p.speed=before?3.23f:3.38f;
                float exchange=stage==3?.69f:0.f;
                if(t<exchange+(!before?.38f:0))p.speed=0;
                p.wag=.84f;p.smile=1;p.joy=.52f;
                p.yaw=before?-.79f*dir:.84f*dir;
                p.face=-p.yaw*.28f;
                p.ears=.57f;
                if(!before)p.tilt=gate(t,.11f,.26f,.49f,.753f)*.26f;
                if(stage==3&&t<.92f){
                    // Break eye contact with the path and change roles.
                    float beat=gate(t,.01f,.26f,.489f,.867f);
                    p.yaw=(i==left?1.f:-1.f)*.864f;
                    p.face=-p.yaw*.19f;
                    p.sideLook=(i==left?1.f:-1.f)*beat;
                    p.bow=before?.726f*beat:0.f;
                    p.tilt=dir*(before?-.167f:.228f)*beat;
                    p.ears+=.319f*beat;
                    if(before&&t>=.334f&&t-dt<.334f)sounds.bark(i,dogs[i].x/w,false,.529f);
                }
            }
            bool done=arrived(.23f);
            if(done||t>min(8.67f,w/2.45f+1.25f)){
                next();
                if(stage==3){
                    dir=-dir;
                    turnPoint=safe(turnPoint+dir*random.f(6.78f,12.27f),1.77f);
                    startHop(front,.207f);
                }
            }
        }else{
            for(int i=0;i<2;i++){
                g[i].smile=1;g[i].tilt=.147f*(i?1:-1);
                g[i].sit=step(.113f,.683f,t);g[i].wag=.757f;
            }
            if(t>2.611f)play(Routine::Roam,-1,false);
        }
        break;
    }
    case Routine::Trick:{
        pair(g,3.41f,.54f,2.42f);
        if(stage==0){
            if(arrived()||t>7.22f)next();
        }else{
            auto& a=g[leader];auto& b=g[other];
            a.joy=.46f;a.wag=.836f;a.smile=1;
            b.sit=1;b.tilt=.335f*gate(t,.37f,.73f,2.1f,2.92f);
            b.yaw=(other==left?.77f:-.77f);b.face=-.139f*b.yaw;
            b.ears=.837f;b.wag=.619f;
            a.yaw*=.53f;a.face=-a.yaw*.65f;
            if(mark<.5f&&!adorned(leader)){
                a.down=gate(t,.12f,.62f,3.4f,4.074f);
                a.belly=gate(t,.63f,1.286f,2.64f,3.4f);
                a.blink=gate(t,1.213f,1.48f,2.306f,2.66f);
                if(t>=1.57f&&t-dt<1.57f)affection(other);
            }else if(mark<1.5f){
                a.perch=gate(t,.14f,.807f,3.114f,3.781f);
                a.wave=gate(t,.84f,1.23f,2.75f,3.04f);a.glow=a.wave;
                b.perch=gate(t,.73f,1.468f,3.35f,4.08f);b.wave=gate(t,1.501f,1.941f,2.97f,3.25f);b.smile=1;b.sit=0;
                if(t>=1.85f&&t-dt<1.85f)affection(leader);
            }else if(mark<2.5f){
                a.bow=gate(t,0,.41f,.68f,.924f);
                for(float u:{1.03f,1.86f,2.69f}){
                    if(t>=u&&t-dt<u)startHop(leader,.369f);
                    if(t>=u+.21f&&t-dt<u+.21f)startHop(other,.285f);
                }
                b.sit=0;a.ears=.8f;b.smile=1;
            }else{
                a.sit=1;a.scratch=gate(t,.715f,1.148f,2.49f,2.734f);
                a.blink=a.scratch;a.shake=gate(t,2.86f,3.0f,3.39f,3.51f);
                b.smile=1;
            }
            if(t>4.34f)play(Routine::Roam,-1,false);
        }
        break;
    }


    case Routine::Fetch:{
        auto& a=g[leader];auto& b=g[other];
        Dog& d=dogs[leader];
        a.wag=1;a.ears=.77f;b.wag=.71f;b.smile=1;
        a.yaw=dir*1.19f;a.face=-.24f*dir;
        b.yaw=dir*.78f;b.face=dir*.07f;
        if(stage>=3){returnBall(g,dt);break;}
        if(stage==0){
            a.bow=gate(t,.0f,.247f,.579f,.99f);
            b.tilt=-.36f;
            if(t>.613f){launch();next();}
        }else{
            // A little spin, energy loss on each impact and ground rolling resistance.
            toy.size=stage==1?step(.0f,.242f,t):1.f;
            toy.x+=toy.dx*dt;
            toy.rotation+=toy.dx*dt/.255f;
            if(toy.x<.34f||toy.x>w-.34f){toy.dx*=-.57f;toy.x=safe(toy.x,.34f);}
            if(toy.h>.2531f||toy.dh>.01f){
                toy.dh-=11.86f*dt;
                toy.h+=toy.dh*dt;
                if(toy.h<=.253f){
                    toy.h=.253f;toy.dh*=-.52f;toy.dx*=.778f;
                    if(toy.dh<.61f)toy.dh=0;
                    else sounds.put(toy.dh>2.f?Fx::Ball:Fx::Bounce,-1,toy.x/w,
                        .44f*sat(toy.dh/3.48f),1.09f-.058f*toy.dh,Sounds::Toy,.093f);
                }
            }else{
                toy.dx*=expf(-2.413f*dt);
                toy.stop+=dt;
            }
            if(t>.18f){
                a.x=safe(toy.x-1.309f*dir,1.38f);
                a.y=lane;
                a.speed=3.564f;
                b.x=safe(a.x-dir*3.46f,1.48f);
                b.y=ground(lane-.384f);b.speed=2.75f;
            }
            float delta=std::abs(toy.x-d.x);
            a.pitch=-.33f*sat((toy.h-1.19f)*.81f);
            a.sniff=step(2.42f,1.55f,delta)*step(1.25f,.32f,toy.h);
            b.pitch=.49f*a.pitch;
            if(stage==1){
                if((delta<1.52f&&toy.h<.46f&&t>1.045f)||t>5.54f){
                    next();toy.dx*=.251f;
                }
            }else{
                toy.mouth=leader;toy.link=step(.029f,.238f,t);
                a.sniff=1;a.hold=toy.link;
                if(t>.312f){
                    next();toy.dx=toy.dh=0;toy.link=1;
                    anchor=safe(d.x-2.96f*dir,4.02f);
                    mark=toy.rotation;
                    affection(leader);
                }
            }
        }
        break;
    }
    }
}

void World::move(int i,const Plan& plan,float dt){
    auto& d=dogs[i];auto& m=d.m;
    Plan p=plan;
    const float lastSurprise=m.surprise,lastNod=m.doze,lastRoll=m.belly,lastLick=m.lick;
    const float lastSneeze=m.squeeze,lastYawn=m.yawn,lastChew=m.chew,lastSniff=m.sniff,lastShake=m.shake;
    emote(i,p,dt);
    // Turn partly sideways before rolling so the feet clear the cheeks.
    if(p.belly>0||m.belly>.0001f){
        float side=i==left?1.f:-1.f;
        float turn=step(.015f,.51f,max(p.belly,m.belly));
        p.yaw=mix(p.yaw,1.17f*side,turn);
        p.face=mix(p.face,.84f*side,step(.39f,.97f,m.belly));
        p.ears+=.24f*turn;
    }
    auto damp=[dt](float& a,float b,float k=10.f){a=mix(a,b,ease(k,dt));};
    float dx=p.x-d.x,dy=p.y-d.y,len=hypotf(dx,dy);
    bool stop=d.held||d.height>.01f||d.pet>.38f||d.pause>0||p.speed<.05f;
    float target=stop?0:std::min(p.speed,sqrtf(2.f*4.52f*len));
    if(len<.041f||m.perch>.019f||m.tuck>.006f||m.groom>.12f||m.eat>.21f||m.down>.471f||m.sit>.53f||m.belly>.021f)target=0;
    float yaw=p.yaw;
    if(target>.15f){
        float desired=atan2f(dx,max(.06f,fabsf(dy)*.617f));
        desired=std::clamp(desired,-1.496f,1.496f);
        float turnWeight=step(.066f,.411f,len);
        if(routine==Routine::Snooze&&stage)turnWeight*=.018f;
        if(routine==Routine::Nuzzle&&stage)turnWeight*=.144f;
        yaw=mix(yaw,desired,turnWeight);
        float turn=fabsf(yaw-m.yaw);
        target*=1-step(.68f,1.627f,turn)*.953f;
        target*=1-sat(m.belly+m.down)*.87f;
    }
    float acc=target>2?8.57f:6.15f;
    auto approach=[&](float& a,float b){a+=std::clamp(b-a,-acc*dt,acc*dt);};
    approach(d.vx,target*dx/max(len,.0001f));approach(d.vy,target*dy/max(len,.0001f));
    if(!d.held){
        d.x=safe(d.x+dt*(d.vx+d.skid),1.46f);
        d.y=ground(d.y+dt*d.vy);
        if(d.height>0){
            d.vertical-=14.15f*dt;
            d.height+=d.vertical*dt;
            if(d.height<0){
                d.height=0;d.impact=min(1.f,-d.vertical*.146f);d.vertical=0;
                d.earSpeed=4.8f*d.impact;
                if(d.impact>.147f)sounds.paw(i,d.x/w,.31f*d.impact,true);
            }
        }
    }
    damp(d.skid,0.f,d.held?4.75f:3.514f);
    m.clock=now;
    float speed=hypotf(d.vx,.86f*d.vy)/dogScale(i);
    float running=step(1.48f,2.95f,speed);
    float length=mix(.883f,1.593f,running);
    float turning=step(.858f,3.296f,fabsf(d.headingVelocity))*(1-step(.13f,1.2f,speed));
    turning*=1-sat(2*(m.perch+m.down+m.belly+m.sit+m.dangle+m.bow));
    m.stride=fract(m.stride+dt*(speed/length+turning*1.14f));
    m.speed=speed;
    damp(m.stepWeight,max(turning*.471f,step(.035f,.381f,speed)),speed>.08f?21.f:12.f);
    float walk=step(.099f,1.321f,speed);
    if((routine==Routine::Snooze||routine==Routine::Nuzzle)&&stage)walk*=.024f;
    float facing=mix(p.face,yaw>0?-.466f:.466f,walk);
    float blink=p.blink,tilt=p.tilt,pitch=p.pitch;
    if(routine==Routine::Roam||routine==Routine::Welcome||routine==Routine::Greet){
        float px=mouseX-d.x,py=mouseY-(d.y-d.height-(1.42f+.18f*m.perch)*dogScale(i));
        float attention=(1-step(1.51f,6.85f,hypotf(px,py)))*step(4.14f,2.51f,now-lastMove)*(1-walk);
        attention*=1-sat(p.belly+p.scratch+p.down+p.sniff);
        facing=mix(facing,std::clamp(px*.285f-yaw*.67f,-.774f,.774f),attention);
        pitch=mix(pitch,std::clamp(.144f*py,-.42f,.257f),attention);
        tilt+=attention*.119f*d.direction;
        damp(m.curiosity,attention);
    }else damp(m.curiosity,0);
    if(d.pause>0){
        const auto& pal=dogs[1-i];
        yaw=pal.x>d.x?.84f:-.84f;
        facing=-.21f*yaw;
        tilt=.239f;p.ears=.92f;
    }
    if(d.pet>0){
        float w=gate(d.pet,0,.42f,1.58f,1.743f);
        tilt=mix(tilt,.235f*d.direction,w);
        yaw*=1-.58f*w;facing*=1-.8f*w;
        pitch-=.151f*w;
        p.joy=w;p.smile=1;p.wag=1;p.ears=.88f;
        blink=max(blink,gate(d.pet,.48f,.79f,1.42f,1.563f));
        p.glow=w*.81f;
    }
    float old=m.yaw;
    // The look leads the shoulders. Limit how quickly a dog can pivot
    // and retain angular velocity when plans change in mid-turn.
    auto spring=[&](float& v,float& vel,float goal,float k,float cap){
        vel=std::clamp(vel+dt*(k*k*(goal-v)-vel*k*1.96f),-cap,cap);
        v+=dt*vel;
    };
    float anticipate=std::clamp((yaw-m.yaw)*.457f,-.442f,.442f);
    spring(m.yaw,d.headingVelocity,yaw,(walk>.14f?12.8f:10.56f)*(i?.94f:1.f),i?5.08f:5.79f);
    damp(m.turn,std::clamp((m.yaw-old)*.149f/dt,-1.f,1.f),10.f);
    spring(m.look,d.lookVelocity,std::clamp(facing+anticipate-.092f*m.turn,-.965f,.965f),17.62f,5.116f);
    spring(m.tilt,d.tiltVelocity,tilt,16.81f,3.761f);
    spring(m.pitch,d.pitchVelocity,pitch,17.49f,4.82f);
    float free=1.f-walk;
    bool settled=speed<.022f&&(len<.175f||p.speed<.02f)&&!d.held&&d.hop<0&&d.height<=0.f;
    damp(m.perch,settled?p.perch:0.f,settled?8.74f:10.1f);
    damp(m.reach,p.reach*free,9.4f);damp(m.showPaw,p.paw*free,9.f);
    damp(m.doze,p.dip,13.f);damp(m.sway,p.sway,8.21f);
    damp(m.sit,p.sit*free,6.46f);damp(m.wave,p.wave*free);
    damp(m.down,p.down*free,6.92f);damp(m.stretch,p.stretch*free);
    damp(m.bow,p.bow*free,10.38f);damp(m.sniff,p.sniff,7.55f);
    damp(m.belly,p.belly*free,8.13f);damp(m.scratch,p.scratch*free,10.65f);
    damp(m.lean,p.lean*free);damp(m.asleep,p.nap*free,5.48f);
    damp(m.shake,p.shake);damp(m.dangle,d.held?1.f:0.f);
    damp(m.wag,max(.73f*walk,p.wag),6.81f);
    damp(m.ears,p.ears,6.85f);
    m.headwear=m.belly<.012f?worn[i][0]:0;m.neckwear=m.belly<.012f?worn[i][1]:0;
    damp(m.hat,(party||m.headwear==1)&&m.belly<.01f?1.f:0.f);
    if(m.hat<.001f)m.hat=0;
    damp(m.ball,p.hold,24.f);
    damp(m.joy,p.joy,8.1f);
    damp(m.smile,max(p.smile,walk*(i?.59f:.931f)),10.6f);
    damp(m.glow,p.glow,7.31f);
    d.nextBlink-=dt;
    if(d.nextBlink<0){
        d.lid=.198f;
        if(d.twice<=0&&random.pick(9)==0){d.nextBlink=.388f;d.twice=1;}
        else {d.nextBlink=random.f(2.42f,6.37f);d.twice=0;}
    }
    if(d.lid>0){
        blink=max(blink,gate(d.lid,0,.078f,.102f,.191f));
        d.lid-=dt;
    }
    damp(m.blink,blink,37.f);
    float startle=d.held?1.f:routine==Routine::Fetch && stage==1?gate(time,0,.07f,.266f,.505f):0.f;
    damp(m.surprise,max(startle,p.surprise),18.f);
    damp(m.happy,max(p.happy,max(gate(d.pet,.39f,.65f,1.36f,1.506f),routine==Routine::Nuzzle?p.blink:0.f)),16.f);
    damp(m.blush,max(p.blush,max(d.pet>0?.81f:0.f,routine==Routine::Nuzzle?p.blink*.79f:0.f)),8.f);
    damp(m.gaze,std::clamp(2.f*m.look-m.turn+p.sideLook,-1.f,1.f),15.f);
    float lastAsk=fabsf(m.beckon);
    damp(m.beckon,p.beckon*free,17.f);
    if(lastAsk>.138f&&fabsf(m.beckon)<=.138f&&routine==Routine::Invite)
        sounds.paw(i,d.x/w,.159f);
    damp(m.brace,p.brace*free,15.f);damp(m.shakePaw,p.shakePaw*free,13.f);
    damp(m.offer,p.offer*free);damp(m.high,p.high);damp(m.reachOut,p.reachOut);
    damp(m.groom,p.groom*free);damp(m.dig,p.dig*free);damp(m.eat,p.eat*free,13.f);
    damp(m.chew,p.chew,24.f);damp(m.swallow,p.swallow,17.f);
    damp(m.meal,p.meal,16.f);damp(m.food,p.food,16.f);
    if(p.meal>.01f)m.sip=p.sip;
    damp(m.lick,p.lick,21.f);damp(m.worry,p.worry,10.f);damp(m.wink,p.wink,17.f);
    damp(m.sulk,p.sulk);damp(m.squeeze,p.squeeze,19.f);
    damp(m.yawn,p.yawn);damp(m.shine,p.shine);
    damp(m.tuck,p.tuck*free,15.f);damp(m.rise,p.rise*free,15.f);
    // Use actual motion threshold crossings, so a gesture interrupted
    // before contact can't leave a delayed sound hanging in the queue.
    const float pos=d.x/w;
    if(d.pet>=1.56f&&d.pet-dt<1.56f&&m.ball<.01f&&m.meal<.1f&&
       m.asleep<.15f&&sounds.touchGap[i]<=0&&routine!=Routine::Invite){
        if(mind.repeatPet[i]>4.3f||mind.dog[i].grump>32)
            sounds.breath(Fx::Huff,i,pos,.438f);
        else if(mind.dog[i].joy>58)
            sounds.bark(i,pos,false,.431f);
        else sounds.breath(i?Fx::Whine:Fx::Wonder,i,pos,.393f);
        sounds.touchGap[i]=sounds.dice.f(3.61f,5.77f);
    }
    if(lastSurprise<.51f&&m.surprise>=.51f&&!d.held&&m.asleep<.1f&&m.ball<.1f)
        sounds.gesture(Fx::Lift,i,pos,.26f,1.128f,routine==Routine::Snooze?.578f:1.77f);
    if(routine==Routine::Snooze&&lastNod<.43f&&m.doze>=.43f&&m.asleep<.1f){
        if(time<2.f)sounds.gesture(Fx::Dew,i,pos,.145f,.86f,.74f);
        else sounds.gesture(Fx::Drift,i,pos,.167f,1.025f,2.f);
    }
    if(lastRoll<.52f&&m.belly>=.52f)
        sounds.gesture(Fx::Swish,i,pos,.23f,.98f);
    if(lastSneeze<.64f&&m.squeeze>=.64f)
        sounds.breath(i?Fx::Achoo:Fx::Sneeze,i,pos,.584f);
    if(lastShake<.49f&&m.shake>=.49f&&m.neckwear)
        sounds.put(Fx::Tag,i,pos,.312f,1.f,Sounds::Bells,3.6f);
    if(lastYawn<.48f&&m.yawn>=.48f&&routine!=Routine::Invite)
        sounds.breath(Fx::Sigh,i,pos,.478f,1.33f);
    if(lastSniff<.694f&&m.sniff>=.694f&&m.meal<.1f&&sounds.sniffGap[i]<=0&&
       (routine==Routine::Walk||routine==Routine::Roam)){
        bool twice=sounds.dice.pick(2)!=0;
        Fx nose=twice?Fx::Sniff:Fx::Snort;
        if(routine==Routine::Walk||sounds.natural)nose=i?Fx::Snuffle:Fx::Whiff;
        sounds.breath(nose,i,pos,.287f);
        sounds.sniffGap[i]=sounds.dice.f(5.2f,10.2f);
    }
    if(!d.held&&d.hop<0&&d.height==0&&m.asleep<.1f&&m.meal<.1f){
        if(m.groom>.6f&&lastLick<.71f&&m.lick>=.71f)
            sounds.put(Fx::Lick,i,pos,.195f,i?.944f:1.087f,Sounds::Groom,.943f);
        // Paw heights in solve() alternate on a half-cycle of the dig.
        if(m.dig>.65f&&floorf(now*13.1f/pi)!=floorf((now-dt)*13.1f/pi))
            sounds.put(Fx::Brush,i,pos,.202f,i?.914f:1.137f,Sounds::Scrape,1.194f);
    }
    if(lastChew<.54f&&m.chew>=.54f&&m.eat>.63f&&m.meal>.85f){
        constexpr Fx bites[]={Fx::Crunch,Fx::Bite,Fx::Nibble};
        Fx sound=m.sip>.5f?(sounds.dice.pick(2)?Fx::Sip:Fx::Lap):bites[sounds.dice.pick(3)];
        sounds.put(sound,i,pos,m.sip>.5f?.256f:.274f,i?.904f:1.08f,Sounds::Food,m.sip>.5f?.317f:.391f);
    }
    if(m.tuck<.0001f&&p.tuck==0)m.tuck=0;
    if(m.rise<.0001f&&p.rise==0)m.rise=0;
    damp(m.openArms,p.openArms);damp(m.wrist,p.wrist);
    if(d.heart>0){
        d.heart+=dt/1.334f;
        if(d.heart>=1)d.heart=0;
    }
    m.heart=d.heart;
    d.pet=max(0.f,d.pet-dt);d.pause=max(0.f,d.pause-dt);
    m.tailTime=fmodf(m.tailTime+dt*((i?3.81f:4.72f)+m.wag*9.71f+walk)*(1-.83f*m.asleep),tau);
    m.breath=sinf(now*(i?2.52f:2.89f)+1.196f*i);
    float jump=0,compress=d.impact;
    d.impact*=expf(-9.61f*dt);
    if(d.hop>=0){
        d.hop+=dt;
        if(d.hop>=.134f&&d.hop-dt<.134f&&!d.held&&m.ball<.1f&&m.asleep<.1f){
            if(routine==Routine::Trick&&i==leader)sounds.bark(i,pos,false,.437f,true);
            else if(routine==Routine::Invite)sounds.gesture(Fx::Plip,i,pos,.215f,1.13f,.277f);
        }
        float phase=(d.hop-.134f)/.407f;
        jump=d.giggle*4*sat(phase)*(1-sat(phase));
        compress=max(compress,.53f*gate(d.hop,0,.092f,.093f,.188f));
        if(phase>=1.f){
            d.impact=.627f;d.hop=-1;d.earSpeed=4.64f;
            sounds.paw(i,pos,.299f,true);
        }
    }
    bool chasing=routine==Routine::Dash||routine==Routine::Fetch;
    bool rest=(routine==Routine::Dash&&stage==4&&time>.224f)||
              (routine==Routine::Fetch&&stage==5&&time>1.107f);
    float mouthFree=1-sat(m.ball+m.asleep+m.eat+m.dangle);
    sounds.recover(i,pos,speed,dt,chasing,rest&&mouthFree>.987f&&m.sniff<.22f);
    damp(m.pant,sounds.tongue(i)*mouthFree,51.f);
    damp(m.voice,step(0,.072f,sounds.mouth[i])*mouthFree,51.f);
    m.jump=jump;damp(m.squash,compress,26.f);
    float pull=.19f*sinf(tau*m.stride*2-.76f)*m.stepWeight+.059f*sinf(now*4.8f+i)+.51f*jump-.43f*m.squash;
    d.earSpeed+=dt*((pull-d.ear)*211.f-d.earSpeed*13.6f);
    d.ear+=dt*d.earSpeed;m.flop=d.ear;
}
void World::plant(int i,float dt){
    Dog& d=dogs[i]; Motion& m=d.m;
    float scale=dogScale(i);
    Vec root{d.x/scale,-d.y/scale,0};
    auto toGround=Mat::Rz(m.yaw),toLocal=Mat::Rz(-m.yaw);
    float free=1-sat(4.f*(m.dangle+m.down+m.sit+m.perch+m.scratch+m.belly+m.bow+m.jump+d.height));
    // Correct footprint drift in the ground plane, then release continuously
    // as the wrist swings forward. The reach cap also permits a tight pivot.
    for(int j=0;j<4;j++){
        auto& c=d.contact[j];
        auto g=pawStep(m,j);
        Vec base={(j&1)?.33f:-.33f,j<2?-.441f:.515f,.164f};
        if(j<2)base.y-=.242f*m.sniff;
        Vec raw=toGround*(base+g.offset)+root;
        bool planted=g.phase<g.duty&&m.stepWeight>.154f&&free>.62f;
        bool moving=free>.62f&&d.height<=0&&!d.held&&d.hop<0&&m.speed>.226f;
        if(!moving)c.lifted=false;
        else if(g.arc>.118f&&m.stepWeight>.24f)c.lifted=true;
        if(planted){
            if(j<2&&m.beckon*((j&1)?1.f:-1.f)>.031f){
                c.planted=false;c.offset={};m.planted[j]={};
                continue;
            }
            if(!c.planted){
                c.anchor=raw+toGround*c.offset;
                if(c.lifted)sounds.foot(i,j,d.x/w,m.speed,m.stepWeight*free,routine==Routine::Roam);
                c.lifted=false;
            }
            Vec delta=toLocal*(c.anchor-raw);
            delta.z=0;
            float k=min(1.f,.194f/max(.00001f,delta.len()));
            c.offset=delta*k;
        }else c.offset=c.offset*expf(-dt*(g.arc*34.f+13.f));
        c.planted=planted;
        m.planted[j]=c.offset*free;
    }
}
void World::stepTime(float dt){
    now+=dt;time+=dt;age+=dt;
    sounds.advance(dt);
    friendship.space=max(0.f,friendship.space-dt);
    for(auto& t:friendship.reconnect)t=max(0.f,t-dt);
    if(now>3600.f){now-=3600.f;lastMove-=3600.f;}
    Plan g[2];
    plan(g,dt);
    for(int i=0;i<2;i++)move(i,g[i],dt);
    // A shared personal-space limit avoids spontaneous overlap, even on narrow displays.
    if(grip<0 && routine!=Routine::Carried){
        float sep=std::abs(dogs[0].y-dogs[1].y);
        float d=dogs[1-left].x-dogs[left].x;
        float gap=routine==Routine::Snooze?1.78f:routine==Routine::Nuzzle?2.07f:routine==Routine::Welcome?2.48f:
            routine==Routine::Nap?2.63f:2.48f+.534f*(dogs[0].m.stepWeight+dogs[1].m.stepWeight);
        if(routine==Routine::Roam && dogs[0].wait<=0&&dogs[1].wait<=0)gap=min(gap,2.49f);
        if(routine==Routine::Trick)gap=min(gap,3.27f);
        if(routine==Routine::Care)gap=2.31f;
        if(hasPlace(routine))gap=outings[placeIndex(routine)].gap-.15f;
        if(routine==Routine::HighFive||routine==Routine::Flower)gap=1.986f;
        if(routine==Routine::Butterfly||routine==Routine::Rise||routine==Routine::Yawn)gap=2.45f;
        if(routine==Routine::Drink||routine==Routine::Feast||routine==Routine::Eat)gap=2.82f;
        if(playing())gap=min(gap,playing(MouseGame::Follow)?2.98f:2.61f);
        if(routine==Routine::Greet)gap=min(gap,span());
        if(routine==Routine::Fetch&&stage>=3)gap=min(gap,3.4f);
        gap=min(gap,w-2.92f)*(1-step(1.48f,2.59f,sep));
        if(d<gap){
            float push=min((gap-d)*.5f,dt*(d<1.71f?2.45f:1.521f));
            if(dogs[0].m.perch>.085f||dogs[1].m.perch>.085f)push=0;
            dogs[left].x=safe(dogs[left].x-push,1.46f);
            dogs[1-left].x=safe(dogs[1-left].x+push,1.46f);
        }
    }
    for(int i=0;i<2;i++)plant(i,dt);
    live(dt);
    if(!playing()&&age>max(84.f,duration+24.f)&&grip<0)play(Routine::Roam,-1,false);
}
void World::tick(float dt){
    sounds.begin();
    if(!std::isfinite(dt)||dt<=0.f)return;
    int n=std::clamp((int)ceilf(dt*120.f),1,48);
    for(int i=0;i<n;i++)stepTime(min(.4f,dt)/n);
}
}

