#pragma once
#include "Frustum.h"
#include <memory>
#include <string>
#include <vector>

namespace Moho {
class RScmResource;

class CAniSkel {
public:
    struct Bone {
        std::string name;
        int parent=-1;
        draw::Pose local{{1,0,0,0},{}},bind{{1,0,0,0},{}},inverse{{1,0,0,0},{}};
        gpg::AxisAlignedBox bounds{};
        gpg::Sphere sphere{};
        float relativeRadius=0;
    };
    virtual ~CAniSkel()=default;
    const std::vector<Bone>& Bones() const { return mBones; }
    unsigned WeightedBoneCount() const { return mWeightedBones; }               // 0x5ed720
    int FindBone(const char* name) const;                                     // 0x5ed6a0
    std::vector<int> Children(int parent) const;                              // 0x5ed730

protected:
    CAniSkel();                                                               // 0x5ecfe0
    explicit CAniSkel(const RScmResource&);                                    // 0x5ecbf0

private:
    void ComputeBounds(const RScmResource&);                                  // 0x5ed170
    unsigned mWeightedBones=0;
    std::vector<Bone> mBones;
    std::vector<int> mByName;
};

class CAniResourceSkel final : public CAniSkel {
public:
    explicit CAniResourceSkel(const RScmResource&);                            // 0x5d6fa0
    std::string mName;
};

class CAniDefaultSkel final : public CAniSkel {};
std::shared_ptr<CAniSkel> DefaultSkel();                                      // 0x5edb80
} // namespace Moho
