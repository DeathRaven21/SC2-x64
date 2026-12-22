#pragma once
#include "SimFrameQueue.h"
#include <functional>

struct lua_State;
namespace Moho {
struct CTaskStage;
struct MohoAppHost;
struct CommandGhostResources;
class SimSaveDriver;
class UserOrderContext;
class UserFrameReceiver;

// A player view consumes complete and partial simulation frames. The
// driver may signal pending work before the next frame is available.
class UserFramePump {
public:
    struct Source {
        std::function<bool()> pending;
        std::function<SimFrameQueue::Frame()> take;
    };

    UserFramePump(UserOrderContext& orders,UserFrameReceiver& frames,CTaskStage& tasks,
                  lua_State* shared=nullptr)
        : mOrders(orders),mFrames(frames),mTasks(tasks),mShared(shared) {}
    float Delay() const;
    unsigned Advance(float elapsed,SimSaveDriver&,MohoAppHost&,unsigned hoveredId=~0u,
                     CommandGhostResources* resources=nullptr);
    unsigned Advance(float elapsed,const Source&,unsigned hoveredId=~0u,
                     CommandGhostResources* resources=nullptr);                // 0xa8bcb0
private:
    struct Collection {
        lua_State* state=nullptr;
        unsigned baseline=0;
        bool Check(lua_State*);
    } mUserGC,mSharedGC;
    bool Held() const;
    UserOrderContext& mOrders;
    UserFrameReceiver& mFrames;
    CTaskStage& mTasks;
    lua_State* mShared;
};
} // namespace Moho
