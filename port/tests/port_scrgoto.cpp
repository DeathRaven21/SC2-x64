#include "../src/moho/ScrGotoDialog.h"
#include "scrgoto_fixture.h"

namespace scrgoto {
using namespace Moho;
struct Host final : ScrGotoHost,ScrWindowPreferences {
    ScrGotoDialog* dialog=nullptr;
    int ReadInt(const std::string& key,int fallback) override { return Read(key,fallback); }
    void WriteInt(const std::string& key,int n) override { Write(key,n); }
    Handle Create(char kind,const ScrWindowSpec& s) {
        Widget(kind,s.id,s.title,s.position.x,s.position.y,s.size.width,s.size.height,s.style,s.name);
        return nextHandle;
    }
    void CreateDialog(ScrGotoDialog& d,const ScrWindowSpec& s) override {
        dialog=&d;
        Create('D',s);
    }
    Handle BoxSizer(int orientation) override { return Sizer(orientation); }
    void AddSizer(Handle parent,Handle child,int p,int f,int b) override { Add('s',U(parent),U(child),p,f,b); }
    Handle CreateControl(Kind k,const ScrWindowSpec& s) override {
        return Create(k==Kind::Label?'L':k==Kind::Button?'B':'T',s);
    }
    void SetDefault(Handle h) override { Default(U(h)); }
    void AddControl(Handle parent,Handle child,int p,int f,int b) override { Add('c',U(parent),U(child),p,f,b); }
    void Fit(Handle h) override { scrgoto::Fit(U(h)); }
    void SetSizer(Handle h,bool old) override { Set(U(h),old);dialog->OnMove(); }
    WindowPoint Position() override { WindowPoint point;scrgoto::Position(point.x,point.y);return point; }
    std::wstring Value(Handle input) override { Check(input==6);return value; }
    int ShowModal() override {
        dialog->OnMove();
        if (Modal()==5100) dialog->OnAccept();
        return Modal();
    }
    void EndModal(int code) override { End(code); }
    void DestroyDialog() override { Close(); }
};
static void Start() {}
static std::optional<int> Show() {
    Host host;
    ScrGotoDialog dialog(host,host);
    return dialog.ShowModal();
}
} // namespace scrgoto
int main(int argc,char** argv) {
    return scrgoto::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
