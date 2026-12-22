#include "WldMap.h"
#include "BackgroundTask.h"
#include "D3DResources.h"
#include "Disk.h"
#include "DiskBdf.h"
#include "MeshRenderer.h"
#include "Path.h"
#include "WldTerrainRes.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>
#include <chrono>
#include <thread>

namespace Moho {
namespace {
bool Info(gpg::Bdf& file,const std::string& path) {
    std::int64_t ticks=0;
    unsigned bytes=0;
    if (file.Load(path.c_str(),ticks,bytes)!=gpg::Bdf::Ok ||
        !file.Count() || file.Size(0)<4) return false;
    MapSection section{file,file.Data(0),file.Size(0)};
    return section.Read(section.base)==17;
}
} // namespace

CWldMap::CWldMap(CDiskWatchHost* watch,gpg::BdfIO* reader)
    : CDiskWatchListener(nullptr,nullptr),mReader(reader) {
    if (watch) Listen(*watch);
}

CWldMap::~CWldMap() {
    StopListening();
    Clear();
}

std::string CWldMap::Resolve(CVirtualFileSystem& files,const char* name,const char* suffix) {
    auto path=PATH_ChangeExtension(name,suffix)+".bdf";
    return files.Resolve(path.c_str());
}

void CWldMap::Clear() {
    mTerrain.reset();                                                         // 0xa85e00
    mProps.reset();                                                           // 0xa85e80
}

bool CWldMap::ReloadInfo() {
    BasicBDFLoadInterface disk;
    gpg::Bdf info(mReader ? *mReader:disk);
    if (!Info(info,mPath) || !mTerrain || !mTerrain->HasMap()) return false;
    return mTerrain->ReadInfo(info) && mPost.Read(info);
}

void CWldMap::OnDiskEvent(const SDiskWatchEvent& event) {
    if (event.action!=3 ||
        gpg::STR_ToLower(event.path.c_str())!=gpg::STR_ToLower(mPath.c_str())) return;
    gpg::LOG_Printf("Reloading info.bdf: %s",event.path.c_str());
    ReloadInfo();
}

bool CWldMap::LoadTerrain(CVirtualFileSystem& files,const char* name,lua_State* script,
                          CBackgroundTaskControl& task,std::vector<std::string>& preloads) {
    task.Checkpoint();
    auto path=Resolve(files,name,"info");
    if (path.empty()) return false;
    mPath=path;
    Clear();
    BasicBDFLoadInterface disk;
    gpg::BdfIO& io=mReader ? *mReader:disk;
    gpg::Bdf info(io);
    if (!Info(info,path) || info.Size(0)<0x1fc) return false;

    mTerrain=CWldTerrainRes::Create();                                        // 0xa86000
    auto heights=Resolve(files,name,"hfield");
    auto collision=Resolve(files,name,"collision2");
    // The original ignores the return value at 0xa856b2 and proceeds to
    // +0x154c on the attached map. Missing height data leaves no such map.
    mTerrain->LoadTerrain(io,info,script,task,heights,collision);
    if (!mTerrain->HasMap()) return false;
    mTerrain->Map().SetMapName(name);
    MapSection section{info,info.Data(0),info.Size(0)};
    auto texture=[&](unsigned offset,const char* fallback) -> std::string {
        const char* value=section.String(section.base+offset);
        return value && *value ? value:fallback;
    };
    auto light=PATH_Directory(name,true)+"lighting/";
    draw::MeshRenderer::LightPaths names{
        texture(0xf0,"/textures/environment/defaultenvcube.dds"),
        texture(0xf8,"/textures/lights/Default_Light_Ramp.dds"),
        light+"pcloud_up.dds",light+"pcloud_down.dds"
    };
    draw::MeshRenderer::Get().SetLighting(files,names);
    if (!mPost.Read(info)) return false;
    preloads.push_back(names[0]);
    preloads.push_back(texture(0xf4,""));
    preloads.push_back(names[1]);
    preloads.push_back(mPost.paths[0]);
    preloads.push_back(mPost.paths[2]);
    preloads.push_back(names[2]);
    preloads.push_back(names[3]);
    auto mesh=Resolve(files,name,"terrain");
    if (!mesh.empty()) {
        if (!mTerrain->LoadMesh(io,mesh.c_str(),&preloads)) return false;
        auto decals=Resolve(files,name,"decals");
        if (decals.empty()) mTerrain->ResetDecals();
        else if (!mTerrain->LoadDecals(io,decals.c_str(),&preloads)) return false;
    }
    task.Checkpoint();
    return true;
}

bool CWldMap::PreloadTextures(std::vector<std::string>& names,ID3DDeviceResources* resources,
                              const std::function<void(unsigned)>& wait) {
    std::sort(names.begin(),names.end());
    mHandles.reserve(names.size());
    for (const auto& name:names) {
        if (gpg::STR_Trim(name.c_str()).empty()) continue;
        mHandles.push_back({resources ? resources->RequestTexture(name.c_str()):nullptr});
    }
    names.clear();
    while (!std::all_of(mHandles.begin(),mHandles.end(),
                        [](const PrefetchHandleBase& handle) { return handle.IsReady(); })) {
        if (wait) wait(33);
        else std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }
    return true;
}

bool CWldMap::LoadProps(CVirtualFileSystem& files,const char* name,CBackgroundTaskControl& task) {
    if (mPath.empty()) return false;
    task.Checkpoint();
    BasicBDFLoadInterface disk;
    gpg::BdfIO& io=mReader ? *mReader:disk;
    gpg::Bdf info(io);
    if (!Info(info,mPath)) return false;
    task.Checkpoint();
    mProps=std::shared_ptr<CWldProps>(new CWldProps);                           // 0xa87430,0xa86070
    auto path=Resolve(files,name,"mapobjs");
    if (path.empty()) return true;
    gpg::Bdf objects(io);
    if (DISK_LoadBdf(objects,path.c_str())!=gpg::Bdf::Ok || !objects.Count()) return false;
    MapSection data{objects,objects.Data(0),objects.Size(0)};
    return ReadMapProps(data,mProps->mProps);
}

} // namespace Moho
