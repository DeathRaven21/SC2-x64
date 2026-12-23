#pragma once
#include "MohoApp.h"
#include "DiskBootstrap.h"
#include "gpg/Log.h"
#include <ostream>
#include <string>

namespace Moho {

// 0x13b6120. CScApp uses this implementation of its +0x08 virtual and
// supplies the launcher callbacks. The command line is borrowed by the VFS
// and must outlive its mounts. File output is a launcher policy.
class IWinApp : public AppLauncher {
public:
    using OpenLog=std::unique_ptr<std::ostream> (*)(const char*,std::ios::openmode);

    IWinApp(const CommandLine& command,ResourceManager& resources,
            DiskBootstrapServices disk,OpenLog openLog,
            const char* programName="",const char* className="");               // 0xca5040
    ~IWinApp() override=default;                                                 // 0xca4f70 / 0xca5000
    bool BlockSystemKeys() const override { return false; }                      // 0xca5030
    virtual bool Bootstrap();                                                  // 0x522ca0
    virtual bool DefaultHook04(std::uintptr_t,std::uintptr_t) const { return false; } // 0xca5020
    int exitCode=0;                                                            // +3c
    bool LoggingToStream() const { return mLog!=nullptr; }
    const CommandLine& Arguments() const { return mCommand; }
    const std::string& ProgramName() const { return mProgramName; }
    const std::string& ClassName() const { return mClassName; }
private:
    const CommandLine& mCommand;
    ResourceManager& mResources;
    DiskBootstrapServices mDisk;
    OpenLog mOpenLog;
    std::unique_ptr<gpg::StreamLogTarget> mLog;
    std::string mProgramName,mClassName;                                         // +04 / +20
};

} // namespace Moho
