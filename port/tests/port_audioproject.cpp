#include "../src/moho/AudioProject.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>

namespace {
using namespace Moho::audio;

void Check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}
bool Near(float a,float b) { return std::abs(a-b)<.00001f; }
const EventInfo& EventAt(const AudioProject& project,const char* path) {
    auto* e=project.Find(path);
    Check(e,path);
    return *e;
}
const DefinitionInfo& Sound(const AudioProject& project,const EventInfo& e,unsigned layer=0) {
    return project.Definitions().at(e.layers.at(layer).regions.at(0).definition);
}
void Totals(const AudioProject& p,bool dlc) {
    Check(p.Name()==(dlc?"SC2_DLC1":"SC2"),"project name");
    Check(p.Banks().size()==(dlc?1:8) && p.Categories().size()==(dlc?67:66) &&
          p.Groups().size()==(dlc?1:325) && p.Events().size()==(dlc?32:2698),
          "project tree");
    Check(p.Profiles().size()==(dlc?6:53) && p.Definitions().size()==(dlc?33:1908) &&
          p.ReverbCount()==(dlc?67:57),"project tables");
    std::map<std::string,std::set<unsigned>> samples;
    unsigned waveCount=0,unique=0;
    for (auto& d:p.Definitions()) {
        Check(!d.variants.empty() && d.profile<p.Profiles().size(),"sound definition");
        for (auto& w:d.variants) {
            Check(!w.file.empty() && w.durationMs>0 && w.weight>0,"wave fields");
            samples[w.bank].insert(w.index);
            ++waveCount;
        }
    }
    for (auto& bank:p.Banks()) {
        auto& ids=samples.at(bank);
        Check(!ids.empty() && *ids.begin()==0 && *ids.rbegin()+1==ids.size(),"zero-based indices");
        unique+=unsigned(ids.size());
    }
    Check(unique==(dlc?39:2062) && waveCount==(dlc?42:2486),"bank and variant totals");
    unsigned regions=0,empty=0,curves=0,distances=0,duck=0,voice=0,music=0,shapes[3]{};
    for (auto& e:p.Events()) {
        Check(p.Find(e.path)==&e && p.FindCategory(e.category),"event lookup");
        Check(p.FindGroup(e.path.substr(0,e.path.rfind('/'))),"event group");
        auto first=regions;
        for (auto& layer:e.layers) {
            for (auto& r:layer.regions) {
                Check(r.definition<p.Definitions().size() && r.mode<3,"region reference");
                ++shapes[r.mode];
                ++regions;
            }
            for (auto& c:layer.curves) {
                Check(c.parameter<e.parameters.size(),"curve target");
                ++curves;
            }
        }
        empty+=first==regions;
        if (auto* d=e.FindParameter("(distance)")) {
            Check(e.Is3D() && d->minimum==e.minDistance && d->maximum==e.maxDistance,
                  "distance property bounds");
            ++distances;
        }
        float amount=1;
        if (e.FloatProperty("Duck",amount)) {
            Check(amount<=0 && amount>=-60,"duck decibels");
            ++duck;
        }
        voice+=e.category=="VO/Reg_VO";
        music+=e.category=="music";
    }
    Check(regions==(dlc?34:3035) && empty==(dlc?0:31) && curves==(dlc?106:3051),"event contents");
    Check(shapes[0]==(dlc?4:469) && shapes[1]==(dlc?20:2557) && shapes[2]==(dlc?10:9),
          "playback values");
    Check(distances==(dlc?32:857) && duck==(dlc?1:1593) && voice==(dlc?0:1574) &&
          music==(dlc?0:77),"event properties");
    Reverb a{},b{};
    Check(p.FindReverb("Generic",a) && p.FindReverb(dlc?"SC2_D1_301":"SC2_MP_001",b) &&
          a.environment==7 && a.environment==b.environment && a.room==-1000 &&
          b.roomHF==-500 && Near(a.decay,3.92f) && Near(b.decayHF,.7f) && b.flags==63,
          "named environment");
    Check(p.FindReverb("Main_Menu",a) && p.FindReverb("Main menu",b) &&
          !p.FindReverb("SC2/MUSIC/Main_Menu",a),"environment and event namespaces");
    std::printf("%s events %zu regions %u empty %u definitions %zu variants %u bank indices %u "
                "curves %u distances %u duck %u music %u presets %zu\n",
                p.Name().c_str(),p.Events().size(),regions,empty,p.Definitions().size(),waveCount,
                unique,curves,distances,duck,music,p.ReverbCount());
}

void Base(const AudioProject& p) {
    auto& select=EventAt(p,"SC2/SC2/Interface/Frontend/snd_UI_PC_Frontend_Select");
    auto& xbox=EventAt(p,"SC2/SC2/Interface/XBOX360/FrontEnd/snd_UI_360_Frontend_Generic_Select");
    auto& ui=Sound(p,select).variants.at(0);
    Check(ui.index==122 && ui.bank=="SC2_Final_Sounds" && ui.durationMs==165 &&
          &Sound(p,select)==&Sound(p,xbox) && Near(select.volume,.22387211f) &&
          Near(xbox.volume,.39810717f) && select.priority==128 && !select.Is3D() &&
          select.category=="UI/XPC" && xbox.category=="UI/360","shared frontend sample");
    auto& hover=EventAt(p,"SC2/SC2/Interface/Lobby/snd_UI_PC_Campaign_Generic_Highlight");
    auto& unit=EventAt(p,"SC2/SC2/Selection/snd_GENERIC_Select_LAND");
    Check(hover.IsInterface() && unit.IsInterface() && select.IsInterface() &&
          Near(hover.pitchSpread,.0125f) && Near(hover.volumeSpread,.10874906f) &&
          Near(unit.pitchSpread,.005f) && select.pitchSpread==0,"PC interface variation");
    auto& menu=EventAt(p,"sc2/music/main_menu");
    auto& song=Sound(p,menu).variants.at(0);
    auto& wind=Sound(p,menu,1).variants.at(0);
    auto* loop=menu.FindParameter("Loop");
    Check(menu.category=="music" && song.bank=="SC2_MUSIC" && song.index==1 && song.durationMs==170122 &&
          wind.bank=="SC2_AMB_Important" && wind.index==0 && menu.layers.size()==2 &&
          menu.layers[0].parameter==0 && menu.layers[0].regions[0].mode==0 &&
          loop && loop->minimum==0 && loop->maximum==2 && loop->markers.size()==1,
          "music and ambience layers");
    auto* group=p.FindCategory("music");
    Check(group && Near(group->volume,.31622777f),"music category volume");
    auto& voice=EventAt(p,"SC2/VOC/COMPUTER/VOC_UEF_COMPUTER");
    auto& vo=Sound(p,voice).variants.at(0);
    auto* category=p.FindCategory(voice.category);
    float gain=0;
    int chance=123;
    Check(category && p.FindCategory("VO") && category->parent>=0 &&
          &p.Categories().at(category->parent)==p.FindCategory("VO") &&
          Near(category->volume,.6095369f) && vo.bank=="SC2_VO" && vo.index==1572 &&
          voice.priority==130 && voice.FloatProperty("Duck",gain) && gain==-7 &&
          !voice.IntProperty("duck",chance) && !voice.IntProperty("LOD",chance) && chance==123,
          "VO hierarchy, priority and typed properties");
    auto& missile=EventAt(p,"SC2/SC2/Projectiles/CYBRAN/TacticalMissile/snd_Cybran_TacticalMissile_Impact");
    Check(missile.Is3D() && missile.IntProperty("PlayChance",chance) && chance==60 &&
          !missile.FloatProperty("PlayChance",gain) && Sound(p,missile).variants.size()==5,
          "integer chance");
    auto& extra=Sound(p,EventAt(p,"SC2/SC2/snd_EXTRA"));
    Check(extra.variants.size()==337 && extra.variants.front().bank=="SC2_Final_Sounds" &&
          extra.variants.back().bank=="Extra","cross-bank alternatives");
    Check(p.Definitions().at(92).name==p.Definitions().at(93).name &&
          !p.Find("snd_UI_PC_Frontend_Select") && !p.Find("SC2/MUSIC/Unknown"),"ambiguous names");
}

void DLC(const AudioProject& p) {
    auto& loop=EventAt(p,"SC2_DLC1/Gen/s_Env_Fans_Loop");
    auto& first=loop.layers.at(0).regions.at(0);
    Check(first.definition==0 && first.mode==2 && Sound(p,loop).variants.at(0).index==5 &&
          loop.category=="SoundFX/DUCKING/DLC1" && loop.priority==133,"DLC region");
    // These names differ in the source. Follow the explicit ID, never a text match.
    auto& impact=Sound(p,EventAt(p,"SC2_DLC1/Gen/snd_UEF_EXPL_Artillery_Impact"));
    Check(impact.name=="/DLC_Snd_Definitions/s_UEF_Expl_Naval_Impact_01" &&
          impact.variants.size()==3 && impact.variants[0].index==4 &&
          impact.variants[1].index==2 && impact.variants[2].index==3,"definition order");
}

void Invalid(AudioProject& p,const char* file) {
    std::ifstream input(file,std::ios::binary);
    std::vector<char> data(std::istreambuf_iterator<char>{input},{});
    Check(data.size()==41110,"expected PC DLC metadata");
    auto* original=p.Find("SC2_DLC1/Gen/s_Env_Fans_Loop");
    auto reject=[&](const void* bytes,std::size_t length) {
        Check(!p.Read(bytes,length) && !p.LastError().empty() &&
              p.Find("SC2_DLC1/Gen/s_Env_Fans_Loop")==original,"bad project replaced active project");
    };
    reject(nullptr,1);
    reject(data.data(),(8u<<20)+1);
    for (unsigned n:{0u,4u,16u,62u,2213u,2409u,2733u,26013u,26405u,31225u,41109u})
        reject(data.data(),n);
    // Local copies only. Cover header, lengths, nested counts, event type,
    // nonfinite gain, definition ID, parameter ID, category, bank and footer.
    for (unsigned at:{0u,4u,16u,25u,89u,2233u,2273u,2419u,2549u,2867u,26401u,
                      26446u,26490u,26503u,31221u,41106u}) {
        auto broken=data;
        std::fill_n(broken.begin()+at,4,char(0xff));
        reject(broken.data(),broken.size());
    }
    data.push_back(0);
    reject(data.data(),data.size());
    Check(p.Read(data.data(),data.size()-1) && p.LastError().empty(),"reload after rejection");
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    try {
        AudioProject p;
        if (!p.Open(argv[1])) throw std::runtime_error(p.LastError());
        Totals(p,false);
        Base(p);
        if (!p.Open(argv[2])) throw std::runtime_error(p.LastError());
        Totals(p,true);
        DLC(p);
        Invalid(p,argv[2]);
        std::puts("audio project passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"audio project failed at %s\n",e.what());
        return 1;
    }
}
