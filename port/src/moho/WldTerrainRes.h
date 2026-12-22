#pragma once
#include "STIMap.h"
#include <array>
#include <list>
#include <string>
#include <utility>

namespace gpg { class BdfIO; }
namespace Moho {
class CBackgroundTaskControl;
class CameraList;
struct UserMeshSight;
class TerrainMesh;
struct ID3DDeviceResources;
struct ID3DTextureSheet;
namespace draw { class GroundDecalAtlas; class SkyDome; }

// The view and the simulation map share the water levels and playable bounds.
// Other settings in the map's info section belong to the rendering resource.
class CWldTerrainRes {
public:
    using Parameters=std::array<float,9>;
    using PendingAreas=std::list<gpg::Rect2i>;
    CWldTerrainRes();                                                          // 0xa94e50
    explicit CWldTerrainRes(STIMap& borrowed);
    ~CWldTerrainRes();                                                         // 0xa94fa0
    CWldTerrainRes(const CWldTerrainRes&)=delete;
    CWldTerrainRes& operator=(const CWldTerrainRes&)=delete;
    static std::unique_ptr<CWldTerrainRes> Create();                            // 0xa970c0
    bool HasMap() const { return mMap!=nullptr; }
    void SetMap(std::unique_ptr<STIMap>);
    STIMap& Map();
    const STIMap& Map() const;
    draw::SkyDome& Sky();                                                      // 0xa95160
    const draw::SkyDome& Sky() const;                                          // 0xa95150
    TerrainMesh* Mesh() const;                                                 // 0xa96ee0
    draw::GroundDecalAtlas* Decals() const;                                     // 0xa96ef0
    bool CreateTerrain(int width,int height,lua_State*,ID3DDeviceResources&); // 0xa96470
    bool LoadTerrain(gpg::BdfIO&,const gpg::Bdf& info,lua_State*,
                     CBackgroundTaskControl&,const std::string& heightPath,
                     const std::string& collisionPath);                       // 0xa95a80
    bool LoadMesh(gpg::BdfIO&,const char* path,
                  std::vector<std::string>* preloads=nullptr);                  // 0xa95e40
    void UnloadMesh();                                                         // 0xa950d0
    bool LoadDecals(gpg::BdfIO&,const char* path,
                    std::vector<std::string>* preloads=nullptr);                // 0xa95f20
    void UnloadDecals();                                                       // 0xa95110
    void ResetDecals();                                                        // 0xa960b0
    using EnvironmentNames=std::vector<std::pair<std::string,std::string>>;
    void SetEnvironment(ID3DDeviceResources&,const std::string& name,
                        const std::string& texture);                          // 0xa95170
    void RemoveEnvironment(const std::string& name);                           // 0xa95260
    std::shared_ptr<ID3DTextureSheet> Environment(const std::string& name) const; // 0xa952a0
    void ListEnvironments(EnvironmentNames&) const;                            // 0xa95360
    void ClearEnvironments();                                                  // 0xa954a0
    void QueueHeightChange(gpg::Rect2i);                                       // 0xa96150
    const PendingAreas& PendingHeights() const;                                // 0xa96140

    void ApplyHeightChanges(const HeightMap& source,const UserMeshSight&,
                            const CameraList&);                                // 0xa96190
    const HeightMap& Heights() const { return Map().Heights(); }                // 0xa94bd0
    std::array<float,2> HeightLimits(int x,int z,int lod) const;                // 0xa94c10
    gpg::AxisAlignedBox TileBounds(int x,int z,int lod) const;                 // 0xa94c60
    gpg::AxisAlignedBox Bounds() const;                                         // 0xa96880
    bool ReadInfo(const gpg::Bdf&);                                           // 0xa954e0
    void SetSunDirection(gpg::Vector3);                                       // 0xa96900
    gpg::Vector3 SunDirection() const { return mSunDirection; }               // 0xa968d0
    void SetSunColor(gpg::Vector4);                                           // 0xa96a40
    gpg::Vector4 SunColor() const { return mSunColor; }                       // 0xa96a10
    void SetShadowColor(gpg::Vector4);                                        // 0xa96aa0
    gpg::Vector4 ShadowColor() const { return mShadowColor; }                 // 0xa96a70
    float ParameterC4() const { return mParameterC4; }                         // 0xa96ad0
    const Parameters& ParametersA() const { return mA; }                       // 0xa96930
    const Parameters& ParametersB() const { return mB; }                       // 0xa969a0
    void SetParametersA(const Parameters&);                                   // 0xa96940
    void SetParametersB(const Parameters&);                                   // 0xa969b0
    void SetWaterEnabled(bool enabled) { Map().mWater=enabled; }               // 0xa96ae0
    void SetWaterElevation(float value) { Map().mWaterElevation=value; }         // 0xa96af0
    void SetWaterLevel(unsigned i,float value) { Map().mLevels.at(i)=value; }   // 0xa96b10..0xa96b50
    const gpg::Rect2i& PlayableArea() const { return Map().PlayableArea(); }    // 0xa94be0
    void SetPlayableArea(gpg::Rect2i area) { Map().SetPlayableArea(area); }     // 0xa96b70
    bool InPlayableArea(gpg::Vector3 point) const;                            // 0xa96b80

    // Shader registers c13..c18 hold scroll xy and tile scale for two
    // diffuse and four normal maps. The remaining water constants occupy c19..c24.
    gpg::Vector3 WaterMovement(unsigned i) const { return mMovement.at(i); }  // 0xa96bd0..0xa96cc0
    gpg::Vector4 WaterColor() const { return mWaterColor; }                    // 0xa96cf0
    gpg::Vector4 WaterScales() const { return mWaterScales; }                  // 0xa96d20
    gpg::Vector4 WaterLighting() const { return mWaterLighting; }              // 0xa96d50
    gpg::Vector4 WaterDepth() const { return mWaterDepth; }                    // 0xa96d80
    gpg::Vector3 WaterWhiteCap() const { return mWaterWhiteCap; }              // 0xa96db0
    gpg::Vector4 WaterWaves() const { return mWaterWaves; }                    // 0xa96de0
    bool Flag(unsigned i) const { return mFlags.at(i); }                      // 0xa96e10..0xa96e30
    gpg::Vector3 PointCloudPos() const { return mPointCloudPos; }             // 0xa96e40
    gpg::Vector3 PointCloudScale() const { return mPointCloudScale; }         // 0xa96e70
    float Parameter1D0() const { return mParameter1D0; }                       // 0xa96ea0
    gpg::Vector3 WindDirection() const { return mWindDirection; }             // 0xa96eb0
private:
    void UpdateSkyBounds();
    STIMap* mMap=nullptr;
    gpg::Vector3 mSunDirection{.707f,.707f,0};
    gpg::Vector4 mSunColor{1,1,1,1},mShadowColor{.7f,.7f,.75f,1};
    float mParameterC4=0;
    Parameters mA{},mB{};
    std::array<gpg::Vector3,6> mMovement{};
    gpg::Vector4 mWaterColor{},mWaterScales{},mWaterLighting{},mWaterDepth{};
    gpg::Vector3 mWaterWhiteCap{};
    gpg::Vector4 mWaterWaves{};
    std::array<bool,3> mFlags{};
    gpg::Vector3 mPointCloudPos{},mPointCloudScale{};
    float mParameter1D0=0;
    gpg::Vector3 mWindDirection{};
    struct State;
    std::unique_ptr<State> mState;
};
} // namespace Moho
