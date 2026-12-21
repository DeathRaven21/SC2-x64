#pragma once
#include "CommandDispatch.h"
#include "CommandQueue.h"
#include "DispatchMap.h"
#include <memory>
#include <vector>

namespace Moho {

// A normal child is attached to the parent's task thread by the factory.
// An immediate child has no parent and is adopted by the dispatcher's map.
class CommandTaskServices {
public:
    virtual ~CommandTaskServices()=default;
    virtual CCommandTask* CreateTask(CCommandTask* parent,Unit&,CUnitCommand&)=0; // 0x6d3f30
    virtual void BecameIdle(Unit&)=0;                                          // 0x79a620
    virtual void CommandAdded(Unit&)=0;                                        // 0x7a0c90
};

class IAiCommandDispatchImpl final : public CCommandTask, public IAiCommandDispatch,
                                    public Listener<EUnitCommandQueueStatus> {
public:
    IAiCommandDispatchImpl()=default;                                          // 0x6523d0
    explicit IAiCommandDispatchImpl(Unit&,CUnitCommandQueue* queue=nullptr);   // 0x651f20
    ~IAiCommandDispatchImpl() override;                                       // 0x652040
    int Execute() override;                                                    // 0x6520f0
    void Wake() override;                                                      // 0x652330
    void OnEvent(EUnitCommandQueueStatus) override;                            // 0x652350
    bool mIssued=false,mIdle=true;
    CUnitCommandQueue* mQueue=nullptr;
};

class IAiCommandILDispatchImpl final : public CCommandTask, public IAiCommandILDispatch {
public:
    IAiCommandILDispatchImpl()=default;                                        // 0x652cd0
    explicit IAiCommandILDispatchImpl(Unit&);                                 // 0x6528c0
    ~IAiCommandILDispatchImpl() override;                                     // 0x652a10
    int Execute() override;                                                    // 0x652ad0
    void Wake() override;                                                      // 0x652c30
    void PruneFinished();                                                     // 0x652d50
    void DetachAll() override;                                                // 0x652e50

    CUnitCommandIL* mQueue=nullptr;
    std::unique_ptr<CTaskStage> mStage;
    DispatchMap mTasks;
private:
    // DetachAll drops membership while the independent threads can still
    // run. Keep the corresponding unowned roots alive through stage teardown.
    std::vector<std::unique_ptr<CCommandTask>> mDetached;
};
} // namespace Moho
