#include "ai_marker.h"
#include "../markervec_fixture.h"

namespace markervec {
using marker32::Markers;
using marker32::Mark;
using bvser32::Word;
struct Original {
    marker32::Utility utility{0};
    U key=0;
    Markers& a=*reinterpret_cast<Markers*>(Call(0x914ad0,{0,utility.obj+8,P(&key)}));
    Markers b;
    U nodes[24]{},open[4]{};
    void Work(Digest& out,U pos,U id) {
        U node=P(nodes+id);
        Call(0x917920,{P(&node)},{P(open),open[1]+4*pos});
        out.Word((open[3]-open[1])/4);
        for (U p=open[1];p!=open[2];p+=4) out.Word((Word(p)-P(nodes))/4);
    }
    void Add(Digest& out,float x,float y,float z,const char* name) {
        utility.Put(key,x,y,z,name);
        out.Word(U(a.cap-a.begin));
    }
    void Assign(U count) {
        if (count) {
            Call(0x917bf0,{0,P(&b)},{count+U(a.end-a.begin)});
            Call(0x917e10,{},{P(&b),P(b.begin),count,P(a.begin)});
        }
        RequireAssignment(a);RequireAssignment(b);
    }
    void RequireAssignment(Markers& from) {
        Check(Call(0x9155f0,{P(&b)},{P(&from)})==P(&b));
    }
    void Reserve(U n) { Call(0x917bf0,{0,P(&a)},{n}); }
    void Insert(U pos,U count,U from) {
        Call(0x917e10,{},{P(&a),P(a.begin+pos),count,P(a.begin+from)});
    }
    void Erase(U pos,U n) {
        U it=0;
        Check(Call(0x917dc0,{0,0,0,0,0,P(&a)},{P(&it),P(a.begin+pos),P(a.begin+pos+n)})==P(&it));
        Check(it==P(a.begin+pos));
    }
    void Swap() {
        Call(0x919a70,{P(&a),0,P(&a)});
        Call(0x919a70,{P(&a),0,P(&b)});
    }
    void Cleanup() {
        // Release the completed tail, one element, then the backing array.
        if (b.end!=b.begin) {
            Call(0x916e40,{0,P(b.end)},{P(b.begin+1)});
            b.end=b.begin+1;
            Call(0x91aed0,{0,0,0,0,P(b.begin)});
            b.end=b.begin;
        }
        Call(0x916e60,{0,0,0,0,P(&b)});
        Check(!b.begin && !b.end && !b.cap);
        Call(0x916dd0,{P(&a)});
        U scratch[4]{};
        Call(0x91a240,{P(open),0,P(scratch)});
        Check(!open[1] && scratch[1]);
        Call(0x915060,{0,0,0,0,P(scratch)});
        Check(!scratch[1] && !scratch[2] && !scratch[3]);
        U raw=Call(0x919c70,{0,3});
        Call(0x916f00,{raw});
    }
    void Snapshot(Digest& out) {
        for (auto* v:{&a,&b}) {
            out.Word(v->begin ? U(v->end-v->begin):0);
            for (auto* m=v->begin;m!=v->end;++m) out.Value(m->x,m->y,m->z,m->name.c_str());
        }
    }
};
} // namespace markervec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return markervec::Run<markervec::Original>(argc,argv);
}
