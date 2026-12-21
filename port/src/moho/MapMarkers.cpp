#include "AiMarker.h"
#include "Disk.h"
#include "DiskBdf.h"
#include "Path.h"
#include "MapSection.h"
#include "MapProps.h"
#include "../gpg/FloatMath.h"
#include <cstdint>
#include <cstring>

namespace Moho {
namespace {
struct Section : MapSection {
    float Coordinate(const std::uint8_t* p) const {
        float value;
        std::memcpy(&value,p,4);
        return gpg::LoadX87(value);
    }
};

STreeNode& EnsureNode(SGraphTree& tree,const AiMarker& marker) {               // 0x911ae0
    auto [it,created]=tree.mNodes.try_emplace(marker.mName);
    if (created) {                                                           // 0x911910,0x911c00
        it->second.mName=marker.mName;
        it->second.mPosition=marker.mPosition;
    }
    return it->second;
}

bool Populate(AiMarkerUtility& out,const Section& data) {                      // 0x913878
    if (data.size<28 || data.Read(data.base)!=4) return false;
    unsigned count=data.Read(data.base+12),graphs=data.Read(data.base+20);
    auto* markers=data.Array(data.base+16,count,36);
    auto* records=data.Array(data.base+24,graphs,12);
    if ((count && !markers) || (graphs && !records)) return false;
    for (unsigned i=0;i<count;++i,markers+=36) {
        auto* name=data.String(markers);
        if (!name) return false;
        out.Add(MARKERTYPE_All,{data.Coordinate(markers+20),data.Coordinate(markers+24),
                                data.Coordinate(markers+28)},name);
    }
    const auto& all=out.mMarkers.at(MARKERTYPE_All);
    for (unsigned i=0;i<graphs;++i,records+=12) {
        unsigned n=data.Read(records+4);
        if (!n) continue;                                                    // no empty trees
        auto* name=data.String(records);
        auto* edges=data.Array(records+8,n,8);
        if (!name || !edges) return false;
        auto [it,created]=out.mTrees.try_emplace(name);                        // 0x912490
        auto& tree=it->second;
        if (created) tree.mName=name;                                         // 0x911a30,0x912550
        for (unsigned k=0;k<n;++k,edges+=8) {
            unsigned a=data.Read(edges),b=data.Read(edges+4);
            if (a>=all.size() || b>=all.size()) return false;
            auto& first=EnsureNode(tree,all[a]);
            auto& second=EnsureNode(tree,all[b]);
            first.mAdjacent.push_back(all[b].mName);
            second.mAdjacent.push_back(all[a].mName);
            // Both endpoints also populate slot 8 in file order. Repeated
            // paths and self loops deliberately produce repeated markers.
            out.Add(MARKERTYPE_WaterMarker,all[a].mPosition,all[a].mName.c_str());
            out.Add(MARKERTYPE_WaterMarker,all[b].mPosition,all[b].mName.c_str());
        }
    }
    return true;
}
} // namespace

std::unique_ptr<AiMarkerUtility> AiMarkerUtility::Load(Sim& sim,const char* map,
                                                       gpg::BdfIO* io) {       // 0x9135e0
    return Load(sim,map,io,nullptr);
}

std::unique_ptr<AiMarkerUtility> AiMarkerUtility::Load(Sim& sim,const char* map,gpg::BdfIO* io,
                                                       std::vector<SimInitialProp>* props) {
    auto out=std::make_unique<AiMarkerUtility>(&sim);
    auto* fs=DISK_GetFileSystem();
    if (!fs || !map) return out;
    auto path=fs->Resolve((PATH_ChangeExtension(map,"mapobjs")+".bdf").c_str());
    if (path.empty()) return out;
    BasicBDFLoadInterface disk;
    gpg::Bdf file(io ? *io:disk);
    if (DISK_LoadBdf(file,path.c_str())!=gpg::Bdf::Ok || !file.Count()) return out;
    Section section{{file,file.Data(0),file.Size(0)}};
    if (props) ReadMapProps(section,*props);
    if (!Populate(*out,section))
        return std::make_unique<AiMarkerUtility>(&sim);
    return out;
}
} // namespace Moho
