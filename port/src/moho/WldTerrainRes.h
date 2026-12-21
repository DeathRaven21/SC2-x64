#pragma once
#include "STIMap.h"
#include <array>

namespace Moho {

// The view and the simulation map share the water levels and playable bounds.
// Other settings in the map's info section belong to the rendering resource.
class CWldTerrainRes {
public:
    using Parameters=std::array<float,9>;
    explicit CWldTerrainRes(STIMap& map) : mMap(map) {}
    const STIMap& Map() const { return mMap; }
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
    void SetWaterEnabled(bool enabled) { mMap.mWater=enabled; }               // 0xa96ae0
    void SetWaterElevation(float value) { mMap.mWaterElevation=value; }         // 0xa96af0
    void SetWaterLevel(unsigned i,float value) { mMap.mLevels.at(i)=value; }   // 0xa96b10..0xa96b50
    const gpg::Rect2i& PlayableArea() const { return mMap.PlayableArea(); }    // 0xa94be0
    void SetPlayableArea(gpg::Rect2i area) { mMap.SetPlayableArea(area); }     // 0xa96b70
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
    STIMap& mMap;
    gpg::Vector3 mSunDirection{};
    gpg::Vector4 mSunColor{},mShadowColor{};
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
};
} // namespace Moho
