#include "D3DDevice.h"
#include "EngineStats.h"

namespace Moho {
namespace {
// The reset and increment paths each maintain their own cached addresses.
// Changing an existing counter's mode after its first lookup must persist.
struct Counter {
    const char* path;
    StatItem* item = nullptr;
    std::uint64_t generation = 0;

    // The caller holds the statistics tree mutex through the atomic update.
    StatItem& Get(EngineStats& stats, int* firstMode = nullptr) {
        if (!item || generation != stats.mRemovalGeneration) {
            bool created = false;
            item = stats.FindUnlocked(path,true,&created);                       // 0x436020
            if (created) item->SetType(2);                                      // 0x436820
            int oldMode = item->mMode.exchange(0);
            if (firstMode) *firstMode = oldMode;
            generation = stats.mRemovalGeneration;
        }
        return *item;
    }
};

Counter reset[]{                                                                // 0x18f7928
    {"Render_PresentCount"}, {"Render_PrimitiveCount"}, {"Render_VertexCount"},
    {"Render_DrawPrimCalls"}, {"Render_UnitPrimitiveCount"}, {"Render_UnitVertexCount"},
    {"Render_QuadBatchCount"}, {"Render_TextBatchCount"}, {"Render_FlatDecals"}, {"Render_Decals"}
};
Counter primitives{"Render_PrimitiveCount"}, unitPrimitives{"Render_UnitPrimitiveCount"};
Counter vertices{"Render_VertexCount"}, unitVertices{"Render_UnitVertexCount"};
Counter quads{"Render_QuadBatchCount"}, text{"Render_TextBatchCount"};
Counter presents{"Render_PresentCount"};                                          // 0x18f796c

int Increment(Counter& total, int delta, Counter* unit = nullptr) {
    auto& stats = EngineStats::Get();
    std::unique_lock guard(stats.mMutex);
    int result = total.Get(stats).mValue.fetch_add(delta);
    // The first unit lookup replaces EAX with the previous mode. Further
    // updates leave the old total in EAX while the second XADD uses EDI.
    if (unit) unit->Get(stats,&result).Add(delta);
    return result;
}
} // namespace

void CD3DDevice::ResetCounters() {                                               // 0x431ec0
    auto& stats = EngineStats::Get();
    std::unique_lock guard(stats.mMutex);
    for (auto& counter : reset) counter.Get(stats).mValue.exchange(0);
}
int CD3DDevice::AddPrimitives(int delta, bool unit) {                             // 0x4321e0
    return Increment(primitives,delta,unit ? &unitPrimitives : nullptr);
}
int CD3DDevice::AddVertices(int delta, bool unit) {                               // 0x432260
    return Increment(vertices,delta,unit ? &unitVertices : nullptr);
}
int CD3DDevice::AddQuadBatches(int delta) { return Increment(quads,delta); }      // 0x4322e0
int CD3DDevice::AddTextBatches(int delta) { return Increment(text,delta); }       // 0x432320
void CD3DDevice::CountPresent() { Increment(presents,1); }                        // 0x434126

} // namespace Moho
