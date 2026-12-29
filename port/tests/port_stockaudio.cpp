// Device-free PCM, mixer and event checks. See check_stockaudio.py.
#include "../src/moho/WaveVoice.h"
#include "../src/moho/EventMixer.h"
#include "../src/moho/SoundManager.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
using namespace Moho::audio;
void Check(bool pass,const char* why) {
    if (!pass) throw std::runtime_error(why);
}

void Voices(const char* path) {
    AudioBank bank;
    Check(bank.Open(path) && bank.Samples().size()==3,"voice fixture");
    WaveVoice mono,stereo,other;
    std::array<float,44> data{};
    Check(!mono.Start(bank,3,false) && !mono.Playing() && !mono.Rate(1) &&
          !mono.Mix(data.data(),1,1,1),"empty voice");
    Check(mono.Start(bank,0,true),"mono start");
    Check(!mono.Rate(0) && !mono.Rate(-1) && !mono.Rate(std::numeric_limits<double>::infinity()) &&
          !mono.Rate(std::numeric_limits<double>::quiet_NaN()),"reject invalid rates");
    Check(mono.Mix(data.data(),1,.5f,1)==1 && mono.Mix(data.data()+2,13,.5f,1)==13 &&
          mono.Frame()==1 && mono.Playing(),"fractional mono");
    // Frames 1..3 loop. The half sample after frame 3 interpolates to frame 1.
    constexpr float loop[]={0,1,2,3,4,5,6,4,2,3,4,5,6,4};
    for (unsigned i=0;i<std::size(loop);++i)
        Check(data[i*2]==loop[i]/32 && data[i*2+1]==loop[i]/16,"loop boundary");
    mono.ExitLoop();
    Check(mono.Rate(2) && mono.Mix(data.data()+28,7,1,1)==5 && !mono.Playing() &&
          !mono.Failed() && mono.Frame()==6 && data[36]==10.f/16 && data[38]==0,"play tail");
    Check(mono.Start(bank,0,true) && mono.Rate(64) && mono.Mix(data.data(),1,1,1)==1 &&
          mono.Frame()==2,"multiple wraps");
    mono.Stop();
    Check(!mono.Mix(data.data(),1,1,1) && !mono.Failed(),"stopped voice");
    Check(stereo.Start(bank,1,false) && other.Start(bank,1,false),"independent cursors");
    unsigned total=0;
    bool odd=false;
    while (stereo.Playing()) {
        std::array<float,1030> block;
        block.fill(.25f);
        const unsigned n=odd?17:514;
        odd=!odd;
        unsigned count=stereo.Mix(block.data(),n,1,.5f);
        Check(count==std::min(n,8203u-total) && block[count*2]==.25f &&
              block[count*2+1]==.25f,"stereo block guard");
        for (unsigned i=0;i<count;++i) {
            int source=int(i+total);
            Check(block[i*2]==.25f+(source-4096)/32768.f &&
                  block[i*2+1]==.25f+(16384-source)/65536.f,"interleaved stream");
        }
        total+=count;
        std::array<float,2> pair{};
        auto frame=other.Frame();
        Check(other.Mix(pair.data(),1,1,1)==1 && pair[0]==(int(frame)-4096)/32768.f,
              "shared bank cursor");
    }
    Check(total==8203 && !stereo.Failed(),"end of wave");
    WaveVoice a,b;
    Check(a.Start(bank,2,false) && b.Start(bank,2,false),"44100 start");
    constexpr unsigned duration=(10003u*48000u+44099u)/44100u;
    std::vector<float> left(2*duration),right(2*duration);
    Check(a.Mix(left.data(),duration,.8f,.3f)==duration && !a.Playing(),"unpitched length");
    unsigned x=0;
    while (x<duration) {
        auto count=std::min(1+(x%511u),duration-x);
        Check(b.Mix(right.data()+x*2,count,.8f,.3f)==count,"uneven reads");
        x+=count;
    }
    Check(!b.Playing() && !b.Failed() && left==right,"callback segmentation");
    Check(a.Start(bank,2,false) && a.Mix(left.data(),4351,0,0)==4351,"silent advance");
    std::array<float,44> tail{};
    Check(a.Mix(tail.data(),22,.8f,.3f)==22 &&
          std::equal(tail.begin(),tail.end(),left.begin()+8702),"resume fractional phase");
    Check(a.Mix(right.data(),duration,0,0)==duration-4373 && !a.Playing(),"silent completion");
    std::printf("PCM mono wrap, stereo 8203, rational 44100 Hz %u frames passed\n",duration);
}

// Native event tests use the supplied projects and plain bank directories.
// Compare the whole VO event with its bank, including gain and the final frame.
void Events(const char* projectDir,const char* bankDir) {
    using namespace Moho;
    EventMixer mixer;
    auto& manager=SoundManager::Get();
    Check(!manager.system && !mixer.Connect(),"unopened mixer");
    if (!mixer.Open(projectDir,bankDir,true)) throw std::runtime_error(mixer.Error());
    auto totals=mixer.Stats();
    Check(totals.events==2730 && totals.references==2528 && totals.projects==2 &&
          totals.waves==2101 && totals.banks==9,"event to wave references");
    Check(!mixer.Open(projectDir,"missing-banks",false) && mixer.Stats().events==2730,
          "failed bank load retained catalog");
    Check(mixer.Connect() && manager.system==&mixer && manager.banksLoaded,"connect mixer");
    Check(!mixer.Open(projectDir,bankDir,false),"connected catalog change");
    manager.chanceRandom=[] { return 0; };
    Check(mixer.CategoryCount()>30 && !mixer.GetCategory(-1) &&
          !mixer.GetCategory(mixer.CategoryCount()) &&
          mixer.FindCategory("SoundFX/ducking")==mixer.FindCategory("SoundFX/DUCKING"),
          "category catalog");
    Reverb preset{};
    Check(mixer.FindReverb("Main_Menu",preset) && !mixer.FindReverb("NotAPreset",preset),
          "environment lookup");
    std::array<float,1024> output{};
    auto pump=[&] {
        Check(mixer.Render(output.data(),512)==512,"mix block");
        float peak=0;
        for (auto value:output) {
            Check(std::isfinite(value) && std::abs(value)<=1,"mixed level");
            peak=std::max(peak,std::abs(value));
        }
        return peak;
    };
    Check(pump()==0,"idle mixer");
    SoundHandle voice;
    Check(manager.GetEvent("SC2/MISSING/Unknown",voice) && !voice.event &&
          mixer.Stats().missing==1,"missing event fallback");
    AudioBank source;
    Check(source.Open(std::filesystem::path(bankDir)/"SC2_VO.fsb"),"VO reference");
    constexpr unsigned id=1008;
    const auto& wave=source.Samples()[id];
    Check(wave.channels==1 && wave.rate==48000,"VO sample format");
    Check(manager.GetEvent("sc2/VOC/COMPUTER/VOC_SC2_COMPUTER",voice) && voice.event &&
          !voice.IsPlaying() && voice.Property("Duck")==-7,"VO properties");
    const float gain=manager.CategoryVolume("VO/Reg_VO");
    Check(std::abs(gain-.609537f)<.00001f,"VO bus volume");
    voice.Start();
    Check(voice.IsPlaying() && manager.ducks.size()==1,"duck started");
    manager.AdvanceDuck(.21f);
    Check(std::abs(manager.gain.load()-std::pow(10.f,-.35f))<.0001f,"duck level");
    std::array<int16_t,512> pcm{};
    float peak=0;
    for (unsigned i=0;i<wave.frames;i+=512) {
        float level=gain;
        if (i>=4096) {
            voice.event->SetVolume(.5f);
            manager.SetCategoryVolume("VO",.5f);
            level*=.25f;
        }
        const bool mute=i==8192;
        manager.SetCategoryMute("Master",mute);
        if (mute) level=0;
        unsigned n=std::min(512u,wave.frames-i);
        Check(source.Read(id,i,n,pcm.data()),"reference read");
        peak=std::max(peak,pump());
        for (unsigned j=0;j<512;++j) {
            float sample=j<n?level*(pcm[j]/32768.f):0.f;
            Check(output[2*j]==sample && output[2*j+1]==sample,"VO gain, mute or frame mismatch");
        }
        Check(voice.IsPlaying()==(i+n<wave.frames),"VO completion time");
    }
    Check(peak>0 && manager.ducks.empty() && !mixer.ChannelsPlaying() && pump()==0,
          "VO completion and silence");
    manager.AdvanceDuck(.2f);
    Check(manager.gain==1 && mixer.Stats().retained==1,"release and held handle");
    manager.SetCategoryVolume("VO",1.f);
    auto duplicate=voice;
    voice={};
    mixer.Update();
    Check(duplicate.Property("Duck")==-7 && !duplicate.IsPlaying(),"completed handle copy");
    duplicate.Replay();
    Check(duplicate.IsPlaying(),"repeat VO");
    duplicate.Stop(true);
    mixer.Update();
    Check(!mixer.Stats().retained && manager.ducks.empty(),"retire completed VO");
    std::printf("VO reference %u frames, duck, category volume, mute and release passed\n",wave.frames);

    auto start=[&](const char* name) {
        SoundHandle handle;
        if (!manager.GetEvent(name,handle) || !handle.event) throw std::runtime_error(name);
        handle.Start();
        return handle;
    };
    {
        // Restarts of the same handle pick fresh event variation. The
        // campaign highlight has a pitch range, the menu click only gain.
        auto variation=[&](const char* name,bool changePitch) {
            auto cue=start(name);
            unsigned shortest=48000,longest=0;
            float quietest=1,loudest=0;
            for (int i=0;i<12;++i) {
                if (i) cue.Start();
                float peak=0;
                unsigned frames=0;
                while (cue.IsPlaying() && frames<48000) {
                    Check(mixer.Render(output.data(),32)==32,"UI sound block");
                    frames+=32;
                    for (unsigned j=0;j<64;++j) peak=std::max(peak,std::abs(output[j]));
                }
                Check(peak>0 && frames<48000,"UI cue played through");
                quietest=std::min(quietest,peak);
                loudest=std::max(loudest,peak);
                shortest=std::min(shortest,frames);
                longest=std::max(longest,frames);
            }
            if (changePitch)
                Check(longest>shortest+32 && longest<shortest*1.09f,"campaign rollover pitch spread");
            else
                Check(longest==shortest && quietest<loudest*.99f &&
                      quietest>loudest*.89f,"menu click level spread");
        };
        variation("SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select",false);
        variation("SC2/SC2/Interface/Lobby/snd_UI_PC_Campaign_Generic_Highlight",true);
    }
    {
        auto music=start("SC2/MUSIC/Main_Menu");
        float loud=0;
        for (int i=0;i<220;++i) loud=std::max(loud,pump());
        Check(loud>0 && music.IsPlaying() && mixer.ChannelsPlaying()==2,"main menu music and wind");
        manager.SetCategoryMute("music",true);
        Check(pump()==0 && music.IsPlaying(),"music mute");
        manager.SetCategoryMute("music",false);
        auto click=start("SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select");
        manager.SetCategoryMute("music",true);
        unsigned n=0;
        loud=0;
        while (click.IsPlaying() && ++n<60) loud=std::max(loud,pump());
        Check(n>5 && n<60 && loud>0 && music.IsPlaying() && !click.IsPlaying(),"isolated PC click");
        manager.SetCategoryMute("music",false);
        mixer.FindCategory("music")->StopAll();
        Check(!music.IsPlaying() && pump()==0,"stop music category");
        auto load=start("SC2/MUSIC/Loading_Screen");
        for (int i=0;i<700;++i) pump();
        Check(load.IsPlaying() && mixer.ChannelsPlaying()==1,"repeated loading loop");
        load.Stop(false);
        auto score=start("SC2/MUSIC/MP/Conditional_Music");
        Check(score.event->GetParameter("Battle_Level") && score.event->GetParameter(0) &&
              !score.event->GetParameter(-1) && !score.event->GetParameter(2),"score parameters");
        score.SetParameter("Battle_Level",1.f);
        // Loading_Screen keeps a five-second tail under the three score
        // layers. Split the last block at the exact 48 kHz boundary.
        for (int i=0;i<468;++i) {
            pump();
            Check(score.IsPlaying() && mixer.ChannelsPlaying()==4,"loading and score overlap");
        }
        Check(mixer.Render(output.data(),383)==383 && mixer.ChannelsPlaying()==4,"loading tail at 239999");
        Check(mixer.Render(output.data(),1)==1 && score.IsPlaying() && mixer.ChannelsPlaying()==3,
              "skirmish score at 240000");
        std::puts("Loading music faded under all three score layers for 240000 frames");
        manager.StopAllSounds();
    }
    Check(pump()==0 && !mixer.Stats().retained,"no retained music handles");
    {
        auto motor=start("SC2/SC2/Buildings/CYBRAN/UCB0001/snd_UCB0001_landfactory_Construct_Loop");
        motor.SetPosition({1,0,0});
        motor.SetParameter("SCREENPOS",1);
        float r=0;
        for (int i=0;i<80;++i) {
            pump();
            for (unsigned j=0;j<512;++j) {
                Check(output[2*j]==0,"left channel at right edge");
                r=std::max(r,std::abs(output[2*j+1]));
            }
        }
        Check(r>0,"right edge signal");
        motor.SetParameter("SCREENPOS",-3);
        Check(pump()==0,"offscreen sound attenuation");
        motor.SetParameter("SCREENPOS",1);
        motor.SetPosition({0,0,2000});
        Check(pump()==0,"distance curve");
        motor.ResetParameters();
        for (int i=0;i<80;++i) pump();
        Check(!motor.IsPlaying(),"released construction layer");
    }
    for (int i=0;i<120;++i) start("SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select");
    pump();
    Check(mixer.ChannelsPlaying()==100,"concurrent voice cap");
    manager.StopAllSounds();
    mixer.Update();
    {
        std::vector<SoundHandle> titles;
        for (int i=0;i<55;++i) titles.push_back(start("SC2/MUSIC/Main_Menu"));
        const auto before=mixer.Stats().virtualFrames;
        pump();
        Check(mixer.ChannelsPlaying()==100 && mixer.Stats().virtualFrames==before+10*512,
              "layered voice cap");
        for (int i=0;i<6;++i) titles[i].Stop(true);
        pump();
        Check(mixer.ChannelsPlaying()==98 && mixer.Stats().virtualFrames==before+10*512,
              "resume virtual voices");
        manager.StopAllSounds();
    }
    mixer.Update();
    auto final=mixer.Stats();
    Check(!final.retained && final.starts==final.completed && !final.readErrors,"event reclamation");
    auto survivor=start("SC2/VOC/COMPUTER/VOC_SC2_COMPUTER");
    mixer.Disconnect();
    Check(!manager.system && !survivor.IsPlaying() && manager.ducks.empty(),"shutdown during VO");
    manager.chanceRandom={};
    std::printf("Audio projects %u events %u references %u waves %u complete %llu\n",
                totals.projects,totals.events,totals.references,totals.waves,
                static_cast<unsigned long long>(final.completed));
}
} // namespace

int main(int argc,char** argv) {
    if (argc<3) return 2;
    try {
        std::string mode=argv[1];
        if (mode=="voices") Voices(argv[2]);
        else if (mode=="events" && argc==4) Events(argv[2],argv[3]);
        else return 2;
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Audio test failed at %s\n",e.what());
        return 1;
    }
}
