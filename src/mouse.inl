// Mouse play shares the ordinary gait, contacts, expression and voice solver.
// All coordinates are relative to the selected work area, in pet units.
namespace pups {
void World::mouseGame(MouseGame game,int who){
    play(Routine::Mouse,who==1?1:0);
    hand.game=game;
    lastMove=now;
    dir=leader==left?1.f:-1.f;
    auto& d=dogs[leader];
    // Leave room in front for the rope. The friend gives way instead of
    // being pulled across the desktop when the dogs are far apart.
    const float space=min(game==MouseGame::Tug?4.17f:3.07f,max(1.48f,w-3.56f));
    float mid=safe(d.x+dir*space*.5f,1.78f+space*.5f);
    aim[leader]=mid-dir*space*.5f;
    aim[1-leader]=safe(mid+dir*space*.5f+dir*max(0.f,dir*(dogs[1-leader].x-mid)-space*.5f));
    hand.x=(dogs[0].x+dogs[1].x)*.5f;
    hand.y=d.y;
}
void World::stopMouse(){
    if(!playing())return;
    bool walkBack=playing(MouseGame::Follow)&&!roaming;
    play(Routine::Roam,-1,false);
    if(walkBack)for(auto& d:dogs)d.targetY=ground(floor-.21f);
}
void World::mouseTap(int i,bool onPaw){
    if(!playing()||playing(MouseGame::Follow)||playing(MouseGame::Tug)||i!=leader){
        stopMouse();tap(i);return;
    }
    if(stage>1)return;
    if(playing(MouseGame::Paw)&&!onPaw)return;
    hand.cue=true;
}
bool World::takeRing(float centerX,float centerY){
    if(!playing(MouseGame::Tug)||stage!=1||time<.18f||!overDesktop())return false;
    hand.fromX=mouseX;hand.fromY=mouseY;
    hand.x=centerX<0?mouseX:centerX;hand.y=centerY<0?mouseY:centerY;
    hand.holding=true;next();return true;
}
void World::releaseRing(){
    if(!hand.holding)return;
    hand.holding=false;
    // The release carries energy forward but cannot launch the pet.
    hand.jerk=hand.pull;
    hand.x=hand.dx;hand.y=hand.dy;
    next();
}
void World::mousePlan(Plan (&g)[2],float dt){
    const int other=1-leader;
    const bool active=overDesktop();
    const float t=time;
    auto& a=g[leader];auto& b=g[other];
    auto& dog=dogs[leader];auto& pal=dogs[other];
    const float pan=dog.x/w;
    auto beat=[&](float when){return t>=when&&t-dt<when;};
    hand.away=active?0.f:hand.away+dt;
    if(playing(MouseGame::Follow)){
        // Two lanes ease towards the pointer. Keeping the dogs on opposite
        // sides leaves the actual pointer clear when the pair catches up.
        if(now-lastMove>12.f||hand.away>2.4f){stopMouse();return;}
        if(active){
            float x=safe(mouseX,3.39f),y=ground(mouseY+1.24f);
            if(fabsf(x-hand.x)>.057f)hand.x=mix(hand.x,x,ease(11.1f,dt));
            if(fabsf(y-hand.y)>.057f)hand.y=mix(hand.y,y,ease(10.f,dt));
        }
        float rest=step(.55f,1.52f,now-lastMove);
        for(int i=0;i<2;i++){
            auto& p=g[i];auto& d=dogs[i];
            float side=i==left?1.f:-1.f;
            p.x=safe(hand.x-side*min(1.61f,(w-3.6f)*.5f));
            p.y=ground(hand.y+(i==leader?.106f:-.18f));
            float dist=hypotf(p.x-d.x,p.y-d.y);
            if(dist<.16f&&d.m.speed<.09f){p.x=d.x;p.y=d.y;}
            float fresh=1-.29f*step(59,97,mind.dog[i].fatigue);
            p.speed=(i?5.24f:4.91f)*fresh*step(i==leader?.04f:.16f,i==leader?.25f:.42f,age);
            float dx=active?mouseX-d.x:side;
            p.yaw=std::clamp(.29f*dx,-.55f,.55f);
            p.face=std::clamp(.35f*dx-p.yaw*.74f,-.58f,.58f);
            p.pitch=std::clamp(.18f*(mouseY-d.y+1.4f),-.43f,.27f);
            p.smile=.9f;p.wag=.92f;p.ears=.54f;
            if(dist<.28f){
                p.tilt=side*(.16f*rest+.06f*sinf(now*2.8f+i));
                p.shine=.63f;p.joy=.38f;
                if(i==leader)p.bow=.59f*gate(now-lastMove,.41f,.72f,1.03f,1.54f);
                else p.sit=step(2.1f,2.8f,now-lastMove);
            }
        }
        return;
    }
    if((stage<=1&&age>19.f)||(stage<=1&&hand.away>3.f)){stopMouse();return;}
    b.x=aim[other];b.speed=2.72f;
    b.yaw=-dir*.73f;b.face=-dir*.12f;
    b.tilt=-dir*(.155f+.055f*sinf(now*2.84f));
    b.ears=.65f;b.wag=.48f;
    b.sit=step(.83f,1.28f,age)*step(.27f,.096f,fabsf(pal.x-b.x));
    a.x=aim[leader];a.speed=2.35f;
    a.yaw=dir*.108f;
    float lookX=active?mouseX-dog.x:0,lookY=active?mouseY-dog.y+1.3f:0;
    a.face=std::clamp(.19f*lookX-a.yaw,-.55f,.55f);
    a.pitch=std::clamp(.165f*lookY,-.334f,.222f);
    a.tilt=.084f*dir;a.ears=.77f;a.wag=.77f;a.shine=.48f;
    if(stage==0){
        // Let a previous pose (including a roll or a greeting) settle before
        // accepting contact. Clicks on the chest during this beat are queued.
        auto& m=dog.m;
        bool ready=dog.hop<0&&dog.height<.01f&&m.speed<.09f&&dog.pet<.2f&&
            fabsf(a.x-dog.x)<.156f&&m.perch+m.down+m.belly+m.meal+m.shakePaw<.16f;
        hand.settle=ready?hand.settle+dt:0;
        if(hand.settle>.109f)next();
        return;
    }
    a.x=dog.x;a.speed=0;
    if(playing(MouseGame::Tug)){
        if(stage==2){
            // Keep the grab point relative to the original click. A stiff
            // handle follows quick sweeps, but the dog's weight lags behind.
            float x=std::clamp((mouseX-hand.fromX)*dir,-.886f,1.67f);
            float y=std::clamp(mouseY-hand.fromY,-1.69f,1.46f);
            float speed=hypotf(hand.dx-x*dir,hand.dy-y);
            hand.dx=mix(hand.dx,x*dir,ease(38,dt));
            hand.dy=mix(hand.dy,y,ease(38,dt));
            float force=sat(.83f*max(0.f,x)+.52f*fabsf(y)+.33f*min(1.f,speed));
            hand.spring+=dt*(136.f*(force-hand.pull)-17.24f*hand.spring);
            hand.pull=sat(hand.pull+dt*hand.spring);
            hand.effort+=dt*hand.pull;
            if(beat(.024f))sounds.gesture(Fx::Tap,leader,pan,.35f,1.09f,.29f);
            if(hand.pull>.33f&&speed>.074f)
                sounds.put(Fx::Brush,leader,pan,.21f+.17f*hand.pull,.78f+.31f*hand.pull,Sounds::Scrape,.414f);
            if(hand.pull>.53f&&hand.effort>.28f)
                sounds.put(Fx::Rumble,leader,pan,.205f,leader?.94f:1.15f,Sounds::Voice,2.63f);
            if(t>45.f||hand.away>3.f)releaseRing();
        }else if(stage==3){
            float rebound=expf(-6.3f*t)*cosf(13.67f*t);
            hand.dx=hand.x*rebound;hand.dy=hand.y*rebound;hand.pull=hand.jerk*rebound;
            if(beat(.061f))sounds.gesture(Fx::Swish,leader,pan,.295f,1.21f,.5f);
            if(beat(.316f)){
                affection(leader);
                auto& n=mind.dog[leader];n.joy+=2.f+min(6.f,6.f*hand.effort);n.lonely-=5.f;n.bound();
            }
            if(beat(.672f))sounds.paw(leader,pan,.27f);
            if(t>1.85f){stopMouse();return;}
        }
        float shake=stage==2?hand.pull:stage==3?gate(t,.19f,.34f,.84f,1.27f):0.f;
        float play=stage==3?1-step(1.14f,1.54f,t):1;
        float pulse=shake*sinf(16.1f*t+dog.m.tailTime*.27f);
        a.hold=play;a.yaw=.511f*dir;a.face=dir*(-.164f+.127f*pulse);
        a.bow=play*(.158f+.258f*max(0.f,hand.pull)+.064f*pulse);
        a.brace=hand.pull+.13f*pulse;
        a.lean=-dir*(.684f*hand.pull-.161f*pulse);
        a.pitch=.044f+.188f*hand.dy-.084f*hand.pull;
        a.tilt=dir*(.102f+.23f*pulse+.112f*hand.dy);
        a.blink=.69f*step(.62f,1.f,hand.pull);
        a.wag=.97f;a.ears=.45f+.281f*pulse;a.shine=.31f;
        a.smile=1-play;a.happy=stage==3?.88f*(1-play):0;
        b.surprise=.67f*step(.41f,.91f,hand.pull);b.wag+=.33f*shake;
        b.tilt+=dir*.118f*pulse;
        if(stage==1&&beat(.166f))sounds.gesture(Fx::Lift,leader,pan,.27f,1.06f);
        return;
    }
    const bool biscuit=playing(MouseGame::Treat),paw=playing(MouseGame::Paw);
    const bool sit=playing(MouseGame::Sit);
    if(stage==1){
        if(paw){
            a.sit=step(0,.37f,t);a.shakePaw=dir*step(.29f,.598f,t);
            a.lean=-dir*.34f;a.tilt=-dir*.173f;a.smile=.74f;
            a.high=.49f+.31f*sinf(t*4.3f);
            if(beat(.526f))sounds.gesture(Fx::Lift,leader,pan,.289f,1.22f,.5f);
        }else if(biscuit){
            a.sit=step(.41f,.946f,t);
            a.shine=.93f;a.pitch-=.053f;
            a.tilt=dir*.135f*sinf(t*2.9f);
            hand.closeTime=hand.nearNose&&active?hand.closeTime+dt:0;
            if(hand.closeTime>.145f)hand.cue=true;
            if(beat(.317f))sounds.breath(leader?Fx::Snuffle:Fx::Whiff,leader,pan,.267f);
        }else{
            a.tilt=dir*(.181f+.053f*sinf(t*3.286f));a.smile=.72f;
            a.shine=.85f;
        }
        if(hand.cue&&t>(paw?.48f:.036f)){
            if(biscuit){
                hand.fromX=mouseX;hand.fromY=mouseY;
                stage=3;time=0;
            }else next();
        }
        return;
    }
    if(stage==2){
        a.face=-a.yaw;a.pitch=-.106f;
        float end;
        if(paw){
            end=.73f;
            a.sit=1;a.shakePaw=dir*(1-step(.336f,.656f,t));
            a.high=.51f+.483f*sinf(17.3f*t);
            a.lean=-dir*.37f;a.blink=gate(t,0,.14f,.37f,.57f);
            a.wag=1;a.joy=.69f;a.happy=.87f;a.smile=1;
            if(beat(.062f))sounds.paw(leader,pan,.49f,true);
        }else if(sit){
            end=1.19f;
            a.sit=step(.1f,.42f,t);a.smile=1;a.ears=.94f;
            a.surprise=gate(t,0,.073f,.17f,.38f);
            a.shine=.91f;a.pitch-=.127f*a.sit;a.tilt=-dir*.19f*a.sit;
            if(beat(.439f))sounds.paw(leader,pan,.31f,true);
        }else{
            end=3.344f;
            a.surprise=gate(t,0,.076f,.21f,.417f);
            a.down=gate(t,.19f,.612f,2.536f,3.11f);
            a.belly=gate(t,.546f,1.197f,1.982f,2.671f);
            a.blink=gate(t,.592f,.901f,1.645f,1.747f);
            a.wink=gate(t,1.582f,1.736f,1.987f,2.197f);
            a.wag=1-a.blink;
            b.surprise=gate(t,.387f,.604f,1.46f,1.846f);
            b.tilt+=dir*.38f*gate(t,.75f,1.21f,2.f,2.46f);
            if(beat(.107f))sounds.gesture(Fx::Plip,leader,pan,.338f,1.19f,.269f);
        }
        if(t>end){
            hand.fromX=dog.x+dir*1.116f;hand.fromY=dog.y-1.92f;
            next();
        }
        return;
    }
    // Stage 3: the same bite is shared by the cursor biscuit and rewards.
    // There is no bowl. Hunger changes only once the biscuit reaches the lips.
    a.sit=(!biscuit||dog.m.sit>.28f)?1.f:0.f;
    a.face=-a.yaw+.118f*dir*(1-step(0,.48f,t));a.pitch=-.124f;
    a.tilt=dir*.053f;a.shine=1-step(.094f,.318f,t);
    a.chew=gate(t,.236f,.31f,.995f,1.056f)*(.48f+.52f*cosf(21.78f*(t-.314f)));
    a.swallow=gate(t,.986f,1.145f,1.22f,1.349f);
    a.lick=gate(t,1.27f,1.414f,1.49f,1.63f);
    a.blink=gate(t,.24f,.353f,.909f,1.083f);
    a.wag=.99f;a.happy=step(.267f,.51f,t);a.smile=max(step(1.1f,1.28f,t),.74f*a.chew);
    a.blush=a.happy*.87f;a.joy=.53f*a.happy;
    b.shine=gate(t,.09f,.329f,.81f,1.37f);
    b.pitch=.17f*b.shine;b.smile=.65f*a.smile;
    if(!hand.eaten&&t>=.296f){
        hand.eaten=true;
        auto& n=mind.dog[leader];
        n.hunger-=biscuit?13.f:7.f;n.joy+=6.14f;n.lonely-=7.8f;n.grump-=3.25f;n.bound();
        sounds.put(biscuit?Fx::Crunch:Fx::Bite,leader,pan,.44f,leader?.96f:1.09f,Sounds::Food,.23f);
    }
    if(beat(.638f))sounds.put(Fx::Nibble,leader,pan,.267f,1.084f,Sounds::Food,.37f);
    if(beat(1.16f))affection(leader);
    if(beat(1.392f))sounds.put(Fx::Lick,leader,pan,.224f,1.123f,Sounds::Groom,.68f);
    if(t>2.44f)stopMouse();
}
}
