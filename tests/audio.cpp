#include "../src/audio.hpp"
#include "../src/life.hpp"
#include <cstdio>

using namespace pups;
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void validate(){
    Bank b;
    float peak=0;
    for(const auto& clip:b.samples){
        float highest=0;
        require(clip.count>=.136f*sampleRate&&clip.count<sampleRate*1.4f,"Unexpected sample length");
        for(uint32_t i=0;i<clip.count;i++)highest=max(highest,fabsf(clip.value(float(i))));
        peak=max(peak,highest);
        require(clip.data[0]==0&&clip.data[clip.count-1]==0&&highest>.1f&&highest<.79f,"Untrimmed or clipped effect");
    }
    Bytes first=resource(sampleIds[0]);first.size--;
    bool rejected=false;
    try{Sample::read(first);}catch(...){rejected=true;}
    require(rejected,"Truncated sample accepted");
    printf("%zu mono effects at %d Hz, highest sample %.3f\n",b.samples.size(),sampleRate,peak);
    Sounds s;
    s.begin();s.advance(.006f);
    s.bark(0,.06f,true);
    s.bark(1,.6f,false);
    require(s.count==1&&s.cues[0].left()>s.cues[0].right(),"Left pan or voice limit");
    s.begin();s.advance(1.f);
    s.bark(1,.82f,false);
    require(s.count==1&&s.cues[0].left()<s.cues[0].right(),"Right pan");
    s.begin();require(!s.count,"Cue not consumed");
    require(!soundLevel(0)&&soundLevel(1)<soundLevel(2)&&soundLevel(2)<soundLevel(3),"Incorrect mixer steps");
}
bool dogVoice(Fx fx,int i){
    if(i==0)return fx==Fx::Pip||fx==Fx::Chirp||fx==Fx::Yip||fx==Fx::Peep||fx==Fx::Call||fx==Fx::Yap;
    return fx==Fx::Ruff||fx==Fx::Boof||fx==Fx::Woof||fx==Fx::Arf||fx==Fx::Wuff;
}
bool movement(Fx fx){
    return fx==Fx::Pad||fx==Fx::Step||fx==Fx::Patter||fx==Fx::Tap||
        fx==Fx::Tick||fx==Fx::Tread||fx==Fx::Toe||fx==Fx::Skip||
        fx==Fx::Plip||fx==Fx::Drop||fx==Fx::Dew;
}
void contacts(){
    Bank bank;
    for(int index=0;index<int(Fx::Count);++index){
        Fx fx=Fx(index);
        if(!movement(fx)&&fx!=Fx::Pat&&fx!=Fx::Puff)continue;
        auto& c=bank[fx];
        unsigned onset=0;
        while(onset<c.count&&std::abs(int(c.data[onset]))<1100)++onset;
        require(onset<sampleRate*.024f,"Padded attack on ground contact");
    }
    for(bool natural:{false,true}){
        for(float speed:{1.05f,2.74f}){
            Motion m;m.stepWeight=1;m.speed=speed;
            Sounds s;s.natural=natural;
            int notes=0,contacts=0;
            for(int tick=0;tick<120;++tick){
                s.begin();s.advance(1/120.f);
                m.stride=(tick+.124f)/120;
                for(int foot=0;foot<4;++foot)if(pawStep(m,foot).phase<1/120.f){
                    ++contacts;s.foot(0,foot,.31f,speed,1);
                }
                notes+=s.count;
                if(s.count)require(s.cues[0].actor==0&&s.cues[0].left()>s.cues[0].right(),"Step placement");
            }
            require(contacts==4&&notes==(speed<1.3f?4:2),"Walk and diagonal trot cadence");
        }
        Sounds s;s.natural=natural;s.begin();s.advance(1/120.f);
        s.foot(0,0,.29f,1.36f,1);s.foot(1,1,.71f,1.36f,1);
        require(s.count==2&&s.cues[0].pan<0&&s.cues[1].pan>0,"A paw muted the other dog");
        World w(43714);w.place(15,7,true);
        w.dogs[0].x=2.545f;w.dogs[1].x=6.455f;
        w.play(Routine::Walk,0);w.sounds.natural=natural;
        int audible[2]{},hind=0,styles=0;
        for(int t=0;t<120*5;t++){
            bool raised[2][4]{};
            for(int i:{0,1})for(int j=0;j<4;++j)raised[i][j]=w.dogs[i].contact[j].lifted;
            w.tick(1/120.f);
            for(int k=0;k<w.sounds.count;k++){
                auto e=w.sounds.cues[k];if(!movement(e.fx))continue;
                require(e.actor==0||e.actor==1,"Ownerless footstep");
                auto& d=w.dogs[e.actor];bool hit=false;
                for(int j=0;j<4;++j)if(raised[e.actor][j]&&d.contact[j].planted){
                    hit=true;hind+=j>=2;
                }
                require(hit&&d.height==0&&!d.held&&d.hop<0&&d.m.speed>.2f,"False floor sound");
                audible[e.actor]++;
                bool drop=e.fx==Fx::Plip||e.fx==Fx::Drop||e.fx==Fx::Dew;
                bool nail=e.fx==Fx::Tick||e.fx==Fx::Tread||e.fx==Fx::Toe||e.fx==Fx::Skip;
                require(!(natural?drop:nail),"Crossed sound styles");
                styles+=natural?nail:drop;
            }
        }
        require(audible[0]>3&&audible[1]>3&&hind>2&&styles>2,"Missing quiet steps");
        w.carry(0,5,3);
        for(int tick=0;tick<100;++tick){
            w.tick(1/30.f);
            for(int k=0;k<w.sounds.count;k++){
                auto& c=w.sounds.cues[k];require(c.actor!=0||!movement(c.fx),"Carried dog kept walking");
            }
        }
        w.putDown();
        int impact=0;
        for(int tick=0;tick<30;++tick){
            w.tick(1/30.f);
            for(int k=0;k<w.sounds.count;k++)if(w.sounds.cues[k].fx==Fx::Puff)impact++;
        }
        require(impact==1,"Incorrect landing count");
    }
    puts("Ground contact, 4/2 beats, both actors and lift/drop OK");
}
void scenes(){
    for(bool natural:{false,true}){
        for(int test=0;test<4;++test){
            World w(43714);w.place(15,7,true);
            float gap=test==0?2.60f:test==1?3.82f:3.41f;
            for(int i:{0,1}){
                w.dogs[i].x=4.5f+(i-.5f)*gap;w.dogs[i].y=w.floor-.12f;
            }
            w.play(test==0?Routine::Snooze:test==1?Routine::Dash:Routine::Trick,0);
            w.sounds.natural=natural;
            if(test==0)w.duration=12;
            if(test>=2)w.mark=test==2?2.f:0.f;
            int calls=0,pants=0,dips=0,lifts=0,swish=0;
            float tongueMax=0;
            for(int n=0;n<(test==0?314:test==1?331:136);++n){
                w.tick(1/30.f);auto& s=w.sounds;
                for(auto& d:w.dogs)tongueMax=max(tongueMax,d.m.pant);
                if(test==0&&w.dogs[0].m.asleep>.93f&&w.dogs[1].m.asleep>.93f)
                    require(s.count==0,"Interrupted nap");
                for(int j=0;j<s.count;j++){
                    auto& e=s.cues[j];
                    if(dogVoice(e.fx,0)||dogVoice(e.fx,1)){
                        require(e.actor>=0&&dogVoice(e.fx,e.actor)&&w.dogs[e.actor].m.voice>.1f,"Cheer did not match mouth");
                        calls++;
                    }
                    if(e.fx==Fx::Pant||e.fx==Fx::Hah){
                        auto& d=w.dogs[e.actor];
                        require(d.m.speed<=.2f&&d.m.ball<.02f&&d.m.eat<.02f,"Invalid pant");pants++;
                    }
                    dips+=e.fx==Fx::Drift;lifts+=e.fx==Fx::Lift;swish+=e.fx==Fx::Swish;
                }
            }
            if(test==0)require(natural?dips+lifts==0:dips==1&&lifts==1,"Head nod accent");
            if(test==1)require(pants==1&&tongueMax>.36f,"Missing post-run breath");
            if(test==2)require(calls>0&&calls<4,"Unbalanced hop vocals");
            if(test==3)require(swish==(natural?0:1),"Roll accent");
        }
    }
    puts("Nod, deep sleep, playful yip, roll and post-run pant OK");
}
void exercise(bool natural){
    Bank bank;
    unsigned activeMax=0;
    int counts[int(Fx::Count)]{},voice[2]{},events=0,maxFrame=0;
    double seconds=0;
    for(int mode=0;mode<3;mode++){
        World a(54361+123*mode);a.energy=mode;a.worn[0][1]=3;a.worn[1][1]=2;
        a.place(23.6f,14.f,true);
        a.sounds.natural=natural;
        World b=a;b.sounds.natural=!natural;b.sounds.dice.seed=9007;b.sounds.footDice.seed=4017;
        float busy[voiceCount]{};
        for(int tick=0;tick<30*900;tick++){
            a.tick(1/30.f);b.tick(1/30.f);
            const auto& h=a.sounds;
            for(float& remaining:busy)remaining=max(0.f,remaining-1.f/30);
            require(a.routine==b.routine&&a.random.seed==b.random.seed&&a.stage==b.stage&&
                    a.dogs[0].x==b.dogs[0].x&&a.dogs[1].m.bow==b.dogs[1].m.bow&&
                    a.mind.dog[1].values()==b.mind.dog[1].values(),"Audio affected decisions");
            maxFrame=max(maxFrame,h.count);
            for(int k=0;k<h.count;k++){
                const auto& e=h.cues[k];events++;counts[int(e.fx)]++;
                require(e.at>0&&e.at<=1/30.f+.00001f&&e.gain>0&&e.gain<=1&&
                        fabsf(e.pan)<=.631f&&e.pitch>=.74f&&e.pitch<=1.43f,"Invalid cue");
                unsigned slot=0;
                while(slot<voiceCount&&busy[slot]>0)++slot;
                require(slot<voiceCount,"Dropped cue in realtime voice pool");
                busy[slot]=bank[e.fx].count/(e.pitch*sampleRate)+.012f;
                activeMax=max(activeMax,slot+1);
                if(dogVoice(e.fx,0)||dogVoice(e.fx,1)){
                    require(e.actor>=0&&a.dogs[e.actor].m.voice>.1f,"Unsynchronized voice");
                    require(dogVoice(e.fx,e.actor),"Wrong dog");
                    bool original=e.fx==Fx::Call||e.fx==Fx::Yap||e.fx==Fx::Arf||e.fx==Fx::Wuff;
                    require(original==natural,"Incorrect voice style");
                    voice[e.actor]++;
                }
                if(e.fx==Fx::Bounce||e.fx==Fx::Ball)
                    require(a.toy.visible&&a.toy.h<.46f,"Ball sound off the floor");
            }
            seconds+=1/30.;
        }
    }
    printf("%s, up to %u concurrent voices, 45 min: %d events, %d/%d barks, max cues per frame %d, %.3f events/s\n",
           natural?"Natural":"Soft",activeMax,events,voice[0],voice[1],maxFrame,events/seconds);
    printf("Counts");for(auto n:counts)printf(" %d",n);puts("");
    require(voice[0]>8&&voice[1]>8&&maxFrame<=5&&events/seconds<1.6,"Unbalanced cue rates");
    require(counts[int(Fx::Ball)]&&counts[int(Fx::Sip)]&&counts[int(Fx::Bite)]&&counts[int(Fx::Sigh)]&&
            counts[int(natural?Fx::Snuffle:Fx::Sniff)]&&counts[int(Fx::Pad)]&&counts[int(Fx::Sneeze)],"Missing foley");
    require(counts[int(Fx::Whiff)]&&counts[int(Fx::Snuffle)]&&counts[int(Fx::Lick)]&&
            counts[int(Fx::Brush)]&&(!natural||counts[int(Fx::Snuff)]),"Missing nose, groom or scratch");
    World w;
    w.sounds.natural=natural;w.play(Routine::Roam);w.tap(0);
    int touch=0;
    for(int j=0;j<30;j++){
        if(j==10||j==19)w.tap(0);
        w.tick(.033f);
        for(int k=0;k<w.sounds.count;k++){
            auto fx=w.sounds.cues[k].fx;
            touch+=dogVoice(fx,0);
        }
    }
    require(touch==1,"Repeated touch should not overlap voices");
    w.tick(0);
    require(w.sounds.count==0,"Stale cues when paused");
}
}
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        validate();contacts();scenes();exercise(false);exercise(true);
        Audio mixer;
        puts(mixer.probe()?"XAudio2: zero-gain simultaneous playback, reuse and resume OK":"XAudio2: device unavailable, silent fallback OK");
        mixer.silence();
    }catch(const std::exception& e){fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
    CoUninitialize();
}

