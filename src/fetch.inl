namespace pups {
void World::returnBall(Plan (&g)[2],float dt){
    const int i=leader,j=1-i;
    auto& give=g[i];auto& get=g[j];
    auto& d=dogs[i];auto& pal=dogs[j];
    const float t=time,s=i==left?1.f:-1.f;
    const float space=min(4.725f,w-3.23f);
    pair(g,space,.85f,stage==3?2.41f:0.f);
    give.face=.063f*s;give.wag=1;give.ears=.73f;
    get.face=-.104f*s;get.wag=.84f;get.ears=.625f;
    give.sideLook=s;get.sideLook=-s;
    auto pulse=[&](float at){return t>=at&&t-dt<at;};
    if(stage==3){
        // Bring it back before trying to share it. A waiting friend watches
        // the mouth instead of walking away at the instant of the catch.
        toy.link=1;toy.mouth=i;toy.x=d.x;toy.y=d.y;toy.h=1;
        give.hold=1;give.sniff=1-step(0,.481f,t);
        give.tilt=-.157f*s;get.tilt=.261f*s;
        get.shine=.84f;get.smile=.93f;
        if(t>.87f&&arrived(.17f))next();
        else if(t>8.7f){
            // A pet dragged across a very large monitor may be too far
            // away for a short pass. Put it down instead of teleporting it.
            stage=5;time=0;
        }
        return;
    }
    float from=safe(d.x+s*1.364f*dogScale(i),.63f);
    float to=safe(pal.x-s*1.357f*dogScale(j),.63f);
    if(stage==4){
        // Lower the head, let go, wait for a bounce, then roll with drag.
        // One contact point at each end avoids two coincident toy meshes.
        float lower=gate(t,.087f,.568f,.857f,1.31f);
        float catchIt=gate(t,1.141f,1.693f,1.97f,2.493f);
        float release=step(.469f,.694f,t);
        float take=step(1.733f,1.982f,t);
        give.sniff=lower;give.hold=1-release;
        give.pitch=.087f*lower;give.yaw+=.113f*s*lower;
        give.smile=step(.882f,1.272f,t);give.happy=gate(t,2.08f,2.42f,2.75f,3.02f);
        give.tilt=-.177f*s*give.smile;
        get.pitch=.172f*gate(t,.441f,1.14f,1.275f,1.76f);
        get.sniff=catchIt;get.hold=take;get.yaw-=.094f*s*catchIt;
        get.smile=1-step(.56f,1.085f,t);get.shine=step(1.845f,2.372f,t);
        get.tilt=.229f*s*gate(t,.032f,.42f,.88f,1.34f)-.139f*s*get.shine;
        get.wag+=.16f*catchIt;
        float phase=sat((t-.569f)/1.199f);
        float roll=1-sq(1-phase);
        float lift=sat((t-.681f)/.291f);
        toy.h=.253f+.367f*lift*(1-lift);
        toy.x=mix(from,to,roll);toy.y=mix(d.y,pal.y,roll);
        toy.rotation=mark+(to-from)*roll/.253f;
        toy.mouth=t<1.13f?i:j;
        toy.link=t<1.13f?1-release:take;
        if(pulse(.682f)||pulse(.978f))
            sounds.put(Fx::Bounce,-1,toy.x/w,t<.88f?.26f:.139f,1.21f,Sounds::Toy,.13f);
        if(pulse(2.193f))affection(j);
        if(t>2.938f){
            // The receiver can roll it back once, or keep it at their paws.
            const auto& n=mind.dog[j];
            float again=(.083f+.48f*step(24,71,n.exercise)+.29f*step(56,87,n.joy))*
                        (1-step(37,67,n.fatigue))*(1-step(18,47,n.grump));
            ++toy.passes;leader=j;mark=toy.rotation;time=0;
            if(toy.passes>1||random.f()>=again)stage=5;
        }
        return;
    }
    // Set it at the new owner's paws. The toy remains in the room while
    // they return to separate activities, then quietly rolls to a stop.
    float drop=step(.421f,.731f,t);
    give.sniff=gate(t,.093f,.523f,.794f,1.24f);
    give.hold=1-drop;give.sit=step(1.03f,1.65f,t);
    give.blink=gate(t,.719f,.846f,.98f,1.124f);
    give.happy=gate(t,1.174f,1.51f,2.178f,2.573f);
    give.smile=step(.77f,1.17f,t);give.blush=.76f*give.happy;
    get.sit=step(.49f,1.314f,t);get.smile=1;get.tilt=.24f*s;
    get.pitch=.201f*(1-step(1.03f,1.728f,t));
    if(pulse(1.263f))affection(j);
    float roll=1-sq(1-sat((t-.63f)/1.194f));
    float bounce=sat((t-.713f)/.357f);
    toy.link=1-drop;toy.mouth=i;toy.h=.253f+.394f*bounce*(1-bounce);
    toy.x=safe(from+.451f*s*roll,.364f);toy.y=d.y;toy.rotation=mark+.451f*s*roll/.253f;
    if(pulse(.714f))sounds.put(Fx::Ball,-1,toy.x/w,.229f,1.05f,Sounds::Toy,.14f);
    if(t>2.69f){
        Ball onFloor=toy;
        play(Routine::Roam,-1,false);
        toy=onFloor;toy.mouth=-1;toy.link=toy.stop=0;
        toy.dx=toy.dh=0;
    }
}
}

