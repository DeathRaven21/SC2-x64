#pragma once
#include "SimEconomy.h"

namespace Moho {
class Unit;

class CEconRequest final : public gpg::DListNode {
public:
    CEconRequest(CEconomy&,SEconValue);                                       // 0x8a5240
    CEconRequest(const CEconRequest&)=delete;
    ~CEconRequest() { Unlink(); }

    SEconValue Consume(SEconValue amount);                                   // 0x8a52d0
    float Fraction() const;                                                    // 0x79df7e, 0x79e008
    SEconValue Consume(float fraction);                                        // 0x7944f0

    friend struct SimEconomyArchive;
    SEconValue mRequested,mAvailable;                                         // +0x08, +0x14
private:
    CEconRequest()=default;                                                  // 0x8a5610
};

struct UnitEconomy {
    std::unique_ptr<CEconStorage> mStorage;                                   // +0x81c
    std::unique_ptr<CEconRequest> mRequest;                                   // +0x824
    float mConsumptionFraction=0;                                             // +0x828
    bool mConsumptionActive=false;                                            // +0x9a9
    bool mProductionActive=false;                                             // +0x9b4
};

void SetUnitConsumption(Unit&,bool active);                                   // 0x79dd50
void SetUnitProduction(Unit&,bool active);                                    // 0x79df00
void UpdateUnitEconomy(Unit&);                                                // 0x79df40
} // namespace Moho
