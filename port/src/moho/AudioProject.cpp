#include "AudioProject.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace Moho::audio {
namespace {
constexpr std::size_t maxBytes=8u<<20,maxPath=1024;
char Fold(char c) { return c>='A' && c<='Z' ? char(c-'A'+'a'):c; }
std::string Key(std::string_view source) {
    std::string key(source);
    for (auto& c:key) c=Fold(c);
    return key;
}
bool Same(std::string_view a,std::string_view b) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
        [](char x,char y){ return Fold(x)==Fold(y); });
}
float FloatBits(uint32_t bits) {
    float value;
    static_assert(sizeof(value)==sizeof(bits));
    std::memcpy(&value,&bits,sizeof(value));
    return value;
}
} // namespace

const ParameterInfo* EventInfo::FindParameter(std::string_view key) const {
    for (auto& p:parameters) if (Same(p.name,key)) return &p;
    return nullptr;
}
bool EventInfo::IntProperty(std::string_view key,int& value) const {
    for (auto& p:properties)
        if (p.type==PropertyInfo::Type::Integer && Same(p.name,key)) {
            value=p.integer;
            return true;
        }
    return false;
}
bool EventInfo::FloatProperty(std::string_view key,float& value) const {
    // The PC projects serialize "duck" while SoundHandle asks for "Duck".
    for (auto& p:properties)
        if (p.type==PropertyInfo::Type::Float && Same(p.name,key)) {
            value=p.real;
            return true;
        }
    return false;
}
const EventInfo* AudioProject::Find(std::string_view path) const {
    if (path.size()>maxPath) return nullptr;
    auto it=mLookup.find(Key(path));
    return it==mLookup.end()?nullptr:&mEvents[it->second];
}
const GroupInfo* AudioProject::FindGroup(std::string_view path) const {
    for (auto& group:mGroups) if (Same(group.path,path)) return &group;
    return nullptr;
}
const CategoryInfo* AudioProject::FindCategory(std::string_view path) const {
    for (auto& category:mCategories) if (Same(category.path,path)) return &category;
    return nullptr;
}
bool AudioProject::FindReverb(std::string_view name,Reverb& preset) const {
    if (name.size()>maxPath) return false;
    auto it=mPresets.find(Key(name));
    if (it==mPresets.end()) return false;
    preset=it->second;
    return true;
}

class AudioProject::Reader {
    AudioProject& out;
    const unsigned char* bytes;
    std::size_t size,pos=0;
    unsigned budget=262144; // aggregate bound for nested arrays, including curve knots

    void Check(bool ok,const char* what) const {
        if (!ok) throw std::runtime_error(std::string(what)+" at FEV offset "+std::to_string(pos));
    }
    const unsigned char* Take(std::size_t count) {
        Check(count<=size-pos,"Truncated field");
        auto* begin=bytes+pos;
        pos+=count;
        return begin;
    }
    unsigned Short() {
        auto* p=Take(2);
        return unsigned(p[0]) | unsigned(p[1])<<8;
    }
    uint32_t Word() {
        auto* p=Take(4);
        return uint32_t(p[0]) | uint32_t(p[1])<<8 | uint32_t(p[2])<<16 | uint32_t(p[3])<<24;
    }
    int Integer() {
        auto u=Word();
        return u<=0x7fffffff ? int(u) : -1-int(~u);
    }
    float Real() {
        auto f=FloatBits(Word());
        Check(std::isfinite(f),"Invalid floating point value");
        return f;
    }
    unsigned Count(unsigned n,unsigned maximum,unsigned stride) {
        Check(n<=maximum && n<=budget && n<=(size-pos)/stride,"Invalid array count");
        budget-=n;
        return n;
    }
    std::string Text(bool optional=false) {
        auto n=Word();
        if (optional && !n) return {};
        Check(n>=2 && n<=maxPath,"Bad name length");
        auto* s=Take(n);
        Check(!s[n-1] && std::all_of(s,s+n-1,[](unsigned c){return c>=32 && c<=126;}),
              "Invalid PC name");
        return std::string(reinterpret_cast<const char*>(s),n-1);
    }
    std::string Component() {
        auto name=Text();
        Check(name!="." && name!=".." && name.find_first_of("/\\:")==std::string::npos,
              "Invalid path component");
        return name;
    }
    std::string Join(const std::string& parent,const std::string& name) {
        if (parent.empty()) return name;
        Check(parent.size()+1+name.size()<=maxPath,"Path too long");
        return parent+"/"+name;
    }
    void Category(int parent,unsigned depth) {
        Check(depth<24 && out.mCategories.size()<512,"Category tree limit");
        CategoryInfo item;
        item.name=Component();
        item.parent=parent;
        // Event references omit the master node.
        item.path=parent<=0?item.name:Join(out.mCategories[parent].path,item.name);
        Check(!out.FindCategory(item.path),"Repeated category");
        item.volume=Real();
        item.pitch=Real();
        Check(item.volume>=0,"Negative category gain");
        Take(8);
        auto count=Count(Word(),512,26);
        int index=int(out.mCategories.size());
        out.mCategories.push_back(std::move(item));
        for (unsigned i=0;i<count;++i) Category(index,depth+1);
    }
    void Group(int parent,unsigned depth) {
        Check(depth<24 && out.mGroups.size()<4096,"Group tree limit");
        GroupInfo item;
        item.name=Component();
        item.parent=parent;
        item.path=Join(parent<0?out.mName:out.mGroups[parent].path,item.name);
        Check(!out.FindGroup(item.path),"Repeated event group");
        Check(Word()==0,"Unsupported group flags");
        unsigned children=item.childCount=Count(Word(),4096,18);
        unsigned events=item.eventCount=Count(Word(),16384,162);
        int index=int(out.mGroups.size());
        out.mGroups.push_back(std::move(item));
        // Children precede the group's own events, even for mixed groups.
        for (unsigned i=0;i<children;++i) Group(index,depth+1);
        for (unsigned i=0;i<events;++i) Event(out.mGroups[index].path);
    }
    RegionInfo Region() {
        RegionInfo r;
        r.definition=Short();
        r.start=Real();
        r.length=Real();
        Check(Word()==0,"Unsupported region");
        r.mode=Word();
        r.modeValue=Integer();
        Take(16);
        r.volume=Real();
        Take(16);
        // One of the supplied regions starts just before parameter zero.
        Check(r.length>0 && r.mode<=2 && r.volume>=0,"Invalid playback region");
        return r;
    }
    CurveInfo Curve() {
        CurveInfo c;
        Check(Word()==0xffffffffu,"Unsupported effect binding");
        c.name=Text(true);
        Take(4);
        c.kind=Word();
        Take(4);
        auto points=Count(Word(),1024,12);
        c.points.reserve(points);
        for (unsigned i=0;i<points;++i) c.points.push_back({Real(),Real(),Word()});
        c.parameter=Word();
        Check(Word()==unsigned(!c.name.empty()),"Invalid effect type");
        return c;
    }
    LayerInfo Layer(bool simple) {
        LayerInfo layer;
        unsigned regions=0,curves=0;
        if (simple) regions=Count(Word(),256,58);
        else {
            layer.flags=Short();
            Check(Short()==0xffff,"Unsupported layer reference");
            unsigned param=Short();
            layer.parameter=param==0xffff?-1:int(param);
            regions=Count(Short(),256,58);
            curves=Count(Short(),128,32);
        }
        layer.regions.reserve(regions);
        layer.curves.reserve(curves);
        for (unsigned i=0;i<regions;++i) layer.regions.push_back(Region());
        for (unsigned i=0;i<curves;++i) layer.curves.push_back(Curve());
        return layer;
    }
    ParameterInfo Parameter() {
        ParameterInfo p;
        p.name=Text();
        p.velocity=Real();
        p.minimum=Real();
        p.maximum=Real();
        p.mode=Word();
        p.initial=Real();
        p.curveCount=Word();
        auto count=Count(Word(),128,4);
        for (unsigned i=0;i<count;++i) p.markers.push_back(Real());
        return p;
    }
    PropertyInfo Property() {
        PropertyInfo p;
        p.name=Text();
        auto type=Word();
        Check(type<=1,"Unsupported property type");
        if (type==0) p.integer=Integer();
        else {
            p.type=PropertyInfo::Type::Float;
            p.real=Real();
        }
        return p;
    }
    void Event(const std::string& group) {
        Check(out.mEvents.size()<16384,"Event limit");
        auto type=Word();
        Check(type==8 || type==16,"Unsupported event type");
        EventInfo e;
        e.name=Component();
        e.path=Join(group,e.name);
        Check(out.mLookup.emplace(Key(e.path),out.mEvents.size()).second,"Repeated event path");
        Take(16);                            // GUID
        e.volume=Real();
        e.pitch=Real();
        e.pitchSpread=Real();
        e.volumeSpread=Real();
        e.priority=Word();
        Take(8);
        e.mode=Word();
        e.minDistance=Real();
        e.maxDistance=Real();
        Check(e.priority<=256 && e.volume>=0 && e.minDistance>=0 &&
              e.maxDistance>=e.minDistance,"Invalid event attributes");
        Take(17*4);
        e.fadeInMs=Word();
        e.fadeOutMs=Word();
        Take(4*4);
        if (type==16) e.layers.push_back(Layer(true));
        else {
            auto layers=Count(Word(),64,10);
            for (unsigned i=0;i<layers;++i) e.layers.push_back(Layer(false));
            auto parameters=Count(Word(),64,34);
            for (unsigned i=0;i<parameters;++i) e.parameters.push_back(Parameter());
            std::vector<unsigned> uses(parameters);
            for (auto& layer:e.layers) {
                Check(layer.parameter<int(parameters),"Invalid layer parameter");
                for (auto& curve:layer.curves) {
                    Check(curve.parameter<parameters,"Invalid curve parameter");
                    ++uses[curve.parameter];
                }
            }
            for (unsigned i=0;i<parameters;++i)
                Check(uses[i]==e.parameters[i].curveCount,"Mismatched parameter curve count");
            auto properties=Count(Word(),128,14);
            for (unsigned i=0;i<properties;++i) e.properties.push_back(Property());
        }
        Check(Word()==1,"Expected one event category");
        e.category=Text();
        Check(out.FindCategory(e.category)!=nullptr,"Unknown event category");
        out.mEvents.push_back(std::move(e));
    }
    void Definition() {
        DefinitionInfo item;
        item.name=Text();
        item.profile=Word();
        Check(item.profile<out.mProfiles.size(),"Unknown definition profile");
        auto n=Count(Word(),1024,28);
        item.variants.reserve(n);
        for (unsigned i=0;i<n;++i) {
            Check(Word()==0,"Unsupported definition entry");
            WaveInfo w;
            w.weight=Word();
            w.file=Text();
            w.bank=Component();
            w.index=Word();
            w.durationMs=Word();
            Check(std::find(out.mBanks.begin(),out.mBanks.end(),w.bank)!=out.mBanks.end(),
                  "Unknown sample bank");
            Check(w.index<65536 && w.weight>0,"Invalid sample reference");
            item.variants.push_back(std::move(w));
        }
        out.mDefinitions.push_back(std::move(item));
    }
    void Preset() {
        auto name=Component();
        Reverb value{};
        value.room=Integer();
        value.roomHF=Integer();
        value.roomLF=Integer();
        value.decay=Real();
        value.decayHF=Real();
        value.reflections=Integer();
        value.reflectionsDelay=Real();
        value.reverb=Integer();
        value.reverbDelay=Real();
        value.diffusion3D=Real();
        value.density=Real();
        value.hfReference=Real();
        Take(12); // additional project fields absent from the mixer POD
        value.environment=Integer();
        value.size=Real();
        value.diffusion=Real();
        value.rolloff=Real();
        value.decayLF=Real();
        for (auto& v:value.reflectionsPan) v=Real();
        for (auto& v:value.reverbPan) v=Real();
        value.echoTime=Real();
        value.echoDepth=Real();
        value.modulationTime=Real();
        value.modulationDepth=Real();
        value.airAbsorptionHF=Real();
        value.lfReference=Real();
        value.flags=Word();
        Check(out.mPresets.emplace(Key(name),value).second,"Repeated reverb name");
    }
public:
    Reader(AudioProject& project,const void* data,std::size_t n)
        :out(project),bytes(static_cast<const unsigned char*>(data)),size(n) {}
    void Parse() {
        Check(bytes && size<=maxBytes,"Invalid project buffer");
        Check(Word()==0x31564546 && Word()==0x003d0000,"Unsupported FEV header");
        Take(8);
        out.mName=Component();
        auto banks=Count(Word(),64,22);
        for (unsigned i=0;i<banks;++i) {
            Take(16);
            auto name=Component();
            Check(std::find(out.mBanks.begin(),out.mBanks.end(),name)==out.mBanks.end(),
                  "Repeated bank");
            out.mBanks.push_back(std::move(name));
        }
        Category(-1,0);
        auto roots=Count(Word(),512,18);
        for (unsigned i=0;i<roots;++i) Group(-1,0);
        auto profiles=Count(Word(),1024,64);
        for (unsigned i=0;i<profiles;++i) {
            auto& profile=out.mProfiles.emplace_back();
            for (auto& word:profile.words) word=Word();
            profile.volume=FloatBits(profile.words[4]);
            Check(std::isfinite(profile.volume) && profile.volume>=0,"Invalid definition gain");
        }
        auto defs=Count(Word(),32768,14);
        out.mDefinitions.reserve(defs);
        for (unsigned i=0;i<defs;++i) Definition();
        for (auto& e:out.mEvents)
            for (auto& layer:e.layers) for (auto& r:layer.regions)
                Check(r.definition<defs,"Unknown sound definition");
        auto presets=Count(Word(),1024,138);
        for (unsigned i=0;i<presets;++i) Preset();
        Check(Word()==8 && Word()==0x706d6f63 && pos==size,"Invalid project footer");
    }
};

bool AudioProject::Read(const void* data,std::size_t bytes) {
    try {
        AudioProject parsed;
        Reader(parsed,data,bytes).Parse();
        *this=std::move(parsed);
        return true;
    } catch (const std::exception& e) {
        mError=e.what();
        return false;
    }
}
bool AudioProject::Open(const std::filesystem::path& path) {
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    auto n=f.tellg();
    if (!f || n<=0 || n>std::streamoff(maxBytes)) {
        mError="Cannot open bounded FEV project.";
        return false;
    }
    std::vector<char> bytes(static_cast<std::size_t>(n));
    f.seekg(0);
    if (!f.read(bytes.data(),std::streamsize(bytes.size()))) {
        mError="Cannot read FEV project.";
        return false;
    }
    return Read(bytes.data(),bytes.size());
}
} // namespace Moho::audio
