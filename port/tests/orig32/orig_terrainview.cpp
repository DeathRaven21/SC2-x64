#include "bdf.h"
#include "camera.h"
#include "geometree.h"
#include "terrain_asset.h"
#include <windows.h>

namespace terrainview {
using camera32::Camera;
using Buffer=geo32::Buffer<geo32::Range>;

struct View : Asset {
    // Culling only needs three flags. terrainupload checks the full shader setup.
    using Asset::Asset;
    static const char* Text(U p,const char* fallback="") {
        auto* text=reinterpret_cast<const char*>(p);
        return text && *text?text:fallback;
    }
    static bool Same(const char* a,const char* b) {
        return !Call(0xf05a6b,{},{P(a),P(b)});
    }
    void Describe() {
        Print(count);Print(gpu[1]);Print(gpu[3]);
        Print(Digest(reinterpret_cast<void*>(gpu[2]),32*gpu[1]));
        Print(Digest(reinterpret_cast<void*>(gpu[4]),4*gpu[3]));
        Print(U(preloads.size()));
        for (auto& path:preloads) Trace(path.c_str());
        for (U i=0;i<count;++i) {
            U tree=header[2]+i*108;
            auto* src=reinterpret_cast<const U*>(tree);
            Check(src[5]==gpu[2] && src[6]==32 && src[7]==gpu[4]);
            Print(Call(0xa12cd0,{tree}));Print(Call(0xa12ce0,{tree}));
            Print(*reinterpret_cast<const Vector3*>(tree+96));
            auto* root=reinterpret_cast<const geo32::Node*>(Call(0xa12d10,{tree}));
            Print(root->box);Print(root->triangles);
            const auto* data=reinterpret_cast<const U*>(header[4]+i*84);
            auto* active=reinterpret_cast<uint8_t*>(instance[2]+0x528*i);
            Check(*reinterpret_cast<U*>(active)==P(data));
            auto* technique=Text(data[2],"Terrain");
            Trace(Text(data[0]));Trace(Text(data[1],"/effects/terrain.hlsl"));Trace(technique);
            Trace(Text(data[5],"TerrainOpaqueState"));Print(data[6]);Print(data[7]);
            Print(data[3]);
            for (U j=0;j<data[3];++j) {
                auto* pair=reinterpret_cast<const U*>(data[4]+8*j);
                Trace(Text(pair[0]));Trace(Text(pair[1]));
                if (Same(Text(pair[0]),"INFINITE_DISTANCE")) active[0x6b]=1;
                if (Same(Text(pair[0]),"REFLECT")) active[0x6c]=1;
            }
            for (U j=8;j<21;++j) Trace(Text(data[j]));
            active[0x6a]=Same(technique,"Water");
            if (active[0x6a] && !data[3]) active[0x6c]=1;
            for (U fn:{0xa12d40,0xa12d50,0xa12d60}) Print(Call(fn,{P(active)})&255);
        }
    }
    bool Cull(Camera& camera,Vector3 origin,unsigned view,bool& reflect) {
        return Call(0xa13560,{0,P(instance)},{P(&camera),P(&origin),view,P(&reflect)})&255;
    }
    void TraceViews() const {
        for (U i=0;i<count;++i) for (U slot:{3,4}) {
            const auto& v=reinterpret_cast<const Buffer*>(instance[slot])[i];
            Print(v.size());
            for (auto* p=v.first;p!=v.last;++p) Print(*p);
        }
    }
};
} // namespace terrainview

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    if (!OrigTlsBlock()) return 4;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x1097ec0,0x1098040,0x1098090,0x1098220}) Call(f);
    int rc=terrainview::Run<terrainview::View,camera32::Camera>(argc,argv);
    FreeLibrary(dll);
    return rc;
}
