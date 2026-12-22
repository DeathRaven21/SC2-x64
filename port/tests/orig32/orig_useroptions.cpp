#include "blueprint.h"
#include "../useroptions_fixture.h"

namespace optiontest {
using bvser32::Word;
void Catch(U fn,U thunk,U resume) {
    auto info=Word(Word(fn+6)+1);
    Check(Word(info)==0x19930522 && Word(info+12)==1);
    auto block=Word(info+16),entry=Word(block+16);
    Check(Word(block+12)==1 && Word(entry+12)==thunk);
    Check(!std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
    Check(Call(thunk)==resume);
}
struct Original {
    script32::State state;
    Original() { Word(0x18ca654)=P(state.wrapper); }
    ~Original() { Word(0x18ca654)=0; }
    void Script(const std::string& code) { blueprint32::Run(state,code); }
    std::string Result() { return blueprint32::Result(state); }
    int Integer(const char* key) { return int(Call(0xac6ca0,{},{P(key)})); }
    U Number(const char* key) { return CallSSE(0xac6e50,{},{P(key)}); }
    bool Boolean(const char* key) { return Call(0xac7200,{},{P(key)})&255; }
    std::string String(U fn) {
        stats32::Text out{};
        U value=fn==0xac7010?Call(fn,{},{P(&out),P("text")}):Call(fn,{},{P(&out)});
        Check(value==P(&out));
        std::string s(out.c_str(),out.size);
        Call(0x4034a0,{0,P(&out)});
        return s;
    }
    std::string Text() { return String(0xac7010); }
    std::string Name() { return String(0xac7a30); }
    void Create(const char* name) { Call(0xac7740,{},{P(name)}); }
    void Apply() { Call(0xac73b0); }
    void Custom(const char* name) {
        U a[5]{},b[5]{};
        blueprint32::Get(P(state.wrapper),a,"first");
        blueprint32::Get(P(state.wrapper),b,"second");
        Call(0xac7540,{},{P(name),P(a),P(b)});
        blueprint32::Release(b);
        blueprint32::Release(a);
        Check(state.Top()==0);
    }
    void Errors() {
        Catch(0xac6ca0,0xac6e32,0xac6e38);
        Catch(0xac6e50,0xac6fea,0xac6ff0);
        Catch(0xac7010,0xac71d4,0xac71da);
        Catch(0xac7200,0xac7392,0xac7398);
        Catch(0xac73b0,0xac7531,0xac7520);
        Catch(0xac7540,0xac772d,0xac771c);
        Catch(0xac7740,0xac7a28,0xac7a17);
        Catch(0xac7a30,0xac7c4b,0xac7c51);
    }
};
} // namespace optiontest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return optiontest::Run<optiontest::Original>(argc,argv);
}
