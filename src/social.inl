namespace pups {
namespace {
float interest(const Needs& n,int i){
    float wants=step(10,65,n.exercise);
    float keen=step(36,82,n.joy);
    float lonely=step(19,71,n.lonely);
    float unease=max(step(24,55,max(n.anxiety,n.grump)),
                     step(41,70,n.fatigue));
    return (.15f+.33f*wants+.25f*keen+.23f*lonely)*nature[i].play*
           (1-unease)*(1-step(53,77,max(n.hunger,n.thirst)));
}
float absorbed(const Dog& d){
    if(d.wait<=0)return 0;
    switch(d.idle){
    case Idle::Groom:case Idle::Dig:case Idle::Roll:return .81f;
    case Idle::Scratch:case Idle::Rest:case Idle::Yawn:return .61f;
    case Idle::Shake:case Idle::Scent:return .39f;
    case Idle::Sit:case Idle::Peek:return .18f;
    default:return 0;
    }
}
bool lyingDown(const Dog& d){
    return (d.idle==Idle::Rest&&d.m.down>.36f)||d.m.asleep>.41f;
}
}
bool World::considerPlay(float dt){
    if(mind.cooldown[int(Routine::Invite)]>0||friendship.space>0)return false;
    bool chase=mind.cooldown[int(Routine::Dash)]==0;
    bool ball=mind.cooldown[int(Routine::Fetch)]==0;
    if(!chase&&!ball)return false;
    for(const auto& n:mind.dog)
        if(max({n.hunger,n.thirst,n.fatigue})>74.f||n.anxiety>61.f)return false;
    for(int i=0;i<2;i++){
        auto& d=dogs[i];
        if(d.pet>0||d.pause>0||d.hop>=0||d.response>0||d.m.belly>.05f||
           d.m.groom>.1f||d.m.dig>.21f||d.m.scratch>.23f||d.m.asleep>.21f)continue;
        float& clock=friendship.check[i];
        clock-=dt*(energy==0?.41f:energy==2?1.34f:1.f);
        if(clock>0)continue;
        // A moment between the dog's own activities, not a periodic roll
        // at render rate. A sleeping or engrossed friend need not be ready.
        if(d.wait>0&&d.until>.45f&&d.idle!=Idle::Listen&&d.idle!=Idle::Watch)continue;
        clock=random.f(9.f,20.f);
        float reconnect=step(0,47,friendship.reconnect[i]);
        float urge=interest(mind.dog[i],i)*(.67f+.57f*reconnect);
        if(random.f()>=urge)continue;
        invite(i,ball&&(!chase||random.f()<(i?.58f:.41f))?Routine::Fetch:Routine::Dash);
        return true;
    }
    return false;
}
void World::invite(int who,Routine game){
    if(grip>=0||who<0||who>1)return;
    int listener=1-who;
    // Preserve the receiver's actual activity across the transition.
    Dog busy=dogs[listener];
    play(Routine::Invite,who,false);
    dogs[listener]=busy;
    dogs[listener].response=0;
    dogs[listener].pause=0;
    invitation.game=game==Routine::Fetch?game:Routine::Dash;
    invitation.shy=random.f()<(who?.25f:.54f);
    friendship.reconnect[who]=0;
}
void World::settleReply(){
    const Reply reply=invitation.reply;
    const int asker=leader,listener=1-asker;
    const bool yes=joined(reply);
    auto& a=mind.dog[asker];auto& b=mind.dog[listener];
    float cool=yes?random.f(18.f,32.f):random.f(36.f,54.f);
    mind.cooldown[int(Routine::Invite)]=cool;
    friendship.check[asker]=random.f(8.f,18.f);
    friendship.check[listener]=random.f(3.f,9.f);
    // The outcome changes how they feel. A refusal doesn't cost affection.
    if(yes){
        a.lonely-=5.f;b.lonely-=3.5f;
        a.joy+=3.1f;b.joy+=1.9f;
        a.grump-=1.8f;b.grump-=1.3f;
        mind.bond=min(100.f,mind.bond+.97f);
        a.bound();b.bound();
        Routine activity=reply==Reply::Stroll?Routine::Walk:invitation.game;
        play(activity,reply==Reply::Stroll?listener:asker,false);
        if(activity==Routine::Dash){
            // Their mutual bows have already happened. Let the proposer
            // break away first when there is enough space on that side.
            float s=asker==left?-1.f:1.f;
            float space=s<0?dogs[asker].x-1.8f:w-dogs[asker].x-1.8f;
            if(space>=3.42f)dir=s;
            leader=dir<0?left:1-left;
            turnPoint=safe(dogs[leader].x+dir*random.f(4.7f,8.6f),1.88f);
            stage=2;
        }
        return;
    }
    a.joy-=1.27f;a.lonely+=.86f;
    b.grump-=reply==Reply::Space?4.3f:1.61f;
    b.anxiety-=2.68f;
    a.bound();b.bound();
    friendship.reconnect[listener]=cool+random.f(42.f,77.f);
    friendship.space=reply==Reply::Doze?12.3f:random.f(7.1f,10.9f);
    Dog busy=dogs[listener];
    play(Routine::Roam,asker,false);
    duration=max(duration,friendship.space);
    auto& d=dogs[listener];
    if(reply==Reply::Busy&&busy.wait>0&&busy.until>.22f){
        d=busy;
        d.signaled=true;
    }else{
        d.idle=d.last=reply==Reply::Doze?Idle::Rest:reply==Reply::Busy?Idle::Scent:Idle::Sit;
        d.wait=reply==Reply::Doze?random.f(8.f,12.f):random.f(3.8f,5.9f);
        d.until=d.wait-.94f;
        d.catnap=reply==Reply::Doze;
        d.leaveAlone=reply==Reply::Space?2.56f:0;
        d.signaled=true;
    }
    // The other dog occupies itself. The listener doesn't have to follow.
    auto& first=dogs[asker];
    first.idle=first.last=random.pick(2)?Idle::Scent:Idle::Dig;
    first.wait=first.until=random.f(3.71f,5.31f);
    first.direction=asker==left?-1.f:1.f;
    first.targetX=safe(first.x+first.direction*random.f(.42f,2.27f));
    first.targetY=ground(first.y+random.f(-.48f,.6f));
}


void World::interact(Plan (&g)[2],float dt){
    const int i=leader,j=1-i;
    Dog& d=dogs[i];Dog& pal=dogs[j];
    Plan& a=g[i];Plan& b=g[j];
    auto& q=invitation;
    const float side=i==left?1.f:-1.f;
    const float t=time;
    const float x=d.x/w,y=pal.x/w;
    auto cross=[&](float v){return t>=v&&t-dt<v;};
    float apart=min(3.78f,max(2.7f,w-3.64f));
    float gap=side*(pal.x-d.x);
    float dist=hypotf(pal.x-d.x,pal.y-d.y);
    a.yaw=.793f*side;a.face=.114f*side;a.sideLook=.82f*side;
    a.ears=.77f;a.wag=.86f;
    if(!stage){
        actIdle(j,b,dt);
        // Walk up to a moving friend without pulling it out of a sniff or
        // abruptly translating either body. Wait out a roll before making eye contact.
        a.x=safe(pal.x-side*apart,1.61f);
        a.y=ground(pal.y+side*.113f);
        a.speed=mix(1.79f,3.1f,step(4.7f,8.2f,dist));
        a.tilt=side*.196f*step(5.7f,3.78f,dist);
        a.shine=.56f;a.smile=.62f;
        if(gap<apart+.34f&&gap>1.75f&&fabsf(a.y-d.y)<.43f&&
           (t>.49f||d.m.speed<.24f)&&pal.m.belly<.08f&&pal.m.shake<.33f&&
           d.m.perch<.19f&&d.m.down<.13f&&pal.pet<.22f){
            q.focus=absorbed(pal);
            q.lying=lyingDown(pal);
            if(q.lying||mind.dog[j].anxiety>41)q.shy=true;
            q.notice=random.f(.21f,.49f)+.33f*q.focus+(q.lying?.26f:0.f);
            q.anchor=d.x;
            pal.targetX=pal.x;pal.targetY=pal.y;
            next();
        }else if(t>14.f)play(Routine::Roam,-1,false);
        return;
    }
    if(stage==1){
        // Ears first, then eye contact, then a clear bow. The two voices
        // are offset in time, even when both dogs are very eager.
        if(t<q.notice){
            if(pal.wait>0)actIdle(j,b,dt);
            b.speed=0;
        }else{
            float look=step(q.notice,q.notice+.38f,t);
            b.yaw=-side*(.37f+.24f*look);b.face=-.29f*side*look;
            b.tilt=.28f*side*look;b.sideLook=-side*look;
            b.ears=.12f+.76f*look;b.wag=.27f+.25f*look;
            b.surprise=.44f*gate(t,q.notice,q.notice+.24f,q.notice+.44f,q.notice+.68f);
            if(q.lying){b.down=.89f;b.blink=1-look;b.pitch=.1f-.21f*look;}
            else if(pal.idle==Idle::Sit)b.perch=1;
        }
        float bow=step(.46f,.86f,t);
        a.bow=bow*(.895f+.074f*sinf(11.f*t));
        a.tilt=side*(.21f*gate(t,0,.18f,.41f,.74f)-.104f*bow);
        a.wag=1;a.ears=.91f;a.joy=.37f;
        a.pitch=-.126f*bow-.121f*gate(t,.764f,.852f,.962f,1.14f);
        a.shine=.94f;a.smile=bow;
        if(q.shy){
            a.beckon=-side*gate(t,.04f,.28f,.456f,.681f);
            a.pitch+=.046f*a.beckon*side;
            a.ears-=.435f*(1-bow);
            a.tilt+=side*.114f*(1-bow);
            a.wag-=.38f*(1-bow);
            a.smile*=.62f;
        }else if(q.game==Routine::Dash){
            float stepIn=gate(t,.036f,.256f,.29f,.62f);
            a.bow+=.242f*stepIn;
            a.lean=side*.41f*stepIn;
            a.tilt-=side*.181f*stepIn;
            a.joy+=.36f*stepIn;
        }
        if(cross(.804f)){
            if(q.shy)sounds.breath(i?Fx::Whine:Fx::Wonder,i,x,.59f);
            else sounds.bark(i,x,true);
        }
        if(t>=1.065f+q.notice&&pal.pet<.23f){
            q.reply=responseTo(mind,j,q.focus,q.lying,energy).draw(random.f());
            next();
        }
        return;
    }
    float wait=q.reply==Reply::WarmUp?1.21f:0;
    float u=t-wait;
    a.bow=.93f*(1-step(.12f,.741f,t));
    a.pitch=-.12f*a.bow;
    a.tilt=-.252f*side*gate(t,.07f,.33f,.83f,1.29f);
    a.smile=1-step(.29f,1.03f,t);
    b.yaw=-.61f*side;b.face=-.29f*side;b.sideLook=-side;
    b.tilt=.28f*side*(1-step(0,.3f,t));
    b.ears=.857f;b.wag=.572f;
    if(q.reply==Reply::Play||q.reply==Reply::WarmUp){
        if(wait>0){
            // A sideways look, one ear lifting, and a second, tentative bow.
            float doubt=gate(t,.0f,.346f,.733f,1.213f);
            b.tilt-=.279f*side*doubt;b.face+=.78f*side*doubt;
            b.worry=.6f*doubt;b.ears-=.46f*doubt;
            b.sideLook+=1.5f*side*doubt;b.sit=.39f*doubt;
            b.blink=gate(t,.61f,.698f,.787f,.924f);
            if(cross(.262f))sounds.breath(Fx::Snort,j,y,.32f);
            b.beckon=side*gate(t,.71f,.934f,1.15f,1.341f);
            a.tilt-=side*.131f*doubt;
            a.wag-=.53f*doubt;
        }
        b.bow=gate(u,.115f,.506f,.843f,1.212f);
        b.pitch=-.165f*b.bow;b.tilt-=.178f*side*b.bow;
        b.wag+=.428f*step(0,.44f,u);b.joy=.54f*b.bow;
        b.smile=step(.13f,.49f,u);b.shine=b.smile;b.blush=.52f*b.bow;
        a.smile=max(a.smile,step(.41f,.75f,u));a.joy=.44f*a.smile;
        a.happy=gate(u,.54f,.79f,1.13f,1.33f);a.blush=.72f*a.happy;
        a.ears+=.16f*b.bow;a.glow=.52f*a.happy;
        if(cross(wait+.431f))sounds.bark(j,y,false,.637f);
        if(cross(wait+.766f))startHop(i,q.reply==Reply::Play?.266f:.163f);
        if(u>1.408f)settleReply();
    }else if(q.reply==Reply::Stroll){
        float nose=gate(t,.399f,.82f,1.63f,2.162f);
        b.sniff=nose;b.face+=side*.347f*nose;b.wag+=.24f*nose;
        b.tilt-=.214f*side*gate(t,1.63f,2.163f,2.46f,2.76f);
        b.shine=step(1.63f,2.163f,t);b.smile=b.shine;
        a.sniff=.88f*gate(t,1.14f,1.661f,2.27f,2.71f);
        a.smile=max(a.smile,step(1.98f,2.48f,t));
        a.wag+=.136f*a.sniff;
        if(cross(.724f))sounds.breath(Fx::Sniff,j,y,.394f);
        if(cross(1.625f))sounds.breath(Fx::Snort,i,x,.34f);
        if(t>2.77f)settleReply();
    }else{
        bool nap=q.reply==Reply::Doze;
        bool busy=q.reply==Reply::Busy;
        float turn=step(.21f,.992f,t);
        if(nap){
            b.yawn=gate(t,.096f,.603f,1.083f,1.581f);
            b.pitch=-.248f*b.yawn+.093f*turn;
            b.down=q.lying?1.f:step(.782f,1.78f,t);b.wag=.155f-.096f*turn;
            b.blink=max(b.yawn,step(1.148f,1.714f,t));
            b.ears=.41f-.54f*turn;b.tilt=-side*.137f*turn;
            b.face+=.323f*side*turn;
            if(cross(.373f))sounds.breath(Fx::Sigh,j,y,.543f,1.1f);
        }else if(busy&&t>.534f){
            if(pal.idle==Idle::Dig&&pal.wait-pal.until>2.52f&&t<.57f){
                pal.wait=3.71f;pal.until=3.18f;
            }
            actIdle(j,b,dt);
            if(pal.idle==Idle::Watch||pal.idle==Idle::Listen||pal.idle==Idle::Peek){
                b.sniff=.843f*turn;b.yaw=-.083f*side;b.tilt=.127f*side;
                if(cross(.974f))sounds.breath(Fx::Snort,j,y,.363f);
            }
        }else{
            float glance=gate(t,1.67f,1.98f,2.244f,2.64f);
            b.sulk=busy?.42f*turn:.965f*gate(t,.03f,.346f,1.71f,2.693f);
            b.yaw=side*mix(-.61f,.462f,turn);
            b.face=side*(-.29f+.647f*turn-.73f*glance);
            b.sideLook=side*(-1.f+2.f*turn-2.f*glance);
            b.tilt=-.184f*side*turn;b.pitch=-.117f*turn+.154f*glance;
            b.ears=.67f-.867f*turn;b.wag=.41f-.31f*turn;
            b.blink=gate(t,.33f,.484f,.965f,1.24f);
            b.sit=step(.55f,1.23f,t);
            if(cross(.351f)){
                bool crossMood=mind.dog[j].grump>16||(!busy&&sounds.dice.pick(3)==0);
                sounds.breath(crossMood?(j?Fx::Rumble:Fx::Murmur):Fx::Huff,j,y,busy?.29f:.516f);
            }
        }
        // Notice the answer before backing off. Look back once, then give
        // the friend room, even when they cannot physically retreat at an edge.
        float hear=gate(t,.32f,.68f,1.27f,1.92f);
        a.ears-=.95f*hear;a.wag-=.57f*hear;
        a.worry=(nap?.48f:.74f)*hear;a.pitch+=.138f*hear;
        a.blink=gate(t,.84f,.97f,1.115f,1.27f);
        a.tilt+=.163f*side*hear;
        float leave=step(1.31f,2.13f,t);
        a.yaw-=1.38f*side*leave;a.face-=.18f*side*leave;
        // Leave room for a last footfall and the retriever's turning ear.
        a.x=safe(q.anchor-side*(nap?.79f:1.32f),1.71f);
        a.speed=t>1.47f?1.382f:0;a.sideLook*=1-leave;
        a.sniff=.53f*step(2.28f,2.88f,t);
        if(t>3.11f)settleReply();
    }
}
}

