#pragma once
#include "gpg/Collision.h"
#include "gpg/Rect.h"
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct lua_State;
namespace gpg { class Bdf; class BdfIO; }

namespace Moho {
class HeightMap;
class CommandLine;
class IResources;
class RUnitBlueprint;
struct SCoordsVec2;
struct SFootprint;
struct SOCellPos;

struct BuildSite {
    gpg::Vector3 position;
    int layers;
};
class LuaObject;
namespace draw { struct Geometree; struct Ray; }

struct SurfaceContact {
    enum Kind : int { Terrain=1,Plane=3 };
    float time,reserved;
    int kind;
};

bool HasCoordinates(gpg::Vector3);                                              // 0x629160
gpg::Vector3 IntersectPlane(const draw::Ray&,const gpg::Plane&,
                            SurfaceContact* contact=nullptr);                  // 0x629040

// The simulation map owns its height samples when constructed from dimensions
// or a BDF. A view constructed from an existing HeightMap borrows it.
class STIMap {
    friend class CWldTerrainRes;
public:
    explicit STIMap(const HeightMap& heights);
    STIMap(int width,int height);                                                // 0x626fb0
    STIMap(const STIMap&);                                                       // 0x626e30
    STIMap& operator=(const STIMap&)=delete;
    ~STIMap();                                                                  // 0x627110
    const std::string& MapName() const { return mMapName; }
    void SetMapName(const char* name) { mMapName=name; }                       // 0xa84d60
    // Resolve the same two package members before leaving a running world.
    static bool HasTerrain(const char* mapName);
    static std::unique_ptr<STIMap> LoadTerrain(const char* mapName,gpg::BdfIO* files=nullptr);
    static std::unique_ptr<STIMap> FromHeightField(const gpg::Bdf&);
    bool ReadWater(const gpg::Bdf&);
    const auto& Cells() const { return mCells; }
    const auto& BlockingTable() const { return mBlocking; }
    std::size_t TypeCount() const;
    // Release the map before closing the VM that owns its definitions.
    bool LoadTerrainTypes(lua_State*);                                          // 0x627840
    void ReleaseTerrainTypes(lua_State*);
    const LuaObject* TerrainDefinition(std::uint8_t type) const;
    float WaterRatio() const;                                                  // 0x704230
    bool HasWater() const { return mWater; }
    const auto& WaterParameters() const { return mLevels; }
    const gpg::Rect2i& PlayableArea() const { return mPlayable; }
    bool SetPlayableArea(gpg::Rect2i area) const;                               // 0x627700
    std::uint8_t TerrainType(int x,int z) const;                                // 0x6277a0
    void SetTerrainType(int x,int z,std::uint8_t type) const;                   // 0x6277d0
    void SetTerrainTypeRect(gpg::Rect2i,std::uint8_t type) const;               // 0x89b040
    bool IsBlocking(int x,int z) const;                                         // 0x627800
    STIMap(const HeightMap&&)=delete;
    const HeightMap& Heights() const { return *mHeights; }
    // Queued frames retain the session's samples. A borrowed terrain
    // view has no owning reference that can be passed to another thread.
    std::shared_ptr<const HeightMap> SharedHeights() const { return mOwned; }  // 0x8736f0
    void FillHeights(gpg::Rect2i,float) const;
    void RefreshHeightRanges() const;                                         // 0x875232
    int Width() const;                                                          // 0x53b050
    int Height() const;                                                         // 0x53b060
    float TerrainSample(int x,int z) const;                                    // 0x624c30
    int FootprintLayers(SOCellPos,const SFootprint&) const;                     // 0x624c80
    int CellLayers(SOCellPos,const SFootprint&) const;                          // 0x624f90
    bool CheckSkirtEdges(const RUnitBlueprint&,gpg::Rect2f,float& low,float& high) const; // 0x625120
    bool CheckSkirt(const RUnitBlueprint&,gpg::Rect2f,float& low,float& high) const;      // 0x625380
    bool CanBuild(const RUnitBlueprint&,const SFootprint&,SCoordsVec2,const IResources&,
                  BuildSite&,bool allowWater=false,const CommandLine* options=nullptr,
                  const gpg::Rect2f* resourceArea=nullptr) const;               // 0x6254d0, 0x625890
    gpg::Vector3 TraceHeightField(const draw::Ray&,SurfaceContact* =nullptr) const; // 0x626c80
    double TerrainHeight(float x,float z) const;                                 // 0x5418b0
    float SurfaceHeight(float x,float z) const;                                  // 0x5418d0
    double LayerHeight(float x,float z,int layers) const;                        // 0x541be0
    float WaterElevation() const { return mWater ? mWaterElevation : -10000.f; } // 0x5e4030, 0x5e4050
    gpg::AxisAlignedBox Bounds() const;                                         // 0x627200
    double UnitHeight(int layers,gpg::Vector3 pos,float offset) const;          // 0x5e41a0
    gpg::Vector3 TraceTerrain(const draw::Ray&,SurfaceContact* =nullptr) const; // 0x627260
    gpg::Vector3 TraceSurface(const draw::Ray&) const;                          // 0x627460
    gpg::Vector3 TraceHighest(const draw::Ray&) const;                          // 0x627500
    float TraceSurfaceAt(gpg::Vector3 pos) const;                               // 0x6275f0
    float HighestAt(gpg::Vector3 pos,float& terrain) const;                     // 0x627670
    float HighestAt(gpg::Vector3 pos) const;                                    // 0x6276c0
    // Geometry supplied by the caller stays borrowed, including on a copy.
    void SetGeometry(const draw::Geometree* tree) {
        if (tree!=mGeometry.get())
            mGeometry=std::shared_ptr<const draw::Geometree>(std::shared_ptr<void>{},tree);
    }
    void SetWater(bool enabled,float elevation) {
        mWater=enabled;
        mWaterElevation=elevation;
    }
private:
    HeightMap& MutableHeights() const;
    static std::unique_ptr<STIMap> ReadHeightField(const gpg::Bdf&);
    bool TraceGeometry(const draw::Ray&,gpg::Vector3& hit) const;
    bool Contains(int x,int z) const;
    mutable std::shared_ptr<HeightMap> mOwned;
    mutable const HeightMap* mHeights;
    mutable gpg::Rect2i mPlayable;                                               // +0x08
    std::vector<LuaObject> mTypes;                                              // +0x18
    mutable std::vector<std::uint8_t> mCells;                                   // +0x1428
    std::array<bool,256> mBlocking{};                                           // +0x1434
    bool mWater=false;                                                         // +0x1534
    float mWaterElevation=0;                                                   // +0x1538
    std::array<float,4> mLevels{-1,0,0,0};                                      // +0x153c
    // An imported tree keeps its vertex and index buffers alive across map copies.
    std::shared_ptr<const draw::Geometree> mGeometry;                            // +0x1570 -> +4 -> +0x14
    std::string mMapName;                                                      // +0x154c
};

} // namespace Moho
