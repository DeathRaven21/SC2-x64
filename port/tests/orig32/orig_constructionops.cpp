#include "construction_maps.h"
#include "vector_unwind.h"
#include "../constructionops_fixture.h"

namespace constructionmaps {
struct Original : Maps {
    Original() {
        vector32::Cleanup(0x90de20,{0x90df22});
        vector32::Cleanup(0x90e040,{0x90e20f,0x90e2ea});
        vector32::Cleanup(0x90f460,{0x90f4cd});
        vector32::LengthError(0x90e390);
        Check(vector32::Read(0x90de48)==0xffffffffu/12);
        Check(vector32::Read(0x90e0ab)==0xffffffffu/12);
    }
    void Exercise(Edit d) {
        Utility utility;
        U m=P(&utility),v=m+0x14,t=m+0x24;
        Fill(m,d);
        raw::RawMap extra{};
        raw::Init(extra,d.i);
        for (auto& entry:d.Extra()) raw::Insert(extra,entry,true);
        if (d.Reserve()) {
            U space=d.Factions()+d.Count()+3;
            Call(0x90de20,{0,v},{space});
            Check(Word(v+12)==Word(v+4)+12*space);
        }
        U begin=Word(v+4);
        Call(0x90e040,{},{v,begin+12*d.Position(),d.Count(),P(&extra)});
        if (d.Reserve()) Check(Word(v+4)==begin);
        raw::Drop(extra,d.i);
        auto fields=d.FinalMaps();
        Check(Word(v+8)==Word(v+4)+12*fields.size());
        for (U j=0;j<fields.size();++j) raw::Verify(Get(v,j),fields[j]);
        Call(0x90c660,{0,0,0,0,v});
        Check(!Word(v+4) && !Word(v+8) && !Word(v+12));

        U head=Word(t+4),n=Word(t+8);
        auto extrema=[&] {
            Check(Call(0x90e900,{t})==head+8);
            if (!Word(t+8)) return;
            Check(Call(0x90f6a0,{Word(head+4)})==Word(head));
            Check(Call(0x90f680,{Word(head+4)})==Word(head+8));
        };
        extrema();
        U first=Word(head);
        for (U k=0;k<d.First(n);++k) Call(0x90f5f0,{0,0,P(&first)});
        U last=first,result=0;
        for (U k=0;k<d.Remove(n);++k) Call(0x90f5f0,{0,0,P(&last)});
        Check(Call(0x90e5e0,{0,0,0,0,t,P(&result)},{first,last})==P(&result) && result==last);
        extrema();
        auto templates=d.Remaining();
        Check(Word(t+8)==templates.size());
        U node=Word(head);
        for (auto& pair:templates) {
            Check(node!=head && raw::Text(node+12)==pair.first);
            Check(Word(node+40)==(pair.second ? P(attrs.object):0));
            Call(0x90f5f0,{0,0,P(&node)});
        }
        Check(node==head);
        reftest::Text key;
        auto text=Data::Key(d.i);
        key.assign(text.data(),text.size());
        Call(0x90d0b0,{0,0,0,0,P(&key)});
        Check(!key.size && key.capacity==15 && !key.small[0]);
        Check(Call(0x90e910,{d.i},{t})==d.i);
    }
};
} // namespace constructionmaps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return constructionmaps::RunEdits<constructionmaps::Original>(argc,argv);
}
