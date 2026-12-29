#pragma once
#include "AudioMixer.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace Moho::audio {

struct CategoryInfo {
    std::string name,path;
    int parent=-1;                        // master has no parent
    float volume=1,pitch=0;
};
struct GroupInfo {
    std::string name,path;
    int parent=-1;                        // index within Groups(), -1 at project level
    unsigned childCount=0,eventCount=0;  // direct children only
};
struct WaveInfo {
    std::string bank,file;                // file is the original source label
    unsigned index=0,durationMs=0,weight=0;
};
struct DefinitionProfile {
    // Keep the original selection and variation data. Wave weights alone
    // do not determine whether a definition sequences or randomizes.
    std::array<uint32_t,16> words{};
    float volume=1;
};
struct DefinitionInfo {
    std::string name;                     // names can repeat, use the numeric ID
    unsigned profile=0;
    std::vector<WaveInfo> variants;
};
struct RegionInfo {
    unsigned definition=0;                // index within Definitions()
    float start=0,length=0,volume=1;
    // Serialized playback values. Modes 0 and 2 both occur on loop events.
    // Preserve their distinction even when the underlying sample is shared.
    unsigned mode=0;
    int modeValue=-1;
};
struct CurvePoint {
    float x=0,y=0;
    unsigned shape=0;
};
struct CurveInfo {
    std::string name;                     // empty for built-in effects
    unsigned kind=0,parameter=0;
    std::vector<CurvePoint> points;
};
struct LayerInfo {
    int parameter=-1;                     // -1 when not driven by a parameter
    unsigned flags=0;
    std::vector<RegionInfo> regions;
    std::vector<CurveInfo> curves;
};
struct ParameterInfo {
    std::string name;
    // Preserve endpoint order. SCREENPOS commonly runs from 1 to -3.
    float velocity=0,minimum=0,maximum=0,initial=0;
    unsigned mode=0,curveCount=0;
    std::vector<float> markers;
};
struct PropertyInfo {
    std::string name;
    enum class Type { Integer, Float } type=Type::Integer;
    int integer=0;
    float real=0;
};
struct EventInfo {
    std::string name,path,category;         // complete category path, e.g. VO/Reg_VO
    unsigned mode=0,priority=0;
    uint32_t fadeInMs=0,fadeOutMs=0;
    float volume=1,pitch=0,minDistance=0,maxDistance=0;
    // One pitch spread unit spans four octaves. Level spread is a fraction.
    float pitchSpread=0,volumeSpread=0;
    bool IsInterface() const {
        return category.compare(0,3,"UI/")==0 || category=="SoundFX/DUCKING/Units/Selection";
    }
    std::vector<LayerInfo> layers;
    std::vector<ParameterInfo> parameters;
    std::vector<PropertyInfo> properties;
    bool Is3D() const { return (mode&0x10)!=0; }
    const ParameterInfo* FindParameter(std::string_view name) const;
    bool IntProperty(std::string_view name,int&) const;
    bool FloatProperty(std::string_view name,float&) const;
};

// Plain PC FEV1 version 0x003d0000. No sample files are opened. A failed
// load preserves the previous project and all pointers returned for it.
class AudioProject {
public:
    bool Open(const std::filesystem::path&);
    bool Read(const void* data,std::size_t bytes);
    const std::string& Name() const { return mName; }
    const std::string& LastError() const { return mError; }
    const std::vector<std::string>& Banks() const { return mBanks; }
    const std::vector<CategoryInfo>& Categories() const { return mCategories; }
    const std::vector<GroupInfo>& Groups() const { return mGroups; }
    const std::vector<EventInfo>& Events() const { return mEvents; }
    const std::vector<DefinitionInfo>& Definitions() const { return mDefinitions; }
    const std::vector<DefinitionProfile>& Profiles() const { return mProfiles; }
    const EventInfo* Find(std::string_view fullPath) const;
    const CategoryInfo* FindCategory(std::string_view path) const;
    const GroupInfo* FindGroup(std::string_view fullPath) const;
    bool FindReverb(std::string_view name,Reverb&) const;
    std::size_t ReverbCount() const { return mPresets.size(); }

private:
    class Reader;
    std::string mName,mError;
    std::vector<std::string> mBanks;
    std::vector<CategoryInfo> mCategories;
    std::vector<GroupInfo> mGroups;
    std::vector<EventInfo> mEvents;
    std::vector<DefinitionProfile> mProfiles;
    std::vector<DefinitionInfo> mDefinitions;
    std::map<std::string,std::size_t> mLookup;
    std::map<std::string,Reverb> mPresets;
};
} // namespace Moho::audio
