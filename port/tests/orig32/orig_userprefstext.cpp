#include "blueprint.h"
#include "log_fixture.h"
#include "stream_fixture.h"
#include "../userprefstext_fixture.h"

static prefstext::Capture* current;
static bool ScriptLine(int,int category,const std::string& text,const std::vector<std::string>&,int) {
    if (current) current->OnMessage(category,text);
    return false;
}

namespace prefstext {
struct Original {
    U prefs[29]{};
    reftest::Text key;
    Original() {
        key.assign("root",4);
        Check(Call(0xac7f90,{},{P(prefs)})==P(prefs));
        L_attach(0);
    }
    ~Original() {
        L_detach(0);
        Call(0xac8020,{0,P(prefs)});
    }
    void Print(Capture& out,const std::string& input) {
        std::string code="input="+input;
        Check(!script32::Run(prefs[22],code.c_str(),"@profile"));
        U ref[5]{};
        blueprint32::Get(P(prefs)+60,ref,"input");
        Call(0xac8c50,{0,P(prefs)},{P(&key),P(ref)});
        blueprint32::Release(ref);
        current=&out;
        Call(0xac94c0,{},{P(prefs)});
        current=nullptr;
        Result contents{};
        Sink sink{nullptr,&contents,false};
        Stream stream{};
        stream.ios.sink=&sink;
        Regs regs{};
        regs.edi=P(&stream);
        Call(0xac8f10,regs,{P(prefs)});
        Check(contents.bytes==out.text);
        Check(!Call(0x41f670,{},{prefs[22]}));
    }
};
} // namespace prefstext
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    InitLog();
    InitStreamOperators();
    // Only the write operators are needed from the shared fixtures.
    (void)L_open; (void)L_close; (void)L_write; (void)Sync;
    return prefstext::Cases<prefstext::Original>(argc,argv);
}
