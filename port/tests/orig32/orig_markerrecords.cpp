#include "marker_records.h"

namespace markerrecords {
struct Original : Records {
    Original() {
        Check(Call(0x917da0)==0xffffffffu/40 && Call(0x917910)==0xffffffffu/4);
        marker32::Mark item{};
        for (U p:{P(&item),0u}) {
            U ref[2]{};
            Check(Call(0x919830,{p,0,0,0,P(ref)})==P(ref));
            Check(ref[0]==p && ref[1]==marker);
        }
    }
    void Transfer(U a,bool read,U m,U i) {
        auto field=[&](U p,U load,U save,U readField,U saveField) {
            U owner[2]{};
            if (i%2) {
                if (read) Check(Call(load,{a},{p,P(owner)})==a);
                else Check(Call(save,{0,0,0,0,0,a},{p,P(owner)})==a);
            } else if (read) Call(readField,{0,0,0,0,a},{p,P(owner)});
            else Call(saveField,{},{a,p,P(owner)});
        };
        field(m,0x91c270,0x91c2f0,0x91c400,0x91c430);
        U head=Word(m+4);
        for (U node=Word(head);node!=head;Call(0x918f60,{0,0,P(&node)})) {
            U v=node+16;
            field(v,0x919b00,0x919b40,0x91a420,0x91a450);
            if (Word(v+4)!=Word(v+8)) field(Word(v+4),0x919a30,0x919ac0,0x91a3b0,0x91a3e0);
        }
    }
    void Save(FILE* f,U n) {
        Writer a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            U m[3]{};
            Check(Call(i%2?0x914aa0:0x915d20,{0,0,0,0,P(m)})==P(m));
            Fill(P(m),{i});
            Transfer(P(&a),false,P(m),i);
            Call(0x911e60,{P(m)});
        }
        Call(Slot(P(&a),8),{0,P(&a)},{4});
        for (U k=0;k<4;++k) {
            Call(Slot(P(&a),9),{0,P(&a)},{k/2-1});
            marker32::Markers items;
            Resize(P(&items),k);
            for (auto* p=items.begin;p!=items.end;++p) p->x=p->y=p->z=0;
            a.Write(list,&items);
        }
    }
    void Load(FILE* f,U n) {
        Reader a(f);
        U m[3]{};
        Call(0x914aa0,{0,0,0,0,P(m)});
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Transfer(P(&a),true,P(m),i);
            Verify(P(m),{i});
        }
        Call(0x916a70,{},{P(&a),P(m),1,0});
        U first=Word(m[1])+16,last=Word(m[1]+8)+16;
        Check(m[2]==2 && Word(first+4)==Word(first+8) && Word(last+8)-Word(last+4)==80);
        Call(0x911e60,{P(m)});
    }
};
} // namespace markerrecords

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<markerrecords::Original>(argc>1?std::atoi(argv[1]):512,"markerrecords32.tmp");
}
