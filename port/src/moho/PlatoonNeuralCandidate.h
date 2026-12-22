#pragma once
#include "EntitySet.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include "gpg/Geometry.h"
#include <algorithm>
#include <vector>

namespace Moho {
// 0x8e9430, 0x8e94a0. Each possible target point has its own copy of the
// network inputs, outputs, force statistics and units in range.
struct NeuralCandidate {
    gpg::Vector3 point{};
    std::vector<float> inputs,outputs,stats;
    UnitSet targets;

    NeuralCandidate()=default;
    NeuralCandidate(const NeuralCandidate& other)                             // 0x8e9e80
        : point(CopyPoint(other.point)),inputs(other.inputs),outputs(other.outputs),
          stats(other.stats),targets(other.targets) {}
    NeuralCandidate& operator=(const NeuralCandidate& other) {                // 0x8ea5b0, 0x8eb720
        if (&other!=this) {
            point=CopyPoint(other.point);
            inputs=other.inputs;
            outputs=other.outputs;
            stats=other.stats;
            targets=other.targets;
        }
        return *this;
    }
private:
    static gpg::Vector3 CopyPoint(const gpg::Vector3& p) {
        return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    }
};

using NeuralCandidates=std::vector<NeuralCandidate>;

inline void InsertNeuralCandidate(NeuralCandidates& choices,std::size_t index,
                                  const NeuralCandidate& value) {             // 0x8e97b0, 0x8e9a80
    if (index>choices.size()) throw std::out_of_range("neural candidate index");
    const auto n=SimVectorCount<0x68>(choices.size()+1);
    if (n<=choices.capacity()) {
        choices.insert(choices.begin()+index,value);
        return;
    }
    // Build on separate storage. The source can be inside choices, and an
    // exception during a nested array copy must leave the old list intact.
    NeuralCandidates next;
    const auto growth=choices.size()+choices.size()/2;
    next.reserve(growth<=0xffffffffu/0x68 ? std::max(growth,n):n);
    auto at=choices.begin()+index;
    next.insert(next.end(),choices.begin(),at);
    next.push_back(value);
    next.insert(next.end(),at,choices.end());
    choices.swap(next);
}
} // namespace Moho
