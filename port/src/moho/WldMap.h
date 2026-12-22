#pragma once
#include "DiskWatchListener.h"
#include "MapPostProcess.h"
#include "MapProps.h"
#include "PrefetchSet.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Moho {
struct CVirtualFileSystem;
struct ID3DDeviceResources;
class CBackgroundTaskControl;
class CWldTerrainRes;

struct CWldProps {
    std::vector<SimInitialProp> mProps;
};

class CWldMap final : public CDiskWatchListener {
public:
    // The optional BDF reader is borrowed by the loader and disk notifications.
    explicit CWldMap(CDiskWatchHost* watch=nullptr,gpg::BdfIO* reader=nullptr); // 0xa84d90
    ~CWldMap() override;                                                       // 0xa84ed0
    static std::string Resolve(CVirtualFileSystem&,const char* name,const char* suffix); // 0xa853e0
    void Clear();
    bool LoadTerrain(CVirtualFileSystem&,const char* name,lua_State*,CBackgroundTaskControl&,
                     std::vector<std::string>& preloads);                      // 0xa854d0
    bool LoadProps(CVirtualFileSystem&,const char* name,CBackgroundTaskControl&); // 0xa85bf0
    bool PreloadTextures(std::vector<std::string>&,ID3DDeviceResources*,
                         const std::function<void(unsigned)>& wait={});         // 0xa7f5a0
    bool ReloadInfo();                                                        // 0xa850e0
    void OnDiskEvent(const SDiskWatchEvent&) override;                        // 0xa85380

    std::shared_ptr<CWldTerrainRes> mTerrain;                                  // +0x34
    std::shared_ptr<CWldProps> mProps;                                         // +0x3c
    std::string mPath;                                                         // +0x44
    std::vector<PrefetchHandleBase> mHandles;                                 // +0x60
    draw::post::MapSettings mPost;
private:
    gpg::BdfIO* mReader;
};

} // namespace Moho
