#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace Moho {
class CommandLine;
struct MohoAppHost;

struct SimWorker {
    virtual ~SimWorker()=default;
    virtual void Join()=0;
};

struct SimWorkerVersion {
    unsigned platform=0,major=0,minor=0;
    std::wstring servicePack;
};

// The host and its app and argument list outlive both driver workers.
// Launch schedules work on a separate worker and must not invoke it inline.
class SimWorkerHost {
public:
    using Work=std::function<void()>;
    SimWorkerHost(MohoAppHost& app,const CommandLine& arguments)
        : mApp(app),mArguments(arguments) {}
    virtual ~SimWorkerHost()=default;
    MohoAppHost& App() const { return mApp; }
    bool Option(const char* name) const;
    void ConfigureSimThread();                                                 // 0x86bc30..0x86be5f
    virtual std::unique_ptr<SimWorker> Launch(Work);                           // 0x86fd70
    virtual void NameThread(const char*);
    virtual void SetPriority(int priority);
    virtual void* CreateSignal(bool manualReset);
    virtual void SetSignal(void*,bool active);
    virtual void CloseSignal(void*) noexcept;
    virtual void WaitSignal(void*,unsigned milliseconds);
protected:
    virtual bool SystemVersion(SimWorkerVersion&);
    virtual std::uint32_t ProcessMask();
    virtual unsigned ProcessorCount();
    virtual bool ProcessorNode(unsigned processor,unsigned& node);
    virtual bool NodeMask(unsigned node,std::uint64_t& mask);
    virtual void PinThread(std::uint32_t bit);
private:
    void ConfigureAffinity();
    MohoAppHost& mApp;
    const CommandLine& mArguments;
};
} // namespace Moho
