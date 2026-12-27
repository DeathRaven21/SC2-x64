#include "EventMixerImpl.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace Moho::audio {

std::string EventMixer::Data::Key(std::string text) {
    for (char& c:text) if (c>='A' && c<='Z') c=char(c-'A'+'a');
    return text;
}
EventMixer::Data::Bus* EventMixer::Data::Find(const std::string& path) const {
    auto it=categories.find(Key(path));
    return it==categories.end()?nullptr:it->second;
}
void EventMixer::Data::Bus::SetVolume(float value) {
    if (std::isfinite(value)) volume=std::max(0.f,value);
}
bool EventMixer::Data::Bus::Contains(const Bus* child) const {
    for (;child;child=child->parent) if (child==this) return true;
    return false;
}
void EventMixer::Data::Bus::StopAll() {
    for (auto& e:owner.instances)
        if (e->playing && Contains(&e->bus)) e->Stop(true);
    if (owner.playback && this==owner.Find("master")) {
        owner.buffered=0;
        owner.playingChannels=0;
    }
}
float EventMixer::Data::Bus::Gain() const {
    float result=1;
    for (auto* b=this;b;b=b->parent) {
        if (b->mute) return 0;
        result*=b->volume;
        if (b==owner.duck && owner.connection) result*=owner.connection->gain.load();
    }
    return result;
}

bool EventMixer::Data::Add(const std::filesystem::path& file,const std::filesystem::path& samples,
                           std::string& error) {
    auto& project=projects.emplace_back();
    if (!project.Open(file)) {
        error=project.LastError();
        return false;
    }
    for (const auto& name:project.Banks()) {
        if (name.empty() || name.size()>128 ||
            name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")!=
            std::string::npos) {
            error="Invalid bank name";
            return false;
        }
        auto [it,created]=banks.try_emplace(name);
        if (!created) continue;
        if (playback) {
            std::error_code ec;
            if (!std::filesystem::is_regular_file(samples/(name+".fsb"),ec)) {
                error="Missing stock bank "+name;
                return false;
            }
            ++stats.banks;
            continue;
        }
        if (!it->second.Open(samples/(name+".fsb"))) {
            error="Unable to open PC PCM bank "+name;
            return false;
        }
        stats.waves+=unsigned(it->second.Samples().size());
        ++stats.banks;
    }
    // Both projects use the same named mixer buses. Category numbers and
    // sound-definition numbers in each project are private to that project.
    std::vector<Bus*> tree;
    for (const auto& info:project.Categories()) {
        auto* parent=info.parent<0?nullptr:tree.at(size_t(info.parent));
        auto* bus=Find(info.path);
        if (!bus) {
            bus=&buses.emplace_back(*this,info,parent);
            categories.emplace(Key(info.path),bus);
        } else if (bus->parent!=parent) {
            error="Inconsistent category "+info.path;
            return false;
        }
        tree.push_back(bus);
    }
    for (const auto& def:project.Definitions()) {
        for (const auto& wave:def.variants) {
            auto bank=banks.find(wave.bank);
            if (bank==banks.end() || (!playback && wave.index>=bank->second.Samples().size())) {
                error="Invalid wave reference in "+def.name;
                return false;
            }
            ++stats.references;
        }
    }
    duck=Find("SoundFX/ducking");
    stats.events+=unsigned(project.Events().size());
    ++stats.projects;
    return true;
}

void EventMixer::Data::Collect() {
    // Missed PlayChance can leave the admitted VO in the manager until
    // replaced. Never free that pointer or an event held by a Lua handle.
    auto* voice=connection?connection->voice.load():nullptr;
    instances.remove_if([&](const auto& e) {
        return !e->playing && e.get()!=voice && e.use_count()==1;
    });
}
bool EventMixer::Data::Admit(Instance& which) {
    // Bound the number of running events. A layered event can consume
    // several channels, so Render also limits the total active voices.
    size_t count=0;
    Instance* victim=nullptr;
    for (auto& i:instances) if (i->playing) {
        ++count;
        if (!victim || victim->info.priority<i->info.priority) victim=i.get();
    }
    if (count<channelLimit) return true;
    if (!victim || victim->info.priority<which.info.priority) return false;
    victim->Stop(true);
    return true;
}

const WaveInfo& EventMixer::Data::Choose(const DefinitionInfo& definition) {
    const auto& waves=definition.variants;
    if (waves.size()==1) return waves.front();
    uint64_t total=0;
    for (const auto& w:waves) total+=w.weight;
    if (!total) return waves.front();
    auto target=std::uniform_int_distribution<uint64_t>(0,total-1)(variants);
    for (const auto& w:waves) {
        if (target<w.weight) return w;
        target-=w.weight;
    }
    return waves.back();
}

EventMixer::EventMixer()=default;
EventMixer::~EventMixer() { Disconnect(); }

bool EventMixer::Open(const std::filesystem::path& projects,const std::filesystem::path& samples,bool dlc) {
    if (data && data->connection) { error="Disconnect before changing audio projects";return false; }
    auto candidate=std::make_shared<Data>();
    if (!candidate->Add(projects/"SC2.fev",samples,error) ||
        (dlc && !candidate->Add(projects/"SC2_DLC1.fev",samples,error))) return false;
    if (!candidate->Find("master")) { error="Missing master category";return false; }
    data=std::move(candidate);
    error.clear();
    return true;
}
void EventMixer::Disconnect() {
    if (!data) return;
    if (data->connection) {
        data->connection->detach(*this);
        data->connection=nullptr;
    }
    if (auto* master=FindCategory("master")) master->StopAll();
    data->Collect();
}
EventMixer::Statistics EventMixer::Stats() const {
    if (!data) return {};
    auto result=data->stats;
    result.retained=data->instances.size();
    return result;
}
Category* EventMixer::FindCategory(const char* name) {
    return data && name?data->Find(name):nullptr;
}
int EventMixer::CategoryCount() { return data?int(data->buses.size()):0; }
Category* EventMixer::GetCategory(int index) {
    return index>=0 && index<CategoryCount()?&data->buses[size_t(index)]:nullptr;
}
bool EventMixer::FindReverb(const char* name,Reverb& value) {
    if (data && name) for (const auto& p:data->projects) if (p.FindReverb(name,value)) return true;
    return false;
}
void EventMixer::SetReverb(const Reverb& value) { if (data) data->reverb=value; }
int EventMixer::GetEvent(const char* name,unsigned,Event*& result) {
    result=nullptr;
    if (!data || !name) return 1;
    ++data->stats.lookups;
    for (const auto& p:data->projects) {
        auto* info=p.Find(name);
        if (!info) continue;
        auto* bus=data->Find(info->category);
        if (!bus) break;
        auto e=std::make_shared<Data::Instance>(*data,p,*info,*bus);
        result=e.get();
        data->instances.push_back(std::move(e));
        return 0;
    }
    ++data->stats.missing;
    return 0x54;
}
void EventMixer::SetListener(int index,const gpg::Vector3* position,const gpg::Vector3*,
                             const gpg::Vector3* forward,const gpg::Vector3* up) {
    if (!data || index) return;
    if (position) data->listener=*position;
    if (forward) data->forward=*forward;
    if (up) data->up=*up;
}
void EventMixer::Update() {
    if (data) data->Collect();
}
int EventMixer::ChannelsPlaying() {
    if (data && data->playback) return int(data->playingChannels);
    int n=0;
    if (data) for (const auto& e:data->instances) if (e->playing)
        for (const auto& t:e->tracks) n+=int(t.voice.Playing());
    return std::min(n,int(Data::channelLimit));
}
bool EventMixer::SetNativeSpeakers(unsigned speakers) {
    if (!data || data->playback || !ProjectFrame::Supported(speakers)) return false;
    data->outputSpeakers=speakers;
    return true;
}
unsigned EventMixer::Speakers() const { return data?data->outputSpeakers:2; }
unsigned EventMixer::Render(float* out,unsigned frames) {
    return RenderInterleaved(out,frames,2);
}
unsigned EventMixer::RenderInterleaved(float* out,unsigned frames,unsigned speakers) {
    if (!data || !out || !frames || speakers!=Speakers()) return 0;
    std::fill_n(out,size_t(frames)*speakers,0.f);
    if (data->playback) return data->RenderProjects(out,frames);
    std::array<Data::Instance*,Data::channelLimit> active;
    unsigned count=0,channels=Data::channelLimit;
    size_t layers=0;
    for (auto& e:data->instances) if (e->playing) {
        active[count++]=e.get();
        layers+=e->tracks.size();
    }
    // Lower priority numbers win. Keep the original order of equal
    // priorities, and keep virtual tracks advancing across callbacks.
    if (layers>channels)
        std::stable_sort(active.begin(),active.begin()+count,[](auto* a,auto* b) {
            return a->info.priority<b->info.priority;
        });
    for (unsigned i=0;i<count;++i) active[i]->Mix(out,frames,channels);
    for (size_t i=0;i<size_t(frames)*speakers;++i)
        out[i]=std::isfinite(out[i])?std::clamp(out[i],-1.f,1.f):0;
    data->Collect();
    return frames;
}
} // namespace Moho::audio
