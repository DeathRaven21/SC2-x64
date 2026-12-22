#include "MovieFrames.h"
#include "D3DDeviceHost.h"
#include "gpg/Texture.h"
#include "movieframes_fixture.h"

namespace movieframes {
using namespace Moho;
struct Texture : gpg::gal::Texture {
    Texture():gpg::gal::Texture({}) {}
    gpg::gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { return {}; }
    bool Unlock(U) override { return true; }
    void Bind(U) override {}
};
struct NativeSheet final : ID3DTextureSheet {
    Sheet& state;
    explicit NativeSheet(Sheet& s):state(s) {}
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override {
        return state.Ready()?std::make_shared<Texture>():nullptr;
    }
    bool Lock(U& stride,void*& pixels) override { return state.Lock(stride,pixels); }
    bool Unlock() override { state.Unlock(); return true; }
    gpg::Vector3 GetSize() const override {
        state.Size();
        return {float(state.w),float(state.h),1};
    }
};
struct Native : ID3DDeviceResources, MovieFrameSource {
    MovieFrames movie;
    using Handle=std::shared_ptr<ID3DTextureSheet>;
    Handle LoadTexture(const char*,ResourceWatcher*,bool) override { return {}; }
    Handle CreateTextureWithUsage(U w,U h,U format,U usage,bool alternate) override {
        auto& sheet=planes[created];
        sheet.Init(w,h,format,usage,alternate);
        if (fail==sheet.index+1) return {};
        return std::make_shared<NativeSheet>(sheet);
    }
    void UpdateTexture(Handle src,Handle dst) override {
        Transfer(static_cast<NativeSheet&>(*src).state.index,static_cast<NativeSheet&>(*dst).state.index);
    }
    void CopyFrame(const std::array<MoviePlane,3>& p) override {
        for (U i=0;i<3;++i) {
            if (FailLock(i*2+1)) Check(!p[i].pixels && !p[i].bytes && !p[i].pitch);
            Copy(i,p[i].pixels,p[i].bytes,p[i].pitch);
        }
    }
    bool Create() { if (movie.Create(*this,Width(),Height())) return true; movie.Clear(); return false; }
    void Reset() { if (!movie.DeviceEvent({SD3DDeviceEvent::Created,false},this,Width(),Height())) movie.Clear(); }
    void Lost() { Check(movie.DeviceEvent({SD3DDeviceEvent::Lost,false},this,Width(),Height())); }
    void Upload() { movie.Upload(*this,*this); }
    bool Visible() { return bool(movie.Plane(0)); }
    void Query() {
        Trace('i',movie.FrameIndex()); Trace('r',movie.Received()); Trace('l',movie.Lost());
        for (unsigned i=0;i<3;++i) {
            auto p=movie.Plane(i);
            Trace('p',p?static_cast<NativeSheet&>(*p).state.index+1:0);
        }
        Check(!movie.Plane(3));
    }
};
} // namespace movieframes
int main(int argc,char** argv) { return movieframes::Run<movieframes::Native>(argc,argv); }
