#include "sti_strings.h"
#include "vector_unwind.h"
#include "../entityloops_fixture.h"

namespace loops {
using namespace sti32::strings;
struct Original {
    U sim[0xb70/4]{},actor[0x2d0/4]{},e=P(actor),p=e+0x178,head=P(sim)+0xae8;
    RawMap original{};
    Shared snapshot{};
    explicit Original(U i) {
        Init(original,i);
        Fill(original,i);
        U copy=Call(0xefe00e,{},{sizeof(RawMap)});
        Check(Call(0x7616d0,{P(&original),0,0,0,copy})==copy);
        Check(Call(0x766970,{0,0,0,0,copy,P(&snapshot)})==P(&snapshot));
        Check(snapshot.ptr==copy && Word(snapshot.control)==0x1371ca4);
        Check(!Call(0x768970,{0,snapshot.control},{0}));
        Word(e+0x60)=Word(e+0x64)=e+0x60;
        Word(head)=Word(head+4)=head;
        Word(e+0x1a4)=P(sim);
        Call(0x611780,{p,P(&snapshot)});
        Check(Word(snapshot.control+4)==2);
    }
    U Index(U node) {
        U end=Word(snapshot.ptr+4);
        U current=Word(end),n=0;
        while (current!=node) {
            Check(current!=end);
            Call(0x60cbe0,{0,0,P(&current)});
            ++n;
        }
        return n;
    }
    void Lookup(const std::string& tag) {
        reftest::Text key;
        key.assign(tag.data(),tag.size());
        U lower=0,a[2]{},b[2]{};
        Check(Call(0x764200,{snapshot.ptr,0,0,0,P(&lower),P(&key)})==P(&lower));
        Check(Call(0x764210,{P(&key),snapshot.ptr,0,0,P(a)})==P(a));
        Check(Call(0x764220,{P(&key),snapshot.ptr,0,0,P(b)})==P(b));
        Check(lower==a[0] && a[0]==b[0] && a[1]==b[1]);
        Number(Index(a[0]));
        Number(Index(a[1]));
    }
    static void Show(U map) {
        U end=Word(map+4);
        Number(Word(map+8));
        for (U node=Word(end);node!=end;Call(0x60cbe0,{0,0,P(&node)})) {
            Bytes(Text(node+12));Bytes(Text(node+40));
        }
    }
    void Set(const std::string& tag,const char* event) {
        reftest::Text key;
        key.assign(tag.data(),tag.size());
        Shared previous{};
        Call(0x611780,{P(&previous),p});
        Call(0x401eb0,{e+0x60});
        Call(0x7614a0,{},{e,P(event),P(&key)});
        Number(previous.ptr==Word(p));
        Number(Word(head)!=head);
        Number(bool(Word(p)));
        if (Word(p)) Show(Word(p));
        Release(previous);
    }
    void Finish(U i) {
        Verify(original,Expected(i));
        auto& copy=*reinterpret_cast<RawMap*>(snapshot.ptr);
        Verify(copy,Expected(i));
        Show(snapshot.ptr);
        Call(0x6124c0,{p});
        Check(Word(snapshot.control+4)==1);
        Release(snapshot);
        Drop(original,i);
    }
};
void Cleanup() {
    vector32::Cleanup(0x7633e0,{0x76344f});
    vector32::Cleanup(0x7655f0,{0x765680});
    vector32::Cleanup(0x767a30,{0x767a9e});
    RawMap src{};
    Init(src,0);
    Fill(src,4);
    U m=Call(0xefe00e,{},{sizeof(RawMap)});
    Call(0x7616d0,{P(&src),0,0,0,m});
    Call(0x7689b0,{m});
    Call(0x7689b0);
    Drop(src,0);
    U control[4]{0x1371ca4,1,1,0};
    Call(0x768980,{0,P(control)},{0});
    Check(control[0]==0x133fcbc);
    control[0]=0x1371ca4;
    Call(0x7689a0,{P(control)});
    Check(control[0]==0x133fcbc);
}
} // namespace loops
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    loops::Cleanup();
    return loops::Run<loops::Original>(argc,argv);
}
