#include "ReplayFile.h"
#include "LaunchCommandVector.h"
#include <cstring>
#include <utility>

namespace Moho {
namespace {
constexpr char version[]="Supreme Commander v1.26";
constexpr char format[]="Replay v1.9\r\n";
// Local games contain at most eight seats. Keep the original one-byte counts,
// but bound the input allocated for player names and binary script data.
constexpr unsigned maxName=4096,maxBlob=16u<<20,maxTotal=64u<<20;

bool Name(gpg::Stream& out,const std::string& value) {
    return value.size()<=maxName && value.find('\0')==std::string::npos &&
           out.WriteBlock(value.c_str(),unsigned(value.size())+1);
}
bool ReadName(gpg::Stream& in,std::string& name) {
    name.clear();
    while (name.size()<=maxName) {
        int c=in.GetByte();
        if (c<0) return false;
        if (!c) return true;
        name.push_back(char(c));
    }
    return false;
}
bool Byte(gpg::Stream& out,unsigned value) {
    char byte=char(value);
    return value<=255 && out.WriteBlock(&byte,1);
}
} // namespace

// 0xa73b10 after opening the local stream. Two separate NUL-terminated
// fields precede the fixed 13 bytes of "Replay v1.9" and its line ending.
bool WriteReplayHeader(gpg::Stream& out,const std::string& name,const LaunchInfoNew& v) {
    unsigned left=maxTotal;
    auto blob=[&](const std::string& data) {
        if (data.size()>maxBlob || data.size()>left) return false;
        unsigned n=unsigned(data.size());
        left-=n;
        return out.WriteUInt32(n) && (!n || out.WriteBlock(data.data(),n));
    };
    if (v.mArmies.size()!=v.mTeamInfo.size() || v.mCommandSources.size()>255 ||
        v.mTeamInfo.size()>255 || !out.WriteBlock(version,sizeof(version)) ||
        !out.WriteBlock("\r\n",3) || !out.WriteBlock(format,sizeof(format)-1) ||
        !Name(out,name) || !out.WriteBlock("\r\n\032",4) ||
        !blob(v.mScenarioMods) || !blob(v.mScenarioInfo) ||
        !Byte(out,unsigned(v.mCommandSources.size()))) return false;
    for (auto& source:v.mCommandSources)
        if (!Name(out,source.mName) || !out.WriteUInt32(source.mId)) return false;
    if (!Byte(out,v.mUnknown88) || !Byte(out,unsigned(v.mTeamInfo.size()))) return false;
    for (unsigned i=0;i<v.mTeamInfo.size();++i) {
        if (!blob(v.mTeamInfo[i])) return false;
        auto& set=v.mArmies[i].mCommandSources;
        for (auto id=set.GetNext(~0u);id!=set.Max();id=set.GetNext(id))
            if (id>=255 || !Byte(out,id)) return false;
        if (!Byte(out,255)) return false;
    }
    return out.WriteUInt32(v.mRandomSeed);
}

// 0xa74540. Version and format are checked separately. The original reads
// both separator strings without comparing them. Reject incomplete fields.
bool ReadReplayHeader(gpg::Stream& in,ReplayHeader& header) {
    std::string field,name;
    char tag[sizeof(format)-1];
    if (!ReadName(in,field) || field!=version || !ReadName(in,field) ||
        in.ReadBlock(tag,sizeof(tag))!=sizeof(tag) || std::memcmp(tag,format,sizeof(tag)) ||
        !ReadName(in,name) || !ReadName(in,field)) return false;
    unsigned left=maxTotal;
    auto blob=[&](std::string& data) {
        unsigned n=0;
        if (!in.ReadUInt32(n) || n>maxBlob || n>left) return false;
        data.resize(n);
        left-=n;
        return !n || in.ReadBlock(data.data(),n)==n;
    };
    auto info=std::make_unique<LaunchInfoNew>();
    auto& v=*info;
    uint8_t count,cheats;
    if (!blob(v.mScenarioMods) || !blob(v.mScenarioInfo) || !in.ReadUInt8(count))
        return false;
    BVIntSet sources;
    ResizeLaunchCommandSources(v.mCommandSources,count);
    for (unsigned i=0;i<count;++i) {
        auto& source=v.mCommandSources[i];
        source.mIndex=i;
        if (!ReadName(in,source.mName) || !in.ReadUInt32(source.mId)) return false;
        sources.Add(i);
    }
    if (!in.ReadUInt8(cheats) || !in.ReadUInt8(count)) return false;
    v.mUnknown88=cheats!=0;
    v.mArmies.resize(count);
    v.mTeamInfo.resize(count);
    for (unsigned i=0;i<count;++i) {
        if (!blob(v.mTeamInfo[i])) return false;
        for (unsigned n=0;;++n) {
            uint8_t id;
            if (n>255 || !in.ReadUInt8(id)) return false;
            if (id==255) break;
            v.mArmies[i].mCommandSources.Add(id);
        }
    }
    if (!in.ReadUInt32(v.mRandomSeed)) return false;
    v.mUnknown68=-1;
    header.mName=std::move(name);
    header.mInfo=std::move(info);
    header.mSources=sources;
    return true;
}
} // namespace Moho
