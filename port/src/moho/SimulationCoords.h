#pragma once
#include "SimulationEnums.h"
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include <cstdint>
#include <cstdlib>

namespace Moho {
class STIMap;

struct SCoordsVec2 {
    float x,z;
    float X() const { return x; }                                              // 0x543f70
    float Z() const { return z; }                                              // 0x543f60
};

struct SOCellPos {
    std::int16_t x,z;
    std::int16_t X() const { return x; }                                       // 0x543f30
    std::int16_t Z() const { return z; }                                       // 0x543f20
    void Set(std::int16_t x0,std::int16_t z0) { x=x0; z=z0; }                 // 0x543f40
    void Clear() { Set(INT16_MIN,INT16_MIN); }                                  // 0x543fe0
    bool IsValid() const { return x!=INT16_MIN && z!=INT16_MIN; }             // 0x6ced60
    int ManhattanDistance(SOCellPos other) const {                            // 0x83a950
        return std::abs(int(x)-other.x)+std::abs(int(z)-other.z);
    }
    static const SOCellPos& Invalid();                                         // 0x541a30
    static SOCellPos FromCenter(SCoordsVec2,int sizeX,int sizeZ);              // 0x543f80
    static gpg::Rect2i Bounds(SCoordsVec2,int sizeX,int sizeZ);                // 0x541af0
    gpg::Vector3 Center(const STIMap&,int layers,int sizeX,int sizeZ) const;   // 0x541c40
};

struct SFootprint {
    std::uint8_t mSizeX,mSizeZ,mOccupancyCaps,mFlags;
    float mMaxSlope,mMinWaterDepth;
    // SpecFootprints writes MaxWaterDepth at +12 (0x5ad3b4). The ordinary
    // footprint serializer and reflected fields omit this final scalar.
    float mMaxWaterDepth;

    std::uint8_t MaxDimension() const { return mSizeX>mSizeZ?mSizeX:mSizeZ; } // 0x63d5c0
    bool SameBytes(const SFootprint&) const;                                   // 0x541a60
    gpg::Rect2i Bounds(SOCellPos) const;                                       // 0x541ad0
    gpg::Rect2i Bounds(SCoordsVec2) const;                                     // 0x541b60
    gpg::Vector3 Center(const STIMap&,SOCellPos) const;                        // 0x541cf0
    gpg::Vector3 Position(const STIMap&,SCoordsVec2) const;                    // 0x541d20
    gpg::Vector3 Snap(const STIMap&,SCoordsVec2,int layers=LAYER_None) const;  // 0x541db0
};
static_assert(sizeof(SCoordsVec2)==8 && sizeof(SOCellPos)==4 && sizeof(SFootprint)==16);
} // namespace Moho
