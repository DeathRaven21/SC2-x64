#include "vector_length.h"
#include "vector_unwind.h"
#include "../guardselection_fixture.h"

namespace guardselection {
struct Original {
    U units[24][3]{},group[3]{};
    static U& Word(U addr) { return *reinterpret_cast<U*>(addr); }
    Original() { Check(Call(0x9ca190,{0,P(group)})==P(group)); }
    ~Original() {
        Call(0x9ca100,{0,P(group)});
        for (auto& u:units) Check(!u[2]);
    }
    U Key(U p) const { return (p-P(units))/12; }
    void Add(U key,U target) {
        U result[2]{};
        U entry[]{P(units[key]),target?P(units[target-1]+2):0,0};
        Check(Call(0xa303f0,{P(group)},{P(result),P(entry)})==P(result));
        Check(Word(result[0]+12)==entry[0]);
        Show(result[1]&255);
        U link=Word(result[0]+16);
        Show(link?Key(link-8)+1:0);
    }
    void Expire(U id) {
        U& head=units[id][2];
        while (head) {
            U node=head;
            head=Word(node+4);
            Word(node)=Word(node+4)=0;
        }
    }
    void Copy(U expire) {
        U copy=Call(0xefe00e,{},{12});
        Check(Call(0x9ca190,{0,copy})==copy);
        Call(0xa90d90,{copy},{P(group)});
        Check(Word(copy+8)==group[2]);
        Expire(expire);
        U head=Word(copy+4),it=head,source=group[1];
        for (U i=0;i<group[2];++i) {
            Call(0xa30720,{0,0,P(&it)});
            Call(0xa30720,{0,0,P(&source)});
            Check(it!=head && source!=group[1] && it!=source);
            Check(Word(it+12)==Word(source+12) && Word(it+16)==Word(source+16));
            Show(Key(Word(it+12)));
            U link=Word(it+16);
            Show(link?Key(link-8)+1:0);
        }
        Check(it==Word(head) && source==Word(group[1]));
        Call(0xa90010,{P(&copy)});
        copy=0;
        Call(0xa90010,{P(&copy)});
    }
    void Trace() const {
        std::putchar(' ');
        Show(group[2]);
        U it=group[1];
        for (U i=0;i<group[2];++i) {
            Call(0xa30720,{0,0,P(&it)});
            Check(it!=group[1]);
            Show(Key(Word(it+12)));
            U link=Word(it+16);
            Show(link?Key(link-8)+1:0);
        }
        Check(it==Word(group[1]));
        for (auto& u:units) {
            std::putchar('/');
            for (U p=u[2];p;p=Word(p+4)) {
                Check(Word(p)==P(u+2));
                Show(Key(Word(p-4)));
            }
        }
    }
    static void Limits() {
        vector32::Cleanup(0xa91ca0,{0xa91d30});
        Original t;
        t.group[2]=0x15555554;
        vector32::expectedMessage="map/set<T> too long";
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa304e0,{0,0,0,0,0,P(t.group)},{0,0,0});
        Check(vector32::captured);
        t.group[2]=0;
    }
};
} // namespace guardselection
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return guardselection::Run<guardselection::Original>(argc,argv);
}