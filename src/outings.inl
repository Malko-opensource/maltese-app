// These scenes start only after the dogs have walked into place. All events
// use simulation time, including the response draw, sound and prop contacts.
namespace pups {
void World::outing(Plan (&g)[2],float dt){
    const auto& set=outings[placeIndex(routine)];
    const float t=time;
    pair(g,set.gap,set.angle,stage?0.f:2.43f);
    if(!stage){
        if(arrived(.105f))next();
        else if(t>max(9.f,w*.35f+5.f))play(Routine::Roam,-1,false);
        return;
    }
    auto crossed=[&](float beat){return t>=beat&&t-dt<beat;};
    auto ring=[&](float at,Fx sound,float gain,float pitch=1.f){
        if(crossed(at))sounds.put(sound,-1,anchor/w,gain,pitch,Sounds::Toy,.115f);
    };
    int other=1-leader;
    // Decide whether the listener joins in when it notices the first cue.
    if(crossed(1.23f)){
        const Needs& n=mind.dog[other];
        float join=.12f+.003f*mind.bond+.0044f*n.joy-.0048f*n.grump;
        if(routine==Routine::Train)join+=.005f*n.fatigue-.11f;
        else join+=.0021f*n.explore-.0037f*n.fatigue;
        echo=random.f()<std::clamp(join,.13f,.91f);
    }
    const float settle=gate(t,.09f,.91f,duration-1.19f,duration-.38f);
    for(int i=0;i<2;i++){
        auto& p=g[i];
        bool first=i==leader;
        float s=i==left?1.f:-1.f;
        float u=t-(first?0.f:.287f);
        float sit=gate(u,.07f,.76f,duration-1.39f,duration-.61f);
        p.perch=sit;p.face=-.28f*p.yaw;p.ears=.54f;
        p.wag=.51f+.18f*sinf(1.74f*u);
        if(routine==Routine::Garden){
            // Follow a petal as it settles on one nose. The observer may
            // sneeze in sympathy, or reach over to brush the petal away.
            float notice=gate(t,.31f,1.32f,2.53f,3.08f);
            float breath=gate(t,2.54f,3.17f,3.23f,3.49f);
            float response=gate(t,3.55f,3.81f,4.09f,4.38f);
            float tickle=first?t:t-1.625f;
            float sneeze=first||echo?gate(tickle,3.245f,3.385f,3.68f,4.013f):0;
            if(first){
                p.perch=0;
                p.sniff=gate(t,.06f,.528f,.937f,1.56f)*(.76f+.118f*cosf(t*12));
                p.yaw=.537f*s;
                p.sit=gate(t,4.21f,5.076f,6.67f,7.246f);
                p.bow=.47f*sneeze;
            }
            p.pitch=-.32f*notice+.39f*sneeze-(first?.19f*breath:.11f*response);
            p.face+=s*(first?.15f*notice:.38f*gate(t,1.01f,2.24f,4.85f,5.61f));
            p.sideLook=s*(first?.25f:1.f)*notice;
            p.tilt=.226f*s*(first?-notice:notice-response);
            p.shine=notice;p.squeeze=sneeze;p.shake=.41f*sneeze;
            p.worry=first?breath:0;
            p.surprise=first?gate(t,2.24f,2.48f,2.794f,3.12f):response;
            p.lean=s*(first?-.493f*breath+.514f*sneeze:-.611f*response);
            if(!first&&!echo){
                p.offer=s*gate(t,4.04f,4.64f,5.08f,5.53f);
                p.reachOut=fabsf(p.offer);p.high=.86f;
            }
            p.happy=gate(u,5.67f,6.076f,6.586f,7.01f);
            p.smile=gate(u,first?4.09f:5.53f,5.95f,6.9f,7.21f);
            p.blush=.91f*p.happy;p.wag+=.34f*p.happy;
            if(first&&crossed(2.48f))sounds.breath(i?Fx::Snuffle:Fx::Whiff,i,dogs[i].x/w,.26f);
        }else if(routine==Routine::Rain){
            float wet=gate(u,.418f,.77f,1.49f,2.21f);
            float close=gate(u,2.29f,3.521f,5.14f,6.17f);
            float shake=gate(u,first?6.49f:5.73f,first?6.75f:6.02f,first?7.22f:6.44f,first?7.64f:6.89f);
            p.surprise=wet;p.ears=.731f-.76f*wet;
            p.pitch=-.212f*wet-.174f*gate(u,1.65f,2.01f,2.49f,2.94f);
            p.tilt=s*(-.26f*wet+.124f*close);
            p.lean=s*(.74f*close+.165f*wet);
            p.dip=.143f*wet;
            p.offer=s*(first?gate(t,1.11f,1.77f,6.32f,7.05f):0.f);
            p.high=.56f;p.reachOut=fabsf(p.offer);
            p.face+=s*.252f*close;
            p.worry=(1-umbrella(t))*wet;
            p.smile=close;p.blush=.9f*close;
            p.happy=gate(u,3.68f,4.02f,4.84f,5.43f);
            p.shake=(first||echo)?.918f*shake:0.f;
            p.blink=max(.91f*shake,gate(u,.65f,.71f,.83f,.94f));
            if(!first&&!echo)p.paw=shake;
            p.wink=s*gate(u,7.45f,7.6f,7.81f,8.06f);
            if(crossed(first?3.84f:4.28f))affection(i);
        }else if(routine==Routine::Snow){
            float reach=first?max(gate(t,1.18f,1.707f,2.072f,2.47f),gate(t,4.04f,4.497f,5.12f,5.58f)):
                               gate(t,2.58f,3.02f,3.694f,4.01f);
            float tap=first?max(gate(t,1.65f,1.902f,1.961f,2.28f),gate(t,4.63f,4.99f,5.065f,5.43f)):
                             gate(t,3.214f,3.546f,3.625f,3.928f);
            float pop=gate(u,5.66f,5.872f,6.16f,6.54f);
            p.perch=0;
            p.yaw=s*.373f;
            p.bow=(.31f*reach+.478f*tap)+.53f*gate(t,.196f,.69f,1.19f,1.53f);
            p.beckon=s*.843f*gate(reach,.1f,.78f,1.03f,1.14f)*(1-.723f*tap);
            p.sit=gate(u,5.17f,5.84f,7.91f,8.43f);
            p.lean=s*(.574f*tap-.668f*pop);
            p.tilt=s*.15f*snowPass(t)*(first?1:-1);
            p.face=-s*.139f*settle;p.pitch=.12f*settle-.323f*pop;
            p.surprise=pop;p.shine=pop;
            p.happy=gate(u,6.53f,6.87f,7.56f,8.02f);
            p.glow=.81f*p.happy;p.wag=.76f+.206f*p.happy;
            p.smile=gate(t,.66f,1.08f,7.85f,8.69f)*(1-pop);
            if(echo&&!first)p.beckon+=s*.784f*gate(u,6.52f,6.94f,7.58f,8.07f);
        }else if(routine==Routine::Cinema){
            float watch=gate(u,.52f,1.09f,2.515f,2.88f);
            float gasp=gate(u,2.551f,2.718f,2.998f,3.32f);
            float bite=catchCorn[first?0:1];
            float expect=gate(t,bite-.932f,bite-.691f,bite+.005f,bite+.161f);
            float munch=gate(t,bite-.076f,bite+.064f,bite+.28f,bite+.57f);
            p.sideLook=s*(.48f*watch+expect);
            p.pitch=-.21f*watch-.225f*gasp-.241f*expect+.157f*munch;
            float glance=gate(t,first?4.23f:3.29f,first?4.64f:3.71f,first?6.15f:4.28f,first?6.78f:4.79f);
            p.sideLook+=s*glance;p.face+=.358f*s*glance;
            p.lean=s*(-.78f*gasp+.56f*expect);
            p.tilt=s*(.177f*watch-.21f*gasp-.11f*expect);
            p.face+=.364f*s*expect;
            p.shine=watch;p.worry=.592f*gate(t,1.51f,2.f,2.49f,2.72f);
            p.surprise=max(gasp,expect);
            p.chew=munch*(.53f+.47f*cosf(26.f*(t-bite)));
            p.lick=gate(t,bite+.22f,bite+.357f,bite+.44f,bite+.72f);
            p.happy=max(.75f*munch,gate(u,6.61f,6.89f,7.31f,7.75f));
            p.smile=max(p.happy,munch);p.blush=p.happy;
            p.wag=.315f+.591f*p.smile;
            p.offer=s*gate(t,bite-1.416f,bite-1.089f,bite-.862f,bite-.563f);
            p.high=.82f;
            if(first&&echo)p.offer+=s*gate(t,4.65f,5.037f,5.261f,5.66f);
            if(first&&!echo)p.wink=-s*gate(t,4.642f,4.839f,5.02f,5.28f);
            p.reachOut=fabsf(p.offer);
            if(crossed(bite+.042f))sounds.put(i?Fx::Crunch:Fx::Nibble,i,dogs[i].x/w,.201f,i?.979f:1.08f,Sounds::Food,.33f);
        }else if(routine==Routine::Stars){
            float gaze=gate(u,.64f,1.28f,3.81f,4.417f);
            float trail=shootStar(t-(first?.02f:.211f));
            float wish=gate(u,3.961f,4.49f,5.88f,6.614f);
            float glow=gate(u,6.161f,6.693f,7.71f,8.55f);
            p.perch=0;
            p.sit=gate(u,.153f,.794f,3.76f,4.45f);
            p.down=gate(u,4.263f,5.051f,8.06f,8.878f);
            p.yaw=.135f*s;
            p.face+=gaze*(.54f-1.06f*trail);
            p.pitch=-.437f*gaze-.28f*glow+.215f*wish;
            p.sideLook=gaze*(1.f-2.f*trail);
            p.tilt=(.127f-.22f*trail)*gaze+.142f*s*glow;
            p.surprise=gate(u,1.056f,1.441f,2.263f,2.66f);
            p.lean=.71f*s*gate(u,3.91f,5.16f,7.99f,8.68f);
            p.ears=.662f*gaze-.11f*wish;
            p.stretch=.32f*wish;
            p.blink=wish;p.happy=wish*.81f;
            p.blush=wish+.67f*glow;p.smile=max(glow,wish);
            p.shine=max(gaze,glow);p.glow=.673f*glow;p.wag=.181f+.54f*glow;
            if(echo&&crossed(first?6.794f:7.02f))affection(i);
        }else if(routine==Routine::Train){
            float sway=railSwing(t-(first?.041f:.141f));
            float nod=first?gate(u,1.456f,2.044f,2.199f,2.67f):gate(u,2.24f,2.72f,2.96f,3.54f);
            float nap=gate(u,first?2.674f:3.231f,first?3.79f:4.271f,5.998f,6.354f);
            float wake=gate(u,6.074f,6.263f,6.721f,7.273f);
            float sleepy=first||echo?1.f:.21f;
            float rest=nap*sleepy;
            p.sway=sway*settle;
            p.lean=s*(first?1.124f:.768f)*nap-.316f*sway;
            p.tilt=s*.173f*nap-.151f*s*wake;
            p.dip=.672f*nod*sleepy+.469f*rest;p.nap=.89f*rest;
            p.ears=.31f-.46f*rest+.61f*wake;
            p.blink=max(nod*sleepy,rest);
            p.pitch=-.177f*wake;
            p.face+=s*.428f*(first?0:nap*(1-rest));
            p.surprise=wake;p.worry=.512f*wake;
            p.smile=gate(u,7.19f,7.55f,8.139f,8.64f);
            p.blush=.892f*p.smile;p.wag=.172f+.714f*wake;
            if(!first&&!echo){p.smile=max(p.smile,nap);p.blush=max(p.blush,nap);}
            if(!first)p.wink=s*gate(u,7.42f,7.612f,7.91f,8.177f);
        }
    }
    switch(routine){
    case Routine::Garden:ring(3.531f,Fx::Swish,.198f,1.18f);break;
    case Routine::Rain:
        ring(.408f,Fx::Drizzle,.231f,1.034f);
        ring(1.564f,Fx::Shower,.177f);
        ring(2.795f,Fx::Drizzle,.241f,.969f);
        ring(4.052f,Fx::Shower,.209f,1.017f);
        ring(5.31f,Fx::Drizzle,.149f,1.099f);
        ring(.96f,Fx::Dew,.155f,1.12f);
        ring(1.878f,Fx::Puff,.247f);ring(5.05f,Fx::Drop,.178f,.92f);
        ring(6.69f,Fx::Swish,.157f,1.22f);break;
    case Routine::Snow:
        for(float when:{1.906f,3.54f,5.021f})ring(when-.037f,Fx::Powder,.317f,when<2?1.12f:.934f);
        ring(5.831f,Fx::Plip,.311f,1.17f);break;
    case Routine::Cinema:
        ring(2.691f,Fx::Puff,.227f,.874f);
        for(float bite:catchCorn)ring(bite-1.038f,Fx::Kernel,.365f,bite<4?1.14f:.991f);
        break;
    case Routine::Stars:
        ring(1.624f,Fx::Drift,.16f,1.018f);ring(5.986f,Fx::Dew,.174f,1.137f);break;
    case Routine::Train:
        ring(.451f,Fx::Rail,.137f,1.032f);
        ring(1.677f,Fx::Carriage,.164f,1.057f);
        ring(2.894f,Fx::Rail,.143f,.991f);
        ring(4.148f,Fx::Carriage,.129f,.922f);
        ring(5.75f,Fx::Dew,.23f);ring(6.047f,Fx::Dew,.205f,1.265f);break;
    default:break;
    }
    if(t>=duration)play(Routine::Roam,-1,false);
}
}
