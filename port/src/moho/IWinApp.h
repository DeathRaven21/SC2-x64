#pragma once
#include "MohoApp.h"
#include "DiskBootstrap.h"
#include "gpg/Log.h"
#include <ostream>

namespace Moho {

// 0x13b6120. CScApp uses this implementation of its +0x08 virtual and
// supplies the launcher callbacks. The command line is borrowed by the VFS
// and must outlive its mounts. File output is a launcher policy.
class IWinApp : public AppLauncher {
public:
    using OpenLog=std::unique_ptr<std::ostream> (*)(const char*,std::ios::openmode);

    IWinApp(const CommandLine& command,ResourceManager& resources,
            DiskBootstrapServices disk,OpenLog openLog);
    virtual bool Bootstrap();                                                  // 0x522ca0
    bool LoggingToStream() const { return mLog!=nullptr; }
private:
    const CommandLine& mCommand;
    ResourceManager& mResources;
    DiskBootstrapServices mDisk;
    OpenLog mOpenLog;
    std::unique_ptr<gpg::StreamLogTarget> mLog;
};

} // namespace Moho
