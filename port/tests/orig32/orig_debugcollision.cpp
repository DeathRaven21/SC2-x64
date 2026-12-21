#include "army_console.h"
#include "blueprint_types.h"
#include "debug_draw.h"
#include "sim_unit_map.h"
#include "../debugcollision_fixture.h"

namespace debugcollision {
using bvser32::Word;
struct Original {
    static inline U type;
    U sim[0xb30/4]{},objects[count][0x1dc/4]{},prims[count][19]{};
    unitmap32::DB<count> db;
    static void Init() {
        bvser32::Redirect();
        for (U f:{0xb5edb0,0xb5ec70,0x1077050,0x1077070,0x1076c70}) Call(f);
        U t=type=bptest::Describe(0x154c198,12);
        Check(Call(0x72c190)==t && Call(0x72c5f0)==t);
        bptest::CheckObject(t,bvser32::Lookup(0x154c1bc));
        bptest::Constructors(t);
        U ref[2]{},obj[3]{};
        Check(Call(0x72c710,{},{P(ref),0})==P(ref) && !ref[0] && ref[1]==t);
        Call(0x72c6f0,{},{0});
        Call(0x72c710,{},{P(ref),P(obj)});
        Check(obj[1]==P(obj+1) && obj[2]==P(obj+1));
        for (U value:{P(obj),0u}) {
            ref[0]=ref[1]=~0u;
            Check(Call(0x72c850,{value,0,0,0,P(ref)})==P(ref) && ref[0]==value && ref[1]==t);
        }
        Call(0x72c760,{},{P(obj)});
        Check(obj[0]==0x131f4a4 && obj[1]==P(obj+1) && obj[2]==P(obj+1));
        auto label=reinterpret_cast<const char*>(Call(0x733520,{t}));
        auto help=reinterpret_cast<const char*>(Call(0x733540,{t}));
        std::printf("%s|%s\n",label,help);
    }
    explicit Original(U k) {
        sim[0x9cc/4]=P(&db);
        if (!k) {
            db.end.left=db.end.parent=db.end.right=db.head;
            db.size=0;
            return;
        }
        for (U i=0;i<count;++i) {
            Sample s(k,i);
            db.nodes[i].key=s.id;
            db.nodes[i].value=P(objects[i]);
            auto& primitive=objects[i][0x1d4/4];
            if (s.kind==1) {
                Vec box[]{s.center,s.axis[0],s.axis[1],s.axis[2],s.extent};
                primitive=Call(0x531320,{P(box),0,0,0,P(prims[i]),P(&s.offset)});
            } else if (s.kind==2) {
                gpg::Sphere sphere{s.center,s.extent.x};
                primitive=Call(0x531110,{0,P(&sphere),P(&s.offset)},{P(prims[i])});
            }
        }
    }
    void Draw() {
        U ref[2]{};
        Call(0x72c6a0,{},{P(ref)});
        Call(bvser32::Slot(ref[0],3),{0,ref[0]},{P(sim)});
        Call(0x72c6f0,{},{ref[0]});
        auto* q=reinterpret_cast<debugdraw::Queue*>(sim[0x9bc/4]);
        Check(q && Word(sim[0x9c0/4]+4)==1);
        Print(q->lines.begin,q->lines.begin ? U(q->lines.end-q->lines.begin):0);
        armyconsole32::FreeCanvas(P(sim));
    }
    static void Finish() {
        U item[0xa8/4]{};
        Call(0x72c2e0,{0,0,P(item)});
        item[0]=Word(type);
        Check(Call(0x72c2c0,{0,P(item)},{0})==P(item) && item[0]==0x131f4a4);
        U head=Call(0x733560);
        Check(Word(head)==type+0x68 && Word(head+4)==type+0x68);
        Call(0x10ab5e0);
        Check(Word(head)==head && Word(head+4)==head);
        Call(0x10ab990);Call(0x10ab930);
    }
};
} // namespace debugcollision
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return debugcollision::Run<debugcollision::Original>(argc,argv);
}
