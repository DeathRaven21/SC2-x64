#pragma once
#include "SimArmy.h"
#include <memory>

namespace Moho {
struct ArmyLaunchInfo;
// Concrete vtable 0x137c9bc. The default constructor is also used when
// the archive allocates an army before restoring its simulation links.
class CArmyImpl final : public SimArmy {
public:
    static std::unique_ptr<CArmyImpl> Create(Sim&,unsigned index,
        const ArmyLaunchInfo&,const LuaObject& setup,const LuaObject& options,bool focus); // 0x80be40
    CArmyImpl();                                                              // 0x80bec0
    ~CArmyImpl() override;                                                    // 0x80e130
    CArmyImpl(const CArmyImpl&)=delete;
    CArmyImpl& operator=(const CArmyImpl&)=delete;
    static void RegisterReflection();
    static void RegisterArchive();
private:
    struct Archive;
public:

    Sim* GetSim() const override { return mSim; }                              // 0x80b640
    void SetCreateArgument(const std::string& text) { mCreateArgument=text; }   // 0x80b670
    const char* GetCreateArgument() const override { return mCreateArgument.c_str(); } // 0x80b690
    CAiBrain* GetBrain() const override { return mBrain.get(); }                // 0x80b6c0
    CEconomy* GetEconomy() override { return mEconomy.get(); }                  // 0x80b6e0
    CArmyStats* GetStats() override { return mStats.get(); }                   // 0x80b7a0
    void PickStartPosition();                                                 // 0x80e460
    void SetFlag196(bool value) { mVariable.mUnknown10E=value; }               // 0x80b730
    bool Flag196() const { return mVariable.mUnknown10E; }                     // 0x80b740
    void SetFlag194(bool value) { mVariable.mUnknown10C=value; }               // 0x80b860
    void SetNoRushMinutes(float);                                             // 0x80bc20
    void SetNoRushRadius(float r) { mVariable.mUnknown170=r; }                 // 0x80bc40
    void SetNoRushOffset(float x,float y) { mVariable.mPoint174={x,y}; }       // 0x80bc60
    int LandPathCap() const { return mPathLand; }                              // 0x80bc80
    int SeaPathCap() const { return mPathSea; }                                // 0x80bc90
    int CombinedPathCap() const { return mPathBoth; }                          // 0x80bca0

    Sim* mSim=nullptr;                                                        // +0x268
    std::unique_ptr<CAiBrain> mBrain;
    std::unique_ptr<IAiReconDB> mReconOwner;
    std::unique_ptr<CEconomy> mEconomy;
    std::unique_ptr<CResearchQueue> mQueueOwner;
    std::unique_ptr<IResearchDispatch> mDispatchOwner;
    std::string mCreateArgument;                                              // +0x298
    std::unique_ptr<CArmyStats> mStats;                                        // +0x2b4
    std::unique_ptr<CInfluenceMap> mInfluenceOwner;
    int mPathLand=0,mPathSea=0,mPathBoth=0;                                  // +0x310..318
};
} // namespace Moho
