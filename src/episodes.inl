namespace pups {
void World::stroll(){
    // The nose leads. Stop at two different scent patches on the way
    // across the usable width, taking turns to discover them.
    lane=roaming?ground(lane+random.f(-.926f,1.19f)):floor-random.f(.28f,.85f);
    dir=anchor>w*.5f?-1.f:1.f;
    float radius=min(w*.492f,3.87f);
    turnPoint=safe(anchor+dir*random.f(4.29f,7.55f),radius);
    mark=anchor;
}
void World::episode(Plan (&g)[2],float dt){
    const float t=time;
    int other=1-leader;
    auto pulse=[&](float v,float at){return v>=at&&v-dt<at;};
    auto done=[&](){play(Routine::Roam,-1,false);};
    auto meet=[&](float gap,float angle,float speed=2.22f){
        pair(g,gap,angle,stage?0.f:speed);
        if(!stage){
            if(arrived(.138f)||t>min(w/2.f+3.f,13.f))next();
            return false;
        }
        return true;
    };
    if(routine==Routine::Eat||routine==Routine::Drink||routine==Routine::Feast){
        bool water=routine==Routine::Drink;
        if(!meet(3.798f,.466f,2.171f))return;
        for(int i=0;i<2;i++){
            Plan& p=g[i];float s=i==left?1.f:-1.f;
            float u=t-(i==leader?.071f:.573f);
            bool join=i==leader||mark>.5f;
            if(!join){
                p.sit=gate(t,.32f,.96f,duration-.62f,duration);
                p.yaw=.797f*s;p.face=.095f*s;p.ears=.531f;
                p.tilt=-.281f*s*gate(t,.66f,1.052f,2.24f,2.89f);
                p.smile=gate(t,1.31f,1.71f,3.7f,4.38f);
                p.sideLook=s;p.wag=.466f;
                p.blink=gate(t,2.1f,2.18f,2.26f,2.36f);
                if(pulse(t,4.71f))affection(i);
                continue;
            }
            p.yaw=s*.579f;p.face=-.027f*s;
            float start=.863f,end=duration-1.33f;
            float take=gate(u,start,start+.54f,end-.46f,end);
            float cycle=fract((u-start)*(water?2.57f:1.26f)+i*.06f);
            float chew=gate(cycle,.04f,.33f,.49f,.9f)*take;
            p.meal=gate(u,.0f,.36f,duration-.403f,duration);
            p.food=1-step(start+.05f,end-.23f,u);p.sip=water?1:0;
            p.eat=take;p.chew=chew;
            p.sniff=take*(.997f-.068f*chew);
            p.pitch=take*(.024f+.044f*cosf(cycle*tau));
            p.yaw+=.019f*chew*s;
            p.swallow=gate(u,end-.031f,end+.223f,end+.334f,end+.621f);
            p.pitch-=.16f*p.swallow;
            p.lick=max(gate(u,end+.18f,end+.33f,end+.558f,end+.871f),water?chew:0.f);
            p.wag=.718f-.236f*take;p.ears=.476f-.16f*take;
            p.happy=gate(u,end-.058f,end+.119f,end+.647f,end+.954f);
            p.blink=take*.77f*gate(cycle,.24f,.46f,.64f,.9f);
            p.smile=.88f*p.happy;
            p.blush=.81f*p.happy;
            p.shine=gate(u,.036f,.29f,.694f,.956f);
            if(water&&pulse(u,end+.119f))
                sounds.put(Fx::Gulp,i,dogs[i].x/w,.251f,i?.92f:1.06f,Sounds::Food,.64f);
            if(pulse(u,end+.329f))affection(i);
        }
        if(t>duration+.83f)done();
        return;
    }
    if(routine==Routine::Walk){
        bool second=stage>=2;
        bool stop=stage==1||stage==3;
        float spread=min(3.91f,max(2.f,w-3.75f));
        float target=second?turnPoint:mix(mark,turnPoint,.47f);
        for(int i=0;i<2;++i){
            float s=i==left?1.f:-1.f;
            auto& p=g[i];
            float u=t-(i==(second?other:leader)?0.f:.69f);
            aim[i]=p.x=safe(target-s*spread*.5f,1.64f);
            p.y=ground(lane+(i?.093f:-.081f));
            p.speed=stop?0.f:1.583f;
            p.yaw=s*.772f;p.face=-s*.071f;
            p.wag=.674f;p.ears=.74f;
            if(stop){
                float nose=gate(u,.04f,.47f,2.06f,2.55f);
                p.sniff=nose*(.86f+.121f*cosf(now*9.7f));
                p.face+=nose*.291f*sinf(u*5.61f);
                p.tilt=-s*.323f*gate(u,2.14f,2.62f,3.02f,3.381f);
                p.shine=step(2.24f,2.67f,u);p.glow=.66f*gate(u,2.38f,2.54f,2.82f,3.12f);
                p.smile=p.shine;p.wag+=nose*.16f;
            }else{
                p.sniff=gate(fract(t*.391f+.41f*i),0,.211f,.42f,.781f)*.683f;
            }
        }
        if(!stop&&(arrived(.175f)||t>8.38f))next();
        else if(stop&&t>3.68f){if(second)done();else next();}
        return;
    }
    if(routine==Routine::Quiet){
        if(!meet(mark,.408f,1.81f))return;
        for(int i=0;i<2;i++){
            auto& p=g[i];float s=i==left?1.f:-1.f;
            float u=t-.64f*i;
            float soothe=step(2.18f,6.47f,u);
            p.sulk=.786f*(1-soothe);p.yaw=mix(-.648f,.4f,soothe)*s;
            p.face=-p.yaw*.76f+.231f*s*soothe;
            p.blink=gate(u,1.48f,2.38f,4.47f,5.f);
            p.down=gate(u,.246f,1.06f,duration-1.497f,duration-.713f);
            p.stretch=.66f*gate(u,1.23f,2.36f,3.478f,4.846f);
            p.tilt=.122f*s;p.wag=.09f+.24f*soothe;
            p.smile=soothe*.63f;
        }
        if(t>duration+.54f)done();
        return;
    }
    if(routine==Routine::Care){
        // The tired dog gets to sleep. Their companion stays awake alongside.
        if(!meet(2.527f,.47f,1.89f))return;
        auto& p=g[leader];auto& buddy=g[other];
        float s=other==left?1.f:-1.f;
        p.down=gate(t,.187f,.82f,duration-.27f,duration+.523f);
        p.yawn=gate(t,.07f,.48f,.8f,1.56f);
        p.nap=gate(t,1.02f,1.64f,duration-1.04f,duration-.313f);
        p.blink=max(p.nap,p.yawn);p.wag=.094f;p.tilt=-.131f*s;
        buddy.sit=gate(t,1.16f,2.131f,duration-.164f,duration+.667f);
        buddy.yaw=s*.64f;buddy.face=.138f*s;
        buddy.tilt=.201f*s*gate(t,1.14f,1.74f,duration-1.f,duration);
        buddy.lean=.74f*s*gate(t,2.08f,3.58f,duration-2.73f,duration-.96f);
        buddy.pitch=.279f*(.815f+.185f*cosf(t*1.5f));
        buddy.wag=.217f;buddy.smile=gate(t,1.47f,2.18f,6.8f,7.51f);
        buddy.blink=gate(fract(t/7.683f),.35f,.44f,.54f,.6f);
        buddy.blush=.76f*buddy.smile;
        if(pulse(t,3.34f))affection(other);
        if(t>duration+1.423f)done();
        return;
    }
    if(routine==Routine::Yawn){
        if(!meet(2.798f,.383f,1.99f))return;
        for(int i=0;i<2;i++){
            Plan& p=g[i];float s=i==left?1.f:-1.f;
            float u=t-(i==leader?0:1.79f);
            p.perch=gate(t,.07f,.77f,4.88f,5.51f);
            p.yawn=gate(u,.723f,1.363f,1.926f,2.618f);
            p.blink=p.yawn;p.ears=.075f-.247f*p.yawn;
            p.pitch=-.292f*p.yawn+.082f*gate(u,2.02f,2.24f,2.57f,2.89f);
            p.tilt=-.127f*s*p.yawn;
            p.face+=.591f*s*gate(u,-.87f,-.39f,.119f,.53f);
            p.paw=.69f*gate(u,1.15f,1.41f,2.07f,2.51f);
            p.smile=gate(u,2.48f,2.814f,3.706f,4.31f);
            p.blush=.671f*p.smile;p.wag=.21f;
        }
        if(t>5.88f)done();
        return;
    }
    if(routine==Routine::Butterfly){
        if(!meet(3.09f,.29f,2.57f))return;
        // One smooth flight with a visit, a landing, and a startled departure.
        const auto& d=dogs[leader];const auto& pal=dogs[other];
        float s=leader==left?1.f:-1.f;
        float landing=gate(t,2.869f,3.822f,4.66f,5.013f);
        float follow=gate(t,.38f,1.769f,1.96f,2.591f);
        float chase=gate(t,4.68f,5.874f,6.496f,7.464f);
        toy.mesh=12;toy.visible=true;toy.size=.962f*gate(t,0,.583f,6.862f,7.565f);
        float base=mix(d.x,pal.x,sat(.43f+.267f*sinf(2.28f*t)+.36f*follow+.343f*chase));
        toy.x=mix(base+.142f*sinf(t*8.126f),d.x+.31f*s,landing);
        toy.h=mix(1.977f+.39f*cosf(t*3.341f)+.107f*sinf(t*6.65f),1.45f*dogScale(leader),landing);
        toy.y=lane;toy.rotation=.22f*cosf(t*5.17f)+.24f*s*sinf(t*2.31f);
        toy.flaps=.173f+.588f*sq(cosf(t*(13.93f)))+.291f*landing;
        for(int i=0;i<2;i++){
            Plan& p=g[i];
            float delta=toy.x-dogs[i].x;
            float gaze=std::clamp(delta*.404f,-.739f,.739f);
            p.sit=gate(t,.08f,.83f,6.441f,7.293f);
            p.yaw*=.77f;p.face=gaze-p.yaw*.72f;
            p.sideLook=gaze;p.tilt=.17f*sinf(t*3.46f-.67f*i);
            p.pitch=std::clamp(-(toy.h-1.43f)*.414f,-.45f,.04f);
            p.ears=.833f;p.wag=.817f;p.shine=toy.size;
            p.surprise=gate(t,.07f,.33f,.59f,1.142f);
            if(i==leader){
                p.surprise=max(p.surprise,landing);p.worry=.366f*landing;
                p.squeeze=gate(t,4.533f,4.694f,4.981f,5.354f);
                p.shake=.31f*p.squeeze;
                p.pitch+=.392f*gate(t,4.674f,4.788f,4.93f,5.137f);
                p.smile=gate(t,5.083f,5.44f,6.883f,7.281f);
            }else{
                p.smile=gate(t,1.41f,1.738f,6.486f,6.98f);
                p.happy=gate(t,4.817f,5.126f,5.55f,5.952f);
                p.blush=.718f*p.happy;
            }
        }
        // A surprising tickle sometimes leaves the more sensitive dog wary.
        // Its friend can notice later. No follow-up routine is queued here.
        if(pulse(t,4.811f)&&random.f()<.268f*nature[leader].sensitive){
            auto& n=mind.dog[leader];
            n.anxiety+=random.f(23.f,46.f)*nature[leader].sensitive;
            n.bound();
        }
        if(t>7.613f)done();
        return;
    }
    if(routine==Routine::Flower||routine==Routine::HighFive){
        bool flower=routine==Routine::Flower;
        if(!meet(flower?2.52f:2.306f,.275f))return;
        float end=flower?6.94f:4.93f;
        float close=gate(t,1.22f,2.381f,3.09f,3.722f);
        for(int i=0;i<2;++i){
            auto& p=g[i];float s=i==left?1.f:-1.f;
            float u=t-(i==leader?0.f:.23f);
            p.perch=gate(u,.081f,.673f,end-1.18f,end-.493f);
            p.face=s*.263f*gate(u,.393f,.774f,end-2.01f,end-1.411f);
            p.lean=.203f*s*close;p.tilt=s*.122f*(1-close);
            p.ears=.701f;p.wag=.843f;p.smile=.859f;
            if(flower){
                bool give=i==leader;
                p.offer=s*(give?gate(t,.713f,1.414f,3.267f,4.086f):gate(t,1.911f,2.649f,5.08f,5.792f));
                p.reachOut=close;p.high=.167f;
                p.sideLook=s;p.pitch=.241f*sat(fabsf(p.offer));
                p.blush=gate(t,2.19f,2.781f,4.748f,5.84f);
                p.happy=gate(u,3.31f,3.765f,4.339f,4.863f);
                p.surprise=give?0:gate(t,1.01f,1.36f,1.97f,2.348f);
                p.wink=give?s*gate(t,.78f,1.14f,1.48f,1.89f):0;
                p.shine=give?0:gate(t,.88f,1.24f,2.86f,3.24f);
                if(pulse(u,3.428f))affection(i);
            }else{
                float pat=gate(t,1.08f,1.713f,1.924f,2.18f);
                float cheer=gate(t,2.064f,2.438f,2.732f,3.201f);
                p.offer=s*gate(u,.847f,1.411f,3.12f,3.619f);
                p.high=.36f+.61f*(pat+cheer);
                p.reachOut=pat+cheer;
                p.happy=gate(u,2.207f,2.5f,3.18f,3.54f);
                p.joy=.724f;p.glow=pat+cheer;p.blush=.61f*p.happy;
                if(i==leader&&pulse(t,1.687f))sounds.put(Fx::Pat,-1,anchor/w,.383f,1.23f,Sounds::Paws,.17f);
                if(pulse(t,2.373f))affection(i);
            }
        }
        if(flower){
            float s=leader==left?1.f:-1.f;
            float pick=step(2.16f,3.707f,t);
            float x=mix(dogs[leader].x+s*.947f,dogs[other].x-s*.947f,pick);
            toy.mesh=11;toy.visible=true;
            toy.size=.96f*gate(t,.931f,1.471f,4.845f,5.498f);
            toy.x=mix(x+.046f*sinf(t*4.316f),anchor,.71f*close);
            toy.y=lane;toy.h=.611f+.042f*cosf(t*3.62f)+.051f*close;
            toy.rotation=(.247f-.472f*pick)*s+.083f*sinf(t*3.21f);
        }
        if(t>end)done();
        return;
    }
    // Explicit preview command only. No automatic transition can select this.
    if(routine==Routine::Rise){
        if(!meet(2.937f,.221f))return;
        for(int i=0;i<2;i++){
            auto& p=g[i];
            float u=t-.487f*i;
            p.yaw=i?-.189f:.189f;p.face=-p.yaw*.62f;
            p.perch=gate(u,.09f,.826f,5.064f,5.784f);
            p.tuck=gate(u,1.12f,1.844f,4.408f,4.951f);
            p.rise=gate(u,1.681f,2.241f,4.076f,4.621f);
            p.openArms=gate(u,1.608f,2.134f,2.51f,3.074f);
            p.wrist=gate(u,2.612f,3.081f,3.534f,3.926f);
            p.surprise=gate(u,.987f,1.32f,1.537f,1.905f);
            p.smile=step(1.88f,2.274f,u);p.wag=.804f;
            p.pitch=.16f*(p.tuck-p.rise)-.047f*p.rise;
            p.tilt=(i?.168f:-.176f)*p.wrist;
            p.ears=.448f;p.wink=(i?1.f:-1.f)*gate(u,2.937f,3.117f,3.364f,3.796f);
            p.blush=p.wrist;p.blink=gate(u,4.23f,4.415f,4.541f,4.761f);
            p.joy=.38f;
            if(i==leader&&pulse(u,2.883f))sounds.bark(i,dogs[i].x/w,true,.591f);
        }
        if(t>6.74f)done();
    }
}
}

