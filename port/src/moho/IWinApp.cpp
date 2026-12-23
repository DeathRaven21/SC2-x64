#include "IWinApp.h"
#include "CommandLine.h"
#include "Path.h"
#include "ResourceManager.h"
#include "ThreadDispatch.h"
#include "gpg/RType.h"

namespace Moho {

IWinApp::IWinApp(const CommandLine& command,ResourceManager& resources,
                 DiskBootstrapServices disk,OpenLog openLog,
                 const char* programName,const char* className)
    : mCommand(command),mResources(resources),mDisk(disk),mOpenLog(openLog),
      mProgramName(programName),mClassName(className) {
    mDisk.search.commandLine=&mCommand;
}

bool IWinApp::Bootstrap() {
    MainThreadDispatcher().RegisterCurrentThread();
    gpg::LOG_StartHistory();
    std::vector<std::string> args;
    if (mCommand.Find("/log",1,&args) && mOpenLog) {
        auto path=PATH_DefaultExtension(args.front().c_str(),"sclog");
        auto stream=mOpenLog(path.c_str(),std::ios::out|std::ios::trunc);
        if (stream && !stream->fail() && !mLog) {
            mLog=std::make_unique<gpg::StreamLogTarget>(stream.get(),
                gpg::StreamLogTarget::Attach|gpg::StreamLogTarget::OwnStream);
            stream.release();
        }
    }
    gpg::RTYPE_InitAll();
    mResources.Initialize();
    auto directory=DISK_LaunchDirectory(mDisk.commandText?mDisk.commandText():nullptr);
    return DISK_Initialize("GameDataPath.lua",directory.c_str(),mDisk);
}

} // namespace Moho
