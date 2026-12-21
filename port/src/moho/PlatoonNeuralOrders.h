#pragma once
#include "PlatoonTarget.h"
#include "gpg/Geometry.h"
#include <string>
#include <vector>

namespace Moho {
class AiSkirmishStrategicManager;

// Values at the action dispatch table 0x8e5278.
enum class NeuralAirAction : int {
    LowestHealth,Nearest,HighestCost,Production,Shield,Commander,
    Defense,Structure,MobileAir,MobileSurface,Engineer,AntiAir
};

struct NeuralPlatoonOrders {
    struct Selection {
        PlatoonTargetMetric metric;
        const char* filter;
    };
    bool Acquire(CPlatoon&,Selection);
    void Issue(CPlatoon&,Selection,bool stopFirst);

    gpg::Vector3 mOrigin{};
    float mSearchRadius=0;
    ScopedWeakPtr<Unit> mTarget;
    EntityCategory mCategory;
};

// Saved by each of the three plans. Their uses in the live controller
// are still unknown. The extra word at +0x74 shifts the land fields.
struct NeuralPlanFields {
    gpg::Vector3 mPoint50{};
    std::vector<std::string> mStrings;                                        // +0x74 or +0x78
    float mUnknownB0=0;                                                       // +0xb0 or +0xb8
};

struct NeuralAirOrders : NeuralPlatoonOrders {
    NeuralAirOrders()=default;
    explicit NeuralAirOrders(CPlatoon&);                                      // 0x8e5520
    bool Acquire(CPlatoon&,NeuralAirAction);
    void Issue(CPlatoon&,NeuralAirAction);

    AiSkirmishStrategicManager* mStrategy=nullptr;                           // +0x40
    float mRadius=75.f;                                                      // +0x98
    float mAggressiveness=1.f;                                                // +0xb8
    std::string mName;                                                       // +0xc4
    int mMode=0;                                                             // +0xe0
    UnitSet mUnits;                                                          // +0x128
    EntityCategory mAll;                                                     // +0x180
};
} // namespace Moho
