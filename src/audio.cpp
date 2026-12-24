#include "audio.hpp"
#include <xaudio2.h>
#include <atomic>

namespace pups {
// XAudio2.9 is a Windows system component. Lazy loading keeps the pets usable
// on machines with no media components or disconnected playback devices.
struct Audio::Driver final : IXAudio2EngineCallback {
    HMODULE module=nullptr;
    ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* master=nullptr;
    IXAudio2SourceVoice* voices[voiceCount]{};
    std::atomic<bool> lost{false};
    bool registered=false,running=false;

    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT) override {lost.store(true);}
    bool open(){
        module=LoadLibraryExW(L"xaudio2_9.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!module)return false;
        auto proc=GetProcAddress(module,"XAudio2Create");
        decltype(&XAudio2Create) create=nullptr;
        static_assert(sizeof(create)==sizeof(proc));
        std::memcpy(&create,&proc,sizeof(create));
        if(!create||FAILED(create(engine.GetAddressOf(),0,XAUDIO2_DEFAULT_PROCESSOR)))return false;
        if(FAILED(engine->RegisterForCallbacks(this)))return false;
        registered=true;
        if(FAILED(engine->CreateMasteringVoice(&master,2)))return false;
        WAVEFORMATEX format{WAVE_FORMAT_PCM,1,sampleRate,2*sampleRate,2,16,0};
        for(auto& voice:voices){
            if(FAILED(engine->CreateSourceVoice(&voice,&format,0,1.6f)))return false;
        }
        running=true;
        return true;
    }
    bool start(float volume){
        if(lost.load()||FAILED(master->SetVolume(volume)))return false;
        if(!running&&FAILED(engine->StartEngine()))return false;
        running=true;
        return true;
    }
    bool submit(const Cue& e,const Sample& clip){
        for(auto* v:voices){
            XAUDIO2_VOICE_STATE state{};
            v->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(state.BuffersQueued)continue;
            XAUDIO2_BUFFER buffer{};
            buffer.Flags=XAUDIO2_END_OF_STREAM;
            buffer.AudioBytes=clip.count*2;
            buffer.pAudioData=reinterpret_cast<const BYTE*>(clip.data);
            float pan[]={e.left(),e.right()};
            return SUCCEEDED(v->SetOutputMatrix(master,1,2,pan))&&
                   SUCCEEDED(v->SetFrequencyRatio(e.pitch))&&
                   SUCCEEDED(v->SubmitSourceBuffer(&buffer))&&SUCCEEDED(v->Start());
        }
        // Never queue stale footsteps behind a bark on a busy system.
        return true;
    }
    void idle(){
        if(!running)return;
        engine->StopEngine();running=false;
    }
    ~Driver(){
        if(engine){
            if(registered)engine->UnregisterForCallbacks(this);
            idle();
            for(auto* v:voices)if(v)v->DestroyVoice();
            if(master)master->DestroyVoice();
            engine.Reset();
        }
        if(module)FreeLibrary(module);
    }
};

Audio::Audio()=default;
Audio::~Audio()=default;
void Audio::silence(){
    // Releasing the voices also discards any partially played audio.
    driver.reset();
}
void Audio::play(const Sounds& events,int volume){
    if(volume<=0){silence();return;}
    auto now=GetTickCount64();
    if(driver&&driver->lost.load())silence();
    if(!events.count){
        if(driver&&now-last>1760)driver->idle();
        return;
    }
    if(!driver){
        if(now<retry)return;
        driver=std::make_unique<Driver>();
        if(!driver->open()){silence();retry=now+12000;return;}
    }
    if(!driver->start(soundLevel(volume))){silence();retry=now+2000;return;}
    last=now;
    for(int i=0;i<events.count;i++){
        const Cue& cue=events.cues[i];
        if(!driver->submit(cue,bank[cue.fx])){silence();retry=now+2000;return;}
    }
}
bool Audio::probe(){
    Driver d;
    if(!d.open())return false;
    // Verify concurrent voices, reuse and idle/resume. Both master and
    // source gains are zero, even if this check runs on a user's desktop.
    auto pass=[&](){
        Cue a{Fx::Pip,0,0,0,-.37f,1},b{Fx::Woof,1,0,0,.46f,.97f};
        if(!d.start(0)||!d.submit(a,bank[a.fx])||!d.submit(b,bank[b.fx]))
            throw std::runtime_error("XAudio2 submission failed");
        auto begin=GetTickCount64();
        bool advanced[2]{};
        do {
            Sleep(8);
            bool pending=false;
            for(int i=0;i<2;i++){
                XAUDIO2_VOICE_STATE state{};
                d.voices[i]->GetState(&state);
                advanced[i]|=state.SamplesPlayed>0;
                pending|=state.BuffersQueued!=0;
            }
            if(!pending&&advanced[0]&&advanced[1])return;
        }while(GetTickCount64()-begin<1800);
        throw std::runtime_error("XAudio2 processing timed out");
    };
    pass();d.idle();pass();
    return true;
}
}

