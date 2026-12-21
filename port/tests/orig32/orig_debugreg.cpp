#include "blueprint_types.h"
#include "../debugreg_fixture.h"

namespace debugreg {
using bvser32::U;
using bvser32::Word;
struct Original {
    U items[3][0xa8/4]{};
    static inline U head,meta,base;
    static void Init() {
        bvser32::Redirect();
        for (U f:{0xb5edb0,0xb5ec70,0x7335d0,0x7337c0}) Call(f);
        meta=bptest::Describe(0x154c1bc,0xa8);
        base=bptest::Describe(0x154c1e4,12);
        bptest::CheckObject(base,meta);
        head=Call(0x733560);
        Check(head==0x18f9c54 && Word(head)==head && Word(head+4)==head);
    }
    explicit Original(unsigned n) {
        U sim[0xb30/4]{},camera[0x564/4]{};
        if (n&1) Word(P(sim)+0xb20)=P(camera);
        Check(Call(0x730800,{P(sim)})==((n&1) ? P(camera) : 0));
        U listener[3]{},link=P(listener)+4,root[2]{link,link};
        Call(0x7338c0,{P(listener)});
        listener[1]=listener[2]=P(root);
        Call(0x7338d0,{0,P(listener)},{P(sim)});
        Check(!Word(P(sim)+0x9bc));
        if (n&1) Call(0x732520,{0,P(listener)});
        else Check(Call(0x72c100,{0,P(listener)},{0})==P(listener));
        Check(root[0]==P(root) && root[1]==P(root) && listener[1]==link && listener[2]==link);
        for (auto& item:items) {
            Check(Call(0x72c2e0,{0,0,P(item)})==P(item));
            bptest::CheckObject(P(item),meta);
        }
    }
    void Set(unsigned i,const char* label,const char* help) {
        Call(0x733710,{P(help),0,P(label),0,P(items[i])});
    }
    void Show() {
        U count=0;
        for (U node=Word(head+4);node!=head;node=Word(node+4)) {
            Check(++count<=3 && Word(Word(node)+4)==node && Word(Word(node+4))==node);
            U obj=node-0x68;
            auto text=[&](U fn) { return reinterpret_cast<const char*>(Call(fn,{obj})); };
            std::printf("%s|%s\n",text(0x733520),text(0x733540));
        }
        Check(count==3);
    }
    ~Original() {
        for (int i=2;i>=0;--i) {
            U obj=P(items[i]);
            if (i==0) Call(0x72c320,{0,0,0,0,obj});
            else Check(Call(i==1?0x72c3e0:0x733880,{0,obj},{0})==obj);
            Check(Word(obj)==0x131f4a4 && Word(obj+0x68)==obj+0x68 && Word(obj+0x6c)==obj+0x68);
            Check(!Word(obj+0x84) && !Word(obj+0xa0));
        }
        Check(Word(head)==head && Word(head+4)==head);
    }
    static void Finish() {
        Check(Word(head)==head && Word(head+4)==head);
        bptest::ReleaseType(meta);
        Check(Call(0x733880,{0,base},{0})==base);
        Check(Call(0x733660,{0,meta},{0})==meta);
    }
};
} // namespace debugreg
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return debugreg::Run<debugreg::Original>(argc,argv);
}
