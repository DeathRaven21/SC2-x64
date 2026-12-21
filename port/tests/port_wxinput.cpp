#include "../src/moho/WxInputBox.h"
#include "../src/moho/ThreadDispatch.h"
#include "wxinput_fixture.h"

namespace wxinput {
using namespace Moho;
static Console console;
struct Host : WxInputBoxHost {
    WWxInputBox* dialog=nullptr;
    Handle Make(char kind,const ScrWindowSpec& s) {
        Widget(kind,s.id,s.title,s.position.x,s.position.y,s.size.width,s.size.height,s.style,s.name);
        return nextHandle;
    }
    void CreateDialog(WWxInputBox& d,const ScrWindowSpec& s) override {
        Check(!dialog);
        dialog=&d;
        Make('D',s);
    }
    Handle BoxSizer(int orientation) override { return Sizer(orientation); }
    void SetMinSize(Handle s,int w,int h) override { Minimum(s,w,h); }
    Handle CreateControl(Kind kind,const ScrWindowSpec& s) override {
        return Make(kind==Kind::Text?'T':kind==Kind::Button?'B':'L',s);
    }
    void AddControl(Handle s,Handle c,int p,int f,int b) override { Add('c',s,c,p,f,b); }
    void AddSizer(Handle s,Handle c,int p,int f,int b) override { Add('s',s,c,p,f,b); }
    void SetDefault(Handle h) override { Default(h); }
    void Fit(Handle s) override { wxinput::Fit(s); }
    void SetSizer(Handle s,bool old) override { Assigned(s,old); }
    std::wstring Value(Handle h) override { return Entered(h); }
    int ShowModal() override {
        auto result=Modal();
        for (unsigned i=0;i<Transfers();++i) Check(dialog->TransferDataFromWindow());
        return result;
    }
    void DestroyDialog() override { Check(dialog);dialog=nullptr;Close(); }
};
static Host host;
static void Command(const char* text) { console.Execute(text); }
static bool Show(const char* title,const char* initial,const char* prompt,std::string& value) {
    return WWxInputBox::Show(host,title,initial,prompt,value);
}
struct Receiver : IConOutputHandler { void Output(const char* text) override { Message(text); } };
static int Test(unsigned n) {
    MainThreadDispatcher().RegisterCurrentThread();
    Receiver receiver;
    AddConsoleOutputHandler(receiver);
    {
        WxInputBoxCommand command(console,host);
        auto c=console.Find("wxinputbox");
        std::printf("%s %s\n",c->Name(),c->Help());
        Run(n);
    }
    Check(!console.Find("wxinputbox") && !host.dialog);
    return 0;
}
} // namespace wxinput

int main(int argc,char** argv) { return wxinput::Test(argc>1?unsigned(std::atoi(argv[1])):512); }
