// Need integration uses simulation seconds. Menus, previews and framerate have
// no influence on the probability of a transition. Pause stops the clock.
namespace pups {
void World::live(float dt){
    auto& q=mind;
    q.intermission=max(0.f,q.intermission-dt);
    for(float& left:q.cooldown)left=max(0.f,left-dt);
    float dist=hypotf(dogs[0].x-dogs[1].x,dogs[0].y-dogs[1].y);
    float near=step(7.8f,2.45f,dist);
    bool care=routine==Routine::Care;
    bool sleeping=routine==Routine::Snooze||routine==Routine::Nap||care;
    bool share=routine==Routine::Feast||routine==Routine::Nuzzle||routine==Routine::Flower||
       routine==Routine::HighFive||routine==Routine::Yawn||care||hasPlace(routine);
    float pairJoy=near*(share&&stage==1?1.f:0.f);
    float strain=0;
    for(int i=0;i<2;i++){
        auto& n=q.dog[i];
        const auto& d=dogs[i];const auto& m=d.m;const auto& g=nature[i];
        q.repeatPet[i]=max(0.f,q.repeatPet[i]-dt*.86f);
        float asleep=m.asleep;
        float run=step(.53f,3.11f,m.speed);
        float moving=step(.12f,1.25f,m.speed);
        float lie=sat(m.down*.92f+m.perch*.6f+m.sit*.56f);
        float rest=lie*(1-moving);
        float taste=m.eat*m.meal;
        float eat=(1-m.sip)*taste;
        float drink=m.sip*taste;
        float game=(routine==Routine::Fetch||routine==Routine::Dash||routine==Routine::HighFive||
                     routine==Routine::Butterfly||routine==Routine::Trick||
                     (playing(MouseGame::Follow)&&moving>.25f)||(playing(MouseGame::Tug)&&i==leader&&hand.holding)||
                     (routine==Routine::Snow&&stage))?1.f:0.f;
        float sniff=m.sniff*(1-sat(m.meal+m.ball));
        float observed=game*(routine==Routine::Butterfly?2.31f:.48f);
        if(stage&&(routine==Routine::Garden||routine==Routine::Stars))observed+=1.63f;
        float wake=1-asleep;
        float big=max(n.hunger,n.thirst);
        float pent=step(70.f,98.f,max(n.exercise,n.explore));
        float out=step(66.f,96.f,big);
        float worn=step(61.f,93.f,n.fatigue);
        float space=step(4.5f,11.f,dist);
        float sweet=step(.0f,.68f,d.pet);
        float landing=d.impact*(routine==Routine::Carried?1.f:0.f);
        float solace=(routine==Routine::Quiet||routine==Routine::Rain)&&stage==1?1.f:0.f;
        float present=routine==Routine::Flower&&stage==1&&time>3.f&&i!=leader?1.f:0.f;
        float invitation=routine==Routine::Walk?1.f:0.f;
        float visiting=(routine==Routine::Greet||routine==Routine::Welcome)&&stage==1?1.f:0.f;
        float peaceful=near*(.24f*step(54.f,79.f,n.lonely)+.27f*asleep);
        float thrilled=m.joy*1.17f+game*.746f+pairJoy*.63f+.48f*invitation;
        float comfort=rest*.14f+asleep*.52f+pairJoy+sweet*2.2f+present*2.f+solace;
        // Hunger and thirst advance independently. Only active bites and laps
        // restore them, so picking a dog up mid-meal has a proportional effect.
        n.hunger+=dt*((.183f+.088f*run+.038f*game-.114f*asleep)*g.appetite-12.18f*eat);
        n.thirst+=dt*((.228f+.264f*run+.103f*game+.09f*eat-.15f*asleep)*g.drink-17.37f*drink);
        n.fatigue+=dt*((.139f+.193f*moving+.324f*run+.158f*game+.239f*m.dig)*g.tires-
                     rest*.128f-asleep*(sleeping?3.47f:d.catnap?2.59f:1.44f)-solace*.593f);
        float pace=(energy==0?.579f:energy==2?1.13f:.922f);
        float unmet=step(78.f,38.f,n.exercise);
        float spent=.57f*moving+2.65f*run+1.03f*game+1.817f*m.dig+1.38f*invitation
                      +.181f*sniff+.31f*m.stretch+.46f*m.belly;
        n.exercise+=dt*((.218f+.244f*rest+.199f*asleep)*g.run*pace*(.556f+.763f*unmet)-
                        spent*(.52f+.818f*step(10.f,67.f,n.exercise)));
        n.explore+=dt*((.267f+.039f*rest)*g.sniff*(.73f+.51f*step(73.f,31.f,n.explore))-
                       (2.46f*sniff+1.18f*invitation+observed+.79f*m.curiosity+
                       1.67f*m.dig+.33f*taste+.53f*step(65.f,90.f,n.explore)*moving)*(.39f+.71f*step(12.f,63.f,n.explore)));
        n.lonely+=dt*((.196f+.226f*space)*g.social*(.73f+.38f*step(73.f,29.f,n.lonely))-.091f*near-peaceful-
                       (1.91f*pairJoy+.89f*visiting+.636f*near*game+3.32f*sweet+1.24f*present+
                        .377f*invitation)*(.32f+.83f*step(9.f,57.f,n.lonely)));
        float needy=step(54.f,91.f,n.lonely);
        // Longer unmet needs change emotion. A rest, a sniff or contact
        // with the other dog should resolve the emotion without a click.
        float wound=step(1.f,24.f,n.grump);
        n.grump+=dt*(wake*g.sensitive*(.683f*out+.759f*worn+.418f*pent+.355f*needy+
                       (d.held?1.77f:0.f)+.084f)+.017f*(11.f-n.grump)
                      -wound*(.833f*comfort+.31f*sniff+.65f*taste+.464f*game+2.37f*solace+.21f*landing));
        n.anxiety+=dt*((space*.416f+.497f*needy+.25f*out+landing*17.f+
                      1.37f*m.surprise+(d.held?1.42f:0.f))*g.sensitive+.024f*(9.f*g.sensitive-n.anxiety)-
                      step(1.f,19.f,n.anxiety)*(.078f*near+.32f*sniff+
                       .71f*comfort+1.69f*solace+.312f*taste));
        n.joy+=dt*((.014f*(55.f-n.joy))+.87f*thrilled*g.play+1.63f*present+.81f*taste+
                    1.04f*sweet-.444f*out-.492f*worn-.568f*needy-.376f*pent-.17f*space);
        n.bound();
        strain+=step(36.f,81.f,max(n.anxiety,n.grump));
    }
    q.bond=std::clamp(q.bond+dt*(pairJoy*.41f-.088f*strain+.0048f*(62.f-q.bond)),0.f,100.f);
}
Idle World::idleFor(int i){
    auto& n=mind.dog[i];auto& d=dogs[i];const auto& t=nature[i];
    const float curious=step(24.f,72.f,n.explore);
    const float tired=step(24.f,75.f,n.fatigue);
    const float restless=step(24.f,74.f,n.exercise)*(1-.87f*tired);
    const float annoyed=step(18.f,63.f,n.grump);
    float quiet=energy==0?1.7f:energy==2?.75f:1.f;
    float interest=step(28.f,80.f,n.joy);
    constexpr int count=int(Idle::Peek)+1;
    float weights[count]={
        6.f+9.f*step(27.f,79.f,n.lonely),
        (6.f+19.f*curious)*t.sniff, 11.f*quiet+5.1f*tired, 4.5f+7.f*annoyed,
        5.2f+4.4f*restless, (3.7f+26.f*tired)*quiet,
        4.f+6.f*curious+7.f*step(12.f,52.f,n.anxiety), 4.f+4.f*annoyed,
        adorned(i)?0.f:6.f*interest, 1.74f+13.f*tired, 4.3f+4.6f*annoyed,
        (2.f+5.f*restless+2.f*curious)/quiet,2.38f+1.96f*curious,2.24f+4.26f*interest};
    weights[int(d.last)]=0;
    float total=0;for(float f:weights)total+=f;
    float draw=random.f(0,total);
    for(int k=0;k<count;k++)if((draw-=weights[k])<0)return Idle(k);
    return Idle::Watch;
}
// Let two otherwise independent activities influence each other. Only the
// source gesture can signal. An echo never recursively signals its partner.
void World::observe(Plan (&g)[2],float dt){
    float distance=hypotf(dogs[0].x-dogs[1].x,dogs[0].y-dogs[1].y);
    for(int i=0;i<2;++i){
        Dog& d=dogs[i];
        Dog& buddy=dogs[1-i];
        auto& p=g[i];
        const auto& n=mind.dog[i];
        const auto& b=buddy.m;
        bool curious=(buddy.idle==Idle::Dig&&b.dig>.42f)||(buddy.idle==Idle::Scent&&b.sniff>.67f);
        bool startled=(buddy.idle==Idle::Sneeze&&b.squeeze>.41f)||(buddy.idle==Idle::Shake&&b.shake>.53f);
        bool sleepy=buddy.idle==Idle::Yawn&&b.yawn>.52f;
        bool playful=(buddy.idle==Idle::Stretch&&b.bow>.66f)||(buddy.idle==Idle::Roll&&b.belly>.55f);
        if(!buddy.signaled&&buddy.wait>0&&(curious||startled||sleepy||playful)){
            buddy.signaled=true;
            float view=step(startled?12.f:8.5f,3.64f,distance);
            float urge=startled?.94f:curious?.26f+.006f*n.explore:sleepy?.35f+.008f*n.fatigue:.34f+.005f*n.joy;
            bool attentive=d.idle==Idle::Watch||d.idle==Idle::Sit||d.idle==Idle::Listen||
                d.idle==Idle::Scent||d.idle==Idle::Peek||d.m.speed>.25f;
            if(attentive&&d.response<=0&&d.pet<=0&&random.f()<urge*view*(.63f+.005f*mind.bond)){
                d.noticed=buddy.idle;
                d.response=2.28f+random.f(.12f,.39f);
                if(startled){
                    auto& feeling=mind.dog[i];
                    feeling.anxiety+=random.f(3.f,12.f)*nature[i].sensitive;
                    feeling.bound();
                }
            }
        }
        if(d.response<=0)continue;
        d.response=max(0.f,d.response-dt);
        float t=2.28f-d.response;
        float slack=1.f-sat(p.belly+p.dig+p.groom+p.scratch+p.down+p.shake+p.wave+d.pet);
        float attention=gate(t,0.f,.24f,1.13f,1.88f)*slack;
        float side=buddy.x>d.x?1.f:-1.f;
        bool surprised=d.noticed==Idle::Sneeze||d.noticed==Idle::Shake;
        p.speed*=1.f-attention;
        p.yaw=mix(p.yaw,side*.51f,attention);
        p.face=mix(p.face,side*.446f,attention);
        p.tilt=mix(p.tilt,-.213f*side,attention);
        p.ears=mix(p.ears,.92f,attention);
        p.sideLook=side*attention;
        if(surprised){
            p.surprise=max(p.surprise,gate(t,0,.142f,.29f,.68f)*slack);
            p.blink=max(p.blink,gate(t,.51f,.59f,.67f,.76f)*slack);
            p.smile=max(p.smile,gate(t,.81f,1.12f,1.43f,1.77f)*slack);
        }else if(d.noticed==Idle::Yawn){
            float catchYawn=gate(t,.59f,1.21f,1.56f,2.18f)*slack;
            p.yawn=max(p.yawn,catchYawn);p.blink=max(p.blink,catchYawn);
            p.pitch-=catchYawn*.184f;p.wag*=1-.6f*catchYawn;
        }else if(d.noticed==Idle::Dig||d.noticed==Idle::Scent){
            p.sniff=max(p.sniff,.74f*gate(t,.64f,1.18f,1.47f,2.1f)*slack*(1-p.perch));
            p.wag+=.28f*attention;
        }else{
            p.smile=max(p.smile,attention);
            p.wag+=.34f*attention;p.blush=max(p.blush,.46f*attention);
        }
    }
}
void World::emote(int i,Plan& p,float dt){
    auto& n=mind.dog[i];
    auto& d=dogs[i];
    const auto& f=dogs[1-i];
    float free=1-sat(p.nap+p.yawn+p.squeeze+p.eat+p.groom+d.pet);
    float sour=step(21.f,58.f,n.grump)*free;
    float nervous=step(17.f,52.f,n.anxiety)*free;
    float wistful=step(40.f,83.f,n.lonely)*free;
    float joyful=step(52.f,87.f,n.joy)*free;
    float tired=step(43.f,84.f,n.fatigue)*free;
    float hungry=step(50.f,88.f,max(n.hunger,n.thirst))*free;
    float child=(f.x>d.x)?1.f:-1.f;
    p.sulk=max(p.sulk,sour);p.worry=max(p.worry,max(nervous,wistful*.854f));
    p.wag*=1.f-.49f*max(max(sour,nervous),tired);
    p.ears-=.37f*max(sour,nervous);
    if(routine==Routine::Roam){
        p.wag+=.23f*joyful;p.smile=max(p.smile,.91f*joyful*(1-sour));
        p.shine=max(p.shine,joyful*.66f);
        p.dip+=.43f*tired*(1-p.sniff);
        p.pitch+=.137f*tired;p.tilt+=.06f*child*wistful;
        p.sideLook=child*max(nervous,wistful);
        if(f.pet>.04f){
            p.ears+=.39f;p.worry=max(p.worry,.43f*free);
            p.sideLook=child;p.tilt=.21f*child;
        }
        float phase=fract(now*.193f+.436f*i);
        p.lick=max(p.lick,hungry*gate(phase,.11f,.143f,.184f,.246f));
        p.smile*=1.f-.62f*max(tired,p.worry);
    }
    p.smile*=1-.89f*max(p.sulk,p.worry);
    p.wag=sat(p.wag);
    p.happy=max(p.happy,joyful*.21f*p.joy);
    if(mind.repeatPet[i]>4.3f&&d.pet>0){
        p.sulk=step(4.f,7.f,mind.repeatPet[i]);p.smile*=1-p.sulk;
        p.ears-=p.sulk*.85f;
    }
    (void)dt;
}
}

