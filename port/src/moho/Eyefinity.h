#pragma once
#include <vector>

namespace Moho {
class CommandLine;

// The game asks the legacy ADL entry points for a single large surface
// (SLS). The driver records contain 32-bit words even in a 64-bit caller.
namespace adl {
struct Adapter {
    int size,index,identity[196],present,exists,details[192],osDisplay;
};
struct Target { int display,info[6]; };
struct Map { int header[4],rows,columns,details[13]; };
struct GridTarget { int header[2],display,details[6],column,row,tail[17]; };
struct Mode { int id[7],width,height,flags[2],rotation,details[3]; };
struct NativeMode { int header[10],width,height,details[8]; };
struct BezelMode { int header[2],index,identity[7],width,height,details[10]; };
struct Offset { int header[2],display,info[3],index,x,y,width,height,details[2]; };
static_assert(sizeof(Adapter)==0x624 && sizeof(Target)==0x1c && sizeof(Map)==0x4c);
static_assert(sizeof(GridTarget)==0x70 && sizeof(NativeMode)==0x50 &&
              sizeof(BezelMode)==0x58 && sizeof(Offset)==0x34);
using Allocate=void* (__stdcall*)(int);
using Entry=void(*)();
} // namespace adl

struct DisplayDriver {
    using Module=void*;
    virtual bool DisplayFlags(unsigned index,unsigned& flags)=0;
    virtual Module Load(const wchar_t* name)=0;
    virtual adl::Entry Lookup(Module,const char* name)=0;
    virtual void Unload(Module)=0;
protected:
    ~DisplayDriver()=default;
};

struct EyefinityPanel {
    int column,row,x,y,width,height;
    int visibleX,visibleY,visibleWidth,visibleHeight;
    int preferred;
};
struct EyefinityGrid {
    int enabled,columns,rows,width,height,bezel;
};

class Eyefinity {
public:
    static constexpr int Unassigned=0x0fffffff;
    explicit Eyefinity(DisplayDriver* driver=nullptr);                          // 0x539690
    void Initialize(const CommandLine&);                                         // 0x539700
    void Reset();                                                                // 0x539980
    bool Query(int index,EyefinityGrid&,int& count,std::vector<EyefinityPanel>&); // 0x538c70
    bool Enabled() const { return mEnabled; }                                    // 0x539680
    bool Supported() const { return mSupported; }
    int Index() const { return mIndex; }
    int Count() const { return mCount; }
    int MainX() const { return mMainX; }
    int MainY() const { return mMainY; }
    void MainSize(int& width,int& height) const { width=mWidth; height=mHeight; } // 0x539a00
    const EyefinityGrid& Grid() const { return mGrid; }
    const std::vector<EyefinityPanel>& Panels() const { return mPanels; }
private:
    DisplayDriver& mDriver;
    bool mEnabled=false,mSupported=false;
    int mIndex=Unassigned,mCount=0;
    EyefinityGrid mGrid{};
    std::vector<EyefinityPanel> mPanels;
    int mMainX=0,mMainY=0,mWidth=0,mHeight=0;
};

Eyefinity& GetEyefinity();                                                       // 0x1067890
} // namespace Moho
