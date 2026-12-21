#include "../src/moho/ManagedWindows.h"
#include "managed_fixture.h"
#include <memory>

namespace managed {
using namespace Moho;
static std::unique_ptr<WWinManagedWindow> windows[24];
static std::unique_ptr<ManagedWindows> owner;
static std::unique_ptr<SplashScreen> splash;
struct Host : ManagedWindowHost,SplashHost {
    WWinManagedWindow* refs[24]{};
    unsigned Find(WWinManagedWindow& w) {
        for (unsigned i=0;i<24;++i) if (refs[i]==&w) return i;
        std::abort();
    }
    void CreateManaged(WWinManagedWindow& window,bool frame,int id,const wchar_t* title,
                       WindowPoint p,WindowSize s,unsigned style,const wchar_t* name) override {
        refs[index]=&window;
        Create(frame,index,id,title,p.x,p.y,s.width,s.height,style,name);
    }
    void DestroyManaged(WWinManagedWindow& w) override {
        auto i=Find(w);
        refs[i]=nullptr;
        OnDelete(w.IsFrame(),i);
    }
    void QueueDestroy(WWinManagedWindow& w) override { Queue(Find(w)); }
    void RegisterPngHandler() override { Png(); }
    Handle LoadBitmap(const char* path,unsigned type) override { return Load(path,type)?1:0; }
    Handle ScaleBitmap(Handle bitmap,WindowSize s,int depth) override {
        Check(bitmap==1);
        Scale(s.width,s.height,depth);
        return 2;
    }
    void ReleaseBitmap(Handle bitmap) override { managed::ReleaseBitmap(unsigned(bitmap)); }
    bool GetScreenRect(int& l,int& t,int& r,int& b) override { return Screen(l,t,r,b); }
    Handle CreateSplash(Handle bitmap,int placement,int timeout,int id,WindowPoint p,
                        WindowSize s,unsigned style) override {
        Check(bitmap==2);
        return Show(placement,timeout,id,p.x,p.y,s.width,s.height,style);
    }
    void DestroySplash(Handle window) override { Close(unsigned(window)); }
};
static Host host;
static void Begin() {
    owner=std::make_unique<ManagedWindows>();
    splash=std::make_unique<SplashScreen>(host);
}
static void End() { splash.reset();owner.reset(); }
static void Add(unsigned i,bool frame,int w,int h) {
    if (frame) windows[i]=std::make_unique<WWinManagedFrame>(
        *owner,host,L"Frame\u03b1",WindowSize{w,h},L"fixture");
    else windows[i]=std::make_unique<WWinManagedDialog>(*owner,host,L"Dialog\u03b2",L"fixture");
}
static void Drop(unsigned i) { windows[i].reset(); }
static void Clear() { owner->Shutdown(); }
static void Open(const char* path) { splash->Show(path); }
static void Hide() { splash->Close(); }
static void ExpiredDialogs() {
    quiet=true;
    Begin();
    index=0;
    Add(0,false,0,0);
    Drop(0);
    Clear();
    Clear();
    Add(0,false,0,0);
    End();
    Drop(0);
    quiet=false;
}
} // namespace managed
int main(int argc,char** argv) {
    managed::ExpiredDialogs();
    return managed::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
