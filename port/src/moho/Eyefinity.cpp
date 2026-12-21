#include "Eyefinity.h"
#include "CommandLine.h"
#include "gpg/Log.h"
#include <cstdint>
#include <cstdlib>
#include <limits>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace Moho {
namespace {
using namespace adl;
class WinDisplays final : public DisplayDriver {
public:
    bool DisplayFlags(unsigned index,unsigned& flags) override {
        DISPLAY_DEVICEW info{};
        info.cb=sizeof info;
        if (!EnumDisplayDevicesW(nullptr,index,&info,0)) return false;
        flags=info.StateFlags;
        return true;
    }
    Module Load(const wchar_t* name) override {
        return LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    }
    Entry Lookup(Module module,const char* name) override {
        return reinterpret_cast<Entry>(GetProcAddress(static_cast<HMODULE>(module),name));
    }
    void Unload(Module module) override { FreeLibrary(static_cast<HMODULE>(module)); }
};
DisplayDriver& WindowsDriver() {
    static WinDisplays driver;
    return driver;
}
void* __stdcall AllocateData(int n) { return n>0 ? std::malloc(n) : nullptr; } // 0x538c20

// All arrays returned by ADL use the callback passed to Control_Create.
template<class T>
struct Records {
    T* data=nullptr;
    int n=0;
    Records()=default;
    Records(const Records&)=delete;
    ~Records() { Reset(); }
    void Reset() { std::free(data); data=nullptr; n=0; }                         // 0x538c30
    template<class Predicate> const T* Find(Predicate matches) const {
        if (data) for (int i=0;i<n;++i) if (matches(data[i])) return data+i;
        return nullptr;
    }
};
struct Session {
    DisplayDriver& driver;
    DisplayDriver::Module module;
    int (*destroy)()=nullptr;
    ~Session() {
        if (destroy) destroy();
        if (module) driver.Unload(module);
    }
    template<class Signature> Signature* Function(const char* name) {
        return reinterpret_cast<Signature*>(driver.Lookup(module,name));
    }
};
int PreferredColumn(int columns) {
    if (columns==3 || columns==4) return 1;
    if (columns==5 || columns==6) return 2;
    return 0;
}
int VisibleOrigin(int cell,int cells,int total,int dimension,int visible) {
    if (!cell) return 0;
    if (cell==cells-1) return total-visible;
    return cell*dimension+(dimension-visible)/2;
}
} // namespace

Eyefinity::Eyefinity(DisplayDriver* driver) : mDriver(driver ? *driver : WindowsDriver()) {}
Eyefinity& GetEyefinity() {
    static Eyefinity state;
    return state;
}

void Eyefinity::Reset() {
    mEnabled=mSupported=false;
    mIndex=Unassigned;
    mCount=0;
    mGrid={};
    std::vector<EyefinityPanel>().swap(mPanels);
    mMainX=mMainY=mWidth=mHeight=0;
}

bool Eyefinity::Query(int index,EyefinityGrid& grid,int& count,std::vector<EyefinityPanel>& panels) {
    Session library{mDriver,mDriver.Load(L"atiadlxx.dll")};
    if (!library.module) library.module=mDriver.Load(L"atiadlxy.dll");
    if (!library.module) return false;
    auto create=library.Function<int(Allocate,int)>("ADL_Main_Control_Create");
    auto destroy=library.Function<int()>("ADL_Main_Control_Destroy");
    auto number=library.Function<int(int*)>("ADL_Adapter_NumberOfAdapters_Get");
    auto info=library.Function<int(Adapter*,int)>("ADL_Adapter_AdapterInfo_Get");
    auto lookup=library.Function<int(int,int,Target*,int*)>("ADL_Display_SLSMapIndex_Get");
    auto config=library.Function<int(int,int,Map*,int*,GridTarget**,int*,NativeMode**,
                         int*,BezelMode**,int*,BezelMode**,int*,Offset**,int)>("ADL_Display_SLSMapConfig_Get");
    auto modes=library.Function<int(int,int,int*,Mode**)>("ADL_Display_Modes_Get");
    auto mapping=library.Function<int(int,int*,void**,int*,Target**,int)>("ADL_Display_DisplayMapConfig_Get");
    if (!create || !destroy || !number || !info || !lookup || !config || !modes || !mapping) return false;
    if (create(AllocateData,1)) return false;
    library.destroy=destroy;

    Records<Adapter> adapters;
    if (number(&adapters.n) || adapters.n<=0 ||
        adapters.n>std::numeric_limits<int>::max()/int(sizeof(Adapter))) return false;
    adapters.data=static_cast<Adapter*>(std::calloc(adapters.n,sizeof(Adapter)));
    if (!adapters.data || info(adapters.data,adapters.n*int(sizeof(Adapter)))) return false;
    const auto* selected=adapters.Find([&](const auto& a){return a.osDisplay==index && a.present && a.exists;});
    if (!selected) return true;

    auto failure=[&] {
        std::vector<EyefinityPanel>().swap(panels);                               // 0x538c50
        count=grid.enabled=0;
        return false;
    };
    const int id=selected->index;
    Records<Target> targets;
    Records<void> maps;
    if (mapping(id,&maps.n,&maps.data,&targets.n,&targets.data,1)) return failure();
    if (targets.n<2) return true;
    if (!targets.data) return failure();
    int sls=0;
    if (lookup(id,targets.n,targets.data,&sls)) return true;

    Map map{};
    Records<Offset> offsets;
    Records<BezelMode> temporary,bezel;
    Records<NativeMode> native;
    Records<GridTarget> positions;
    if (config(id,sls,&map,&positions.n,&positions.data,&native.n,&native.data,
               &bezel.n,&bezel.data,&temporary.n,&temporary.data,&offsets.n,&offsets.data,2)) return failure();
    // The original indexes two 32-bit masks with one bit per target.
    if (map.rows<=0 || map.columns<=0 || targets.n>32 ||
        std::int64_t(map.rows)*map.columns!=targets.n) return failure();
    const int preferred=PreferredColumn(map.columns);
    auto position=[&](int display) {
        return positions.Find([&](auto& p){return p.display==display;});
    };
    auto place=[&](EyefinityPanel& p,const GridTarget& t,int w,int h) {
        p.column=t.column; p.row=t.row;
        p.width=w; p.height=h;
        p.x=int(unsigned(w)*t.column); p.y=int(unsigned(h)*t.row);
        if (p.column==preferred && p.row==map.rows-1) p.preferred=1;
    };
    auto visible=[](EyefinityPanel& p) {
        p.visibleX=p.x; p.visibleY=p.y;
        p.visibleWidth=p.width; p.visibleHeight=p.height;
    };

    Records<Mode> current;
    unsigned matched=0,failed=0;
    bool rotated=false,compensated=false;
    int width=0,height=0;
    const BezelMode* compensatedMode=nullptr;
    for (int i=0;i<targets.n;++i) {
        current.Reset();
        const int display=targets.data[i].display;
        if (modes(id,display,&current.n,&current.data) || !current.data || current.n<=0) {
            failed|=1u<<i;
            continue;
        }
        const auto& m=*current.data;
        auto fits=[&](auto& mode){return mode.width==m.width && mode.height==m.height;};
        if (!native.Find(fits)) {
            const auto* match=bezel.Find(fits);
            if (!match) continue;
            compensatedMode=match;
            compensated=true;
        }
        matched|=1u<<i;
        if (panels.size()<unsigned(targets.n)) panels.resize(targets.n);
        const auto* pos=position(display);
        if (!pos) return failure();
        auto& p=panels[i];
        width=m.width;
        height=m.height;
        if (m.rotation!=0 && m.rotation!=180) rotated=true;
        place(p,*pos,(rotated?height:width)/map.columns,(rotated?width:height)/map.rows);
        if (compensated) {
            auto offset=offsets.Find([&](auto& o){
                return o.display==display && o.index==compensatedMode->index;
            });
            if (!offset) return failure();
            p.visibleX=offset->x; p.visibleY=offset->y;
            p.visibleWidth=offset->width; p.visibleHeight=offset->height;
        } else visible(p);
    }
    count=targets.n;
    if (!matched) return true;
    grid.enabled=1;
    grid.columns=map.columns; grid.rows=map.rows;
    grid.width=rotated ? height : width;
    grid.height=rotated ? width : height;
    if (compensated) grid.bezel=1;
    if (failed) {
        // Fallback is taken only when Modes_Get failed. A mode with a
        // different resolution still counts as an answered query.
        const auto& reference=panels[__builtin_ctz(~failed)];
        for (int i=0;i<count;++i) if (failed&(1u<<i)) {
            const auto* pos=position(targets.data[i].display);
            if (!pos) return failure();
            auto& p=panels[i];
            place(p,*pos,reference.width,reference.height);
            if (compensated) {
                p.visibleWidth=reference.visibleWidth;
                p.visibleHeight=reference.visibleHeight;
                p.visibleX=VisibleOrigin(p.column,map.columns,width,p.width,p.visibleWidth);
                p.visibleY=VisibleOrigin(p.row,map.rows,height,p.height,p.visibleHeight);
            } else visible(p);
        }
    }
    return true;
}

void Eyefinity::Initialize(const CommandLine& args) {
    using gpg::LOG_Printf;
    if (args.Find("/disable_eyefinity")) return;
    if (mEnabled) Reset();
    LOG_Printf("EyefinitySys - Initializing");
    if (mIndex==Unassigned) {
        unsigned flags=0;
        for (unsigned i=0;mDriver.DisplayFlags(i,flags);++i) {
            if (flags&DISPLAY_DEVICE_PRIMARY_DEVICE) { mIndex=int(i); break; }
        }
    }
    if (!Query(mIndex,mGrid,mCount,mPanels)) {
        LOG_Printf("Eyefinity configuration query failed for display index %i.\n",mIndex);
        return;
    }
    if (mCount>0) {
        LOG_Printf("Eyefinity Supported");
        mSupported=true;
    }
    if (mGrid.enabled!=1) {
        LOG_Printf("\nEYEFINITY DISABLED for display index %i.\n",mIndex);
        return;
    }
    LOG_Printf("\nEYEFINITY ENABLED for display index %i:\n",mIndex);
    LOG_Printf(" SLS grid is %i displays wide by %i displays tall.\n",mGrid.columns,mGrid.rows);
    LOG_Printf(" SLS resolution is %ix%i pixels.\n",mGrid.width,mGrid.height);
    if (mGrid.bezel==1) LOG_Printf(" SLS is bezel-compensated.\n");
    for (int i=0;i<mCount;++i) {
        const auto& p=mPanels[i];
        LOG_Printf("\nDisplay %i\n",i);
        if (p.preferred==1) {
            LOG_Printf(" Preferred/main monitor\n");
            mMainX=p.x; mMainY=p.y;
            mWidth=p.visibleWidth; mHeight=p.visibleHeight;
        }
        LOG_Printf(" SLS grid coord [%i,%i]\n",p.column,p.row);
        LOG_Printf(" Base coord [%i,%i]\n",p.x,p.y);
        LOG_Printf(" Dimensions [%ix%i]\n",p.width,p.height);
        LOG_Printf(" Visible base coord [%i,%i]\n",p.visibleX,p.visibleY);
        LOG_Printf(" Visible dimensions [%ix%i]\n",p.visibleWidth,p.visibleHeight);
    }
    mEnabled=true;
}

} // namespace Moho
