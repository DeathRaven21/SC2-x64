#pragma once
#include "BackgroundTask.h"
#include "LuaBinder.h"
#include <functional>
#include <list>
#include <memory>
#include <string>

namespace Moho {
class ScriptState;
class RRuleGameRulesImpl;
class CWldMap;

struct WldSessionLoad {
    WldSessionLoad();
    WldSessionLoad(WldSessionLoad&&) noexcept;                                // 0xa7f190
    WldSessionLoad& operator=(WldSessionLoad&&) noexcept;
    ~WldSessionLoad();                                                        // 0xa7f110
    std::unique_ptr<ScriptState> script;
    std::unique_ptr<RRuleGameRulesImpl> rules;
    std::unique_ptr<CWldMap> map;
};

class IWldSessionLoader {
public:
    virtual void Activate()=0;
    virtual void Prefetch(const char* map,const std::string& mods,bool high)=0;
    virtual void Request(const char* map,const std::string& mods)=0;
    virtual bool Ready() const=0;
    virtual WldSessionLoad Take()=0;
    virtual void Update()=0;
    virtual void Shutdown()=0;
protected:
    ~IWldSessionLoader()=default;                                             // 0xa7ec00
};

class CWldSessionLoaderImpl final : public IWldSessionLoader {
public:
    using Work=std::function<bool(const std::string&,const std::string&,
                                  CBackgroundTaskControl&,WldSessionLoad&)>;
    struct Entry {
        Entry(const std::string&,const std::string&);                         // 0xa7ec20
        ~Entry();                                                             // 0xa7ee90
        std::string path,mods;
        bool discarded=false,ready=false;
        std::unique_ptr<CBackgroundTask> task;
        WldSessionLoad result;
    };
    using Queue=std::list<Entry>;
    explicit CWldSessionLoaderImpl(Work work={},bool interlocked=false);
    ~CWldSessionLoaderImpl();                                                 // 0xa7ed50
    static CWldSessionLoaderImpl& Get();                                      // 0xa7eca0
    void SetWorker(Work work,bool interlocked);
    void Activate() override;                                                 // 0xa7ef80
    void Prefetch(const char*,const std::string&,bool high) override;         // 0xa7ef90
    void Request(const char*,const std::string&) override;                    // 0xa7f010
    bool Ready() const override;                                              // 0xa7f060
    WldSessionLoad Take() override;                                           // 0xa7f0a0
    void Update() override;                                                   // 0xa7f1c0
    void Shutdown() override;                                                 // 0xa7edd0

    bool Active() const { return mActive; }
    bool Final() const { return mFinal; }
    bool Stopped() const { return mStopped; }
    const Queue& Requests() const { return mQueue; }
    const Entry* Selected() const { return mSelected; }
    const Entry* Running() const { return mRunning; }
private:
    Queue::iterator Locate(const char*,const std::string&);                   // 0xa7feb0
    Queue::iterator Remove(Queue::iterator);
    bool mActive=false,mFinal=false,mStopped=false;
    Queue mQueue;
    Entry* mSelected=nullptr;
    Entry* mRunning=nullptr;
    Work mWork;
    bool mInterlocked;
};

class PrefetchSessionBinding {
public:
    PrefetchSessionBinding(LuaInitGroups&,IWldSessionLoader&);
private:
    CScrLuaBinder mBinding;
};

} // namespace Moho
