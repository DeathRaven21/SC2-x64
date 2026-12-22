#pragma once
#include "UserMesh.h"

namespace Moho::draw {
class TerrainLights;

// Inputs borrow the updated per-unit meshes for this player frame. The
// selected LOD identifies the shared geometry and material set.
struct UnitQueue {
    struct Object {
        UserMesh* mesh=nullptr;
        const RMeshBlueprint* blueprint=nullptr;
        bool animated=true;
        int textureSet=0;
        unsigned primaryColor=0xffffffff,secondaryColor=0xffffffff;
    };
    struct Key {
        int sortOrder=0;
        bool animated=false;
        const RMeshBlueprintLOD* lod=nullptr;
        unsigned lights=0;
        int textureSet=0;
        unsigned primaryColor=0,secondaryColor=0;
        int water=0; // bit 0 below, bit 1 above
        bool operator<(const Key&) const;                                     // 0x9d9a20
    };
    struct Entry {
        Key key;
        UserMesh* mesh;
        bool operator<(const Entry& other) const { return key<other.key; }
    };
    struct Group {
        Key key;
        std::vector<const UserMesh*> models;
    };
    struct Pass {
        using Span=std::pair<std::size_t,std::size_t>;
        std::vector<Entry> entries;
        std::vector<Span> spans;
        unsigned count=0;
        Entry& InsertEntry(std::size_t at,Entry);                             // 0x9e4950, 0x9e5530
        void InsertSpan(std::size_t at,Span);                                 // 0x9e5d80
        void Clear() { entries.clear(); count=0; spans.clear(); }             // 0x9e21a0
    };
    std::vector<Group> groups;

    // Pass zero evaluates nearby lights. Pass two also checks reflection.
    void Build(const std::vector<Object>&,unsigned pass,float waterHeight,
               const TerrainLights* lights=nullptr);
    void Build(const std::vector<Object>&,unsigned pass,float waterHeight,
               const TerrainLights*,Pass&);                                    // 0x9e1d60
};
} // namespace Moho::draw
