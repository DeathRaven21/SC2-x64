#include "sti_unit_constant.h"
#include "blueprint_types.h"
#include "unit_runtime.h"
#include "build_occupancy.h"
#include "../buildersites_fixture.h"

namespace buildersites {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;

struct Original : unit32::Setup {
    unit32::AttributesSetup attrs{*this};
    std::unique_ptr<occupancy::Spatial> spatial=std::make_unique<occupancy::Spatial>();
    unit32::Unit unit;
    U builder[9]{};
    U map=0,ptr=0;
    U Sites() const { return P(builder)+0x18; }
    Original() {
        for (U fn:{0x106da80,0x106dab0,0xb661b0}) Call(fn);
        map=bptest::Describe(0x15424d8,12);
        ptr=Call(0x65c690);
        Check(map==0x1939188 && map==Call(0x65f000));
        Check(ptr==Call(0x65b7c0) && ptr==bptest::Describe(0x15424b0,4));
        Check(Call(0x65cc50,{0,ptr})==ptr+100 && Call(0x65cc60,{0,ptr})==ptr+100);
        bptest::ReleaseType(map);
        bptest::ReleaseType(ptr);
        for (U fn:{0x65ad60,0x65bab0,0x65a190}) {
            U addr=Call(fn,{0,0,0,0,Sites()});
            Check(addr==(fn==0x65bab0?builder[7]:Sites()));
            Check(!builder[8] && Word(builder[7])==builder[7] && Word(builder[7]+8)==builder[7]);
            if (fn!=0x65a190) Call(0x65b050,{Sites()});
        }
        U example[]={13,P(attrs.object)},node=Call(0x65cd90);
        Check(node);
        Call(0x65ce00,{node,P(example)},{builder[7],builder[7],builder[7]});
        Check(Word(node+12)==13 && Word(node+16)==P(attrs.object));
        Check(!(*reinterpret_cast<unsigned short*>(node+20)));
        Call(0x65b0a0,{node});
        for (U fn:{0x65c710,0x65d7e0}) {
            U type[26]{};
            Call(0xb5cb00,{0,P(type)});
            type[0]=Word(fn==0x65c710?ptr:map);
            Call(fn,{0,0,0,0,P(type)});
            Check(type[0]==0x131f4a4);
        }
        builder[1]=unit.Obj();
        Word(unit.Obj()+0x1ac)=P(spatial->sim);
        for (U fn:{0x65ce30,0x65ce80,0x65ce90}) {
            U ops[26]{};
            Call(fn,{P(ops)});
            for (U j=0;j<5;++j) if (ops[18+j]) Check(ops[18+j]==Word(ptr+0x48+j*4));
        }
    }
    ~Original() {
        Call(0x65a240,{Sites()});
        for (U fn:{0x10a59c0,0x10a5990,0x10a5930,0x10a5900}) Call(fn);
    }
    void Pointer(bool valid) {
        U p=valid?P(attrs.object):0,ref[2]{},other[2]{};
        Check(Call(0x65e390,{},{P(ref),P(&p)})==P(ref));
        Check(ref[0]==P(&p) && ref[1]==ptr && Call(0x65e510,{},{P(ref)})==P(&p));
        Check(Call(0x65d7d0,{P(ref)})==P(&p));
        Check(Call(0x65d7a0,{P(&p),0,0,0,P(other)})==P(other));
        Check(ref[0]==other[0] && ref[1]==other[1]);
        reftest::Text text;
        Call(Slot(ptr,4),{0,ptr},{P(&text),P(ref)});
        ShowPointer({reftest::Data(text),text.size},reinterpret_cast<void*>(p));
        U idx=ptr+100;
        Check(Call(Slot(idx,1),{0,idx},{P(&p)})==U(valid));
        U target[2]{};
        Check(Call(Slot(idx,0),{0,idx},{P(target),P(&p),0})==P(target));
        Check(target[0]==p && target[1]==Lookup(0x1539c60));
        U source[]{p,target[1],0,0,1},slot=~0u;
        Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
        Check(slot==p);
        source[1]=Lookup(0x151cb20);
        Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
        Check(!slot);
        U temp[2]{};
        Check(Call(0x65ceb0,{},{P(temp)})==P(temp) && temp[0] && temp[1]==ptr);
        Call(0x65ce70,{},{temp[0]});
        Check(Call(0x65cef0,{},{P(temp),P(ref)})==P(temp) && Word(temp[0])==p && temp[1]==ptr);
        Call(0x65ce70,{},{temp[0]});
        slot=~0u;
        Check(Call(0x65cf80,{},{P(temp),P(&slot)})==P(temp) && temp[0]==P(&slot) && temp[1]==ptr && slot==~0u);
        Check(Call(0x65cfb0,{},{P(temp),P(&slot),P(ref)})==P(temp) && temp[0]==P(&slot) && temp[1]==ptr && slot==p);
        Check(Call(0x65cfb0,{},{P(temp),0,P(ref)})==P(temp) && !temp[0] && temp[1]==ptr);
    }
    void Begin(const occupancy::Query& s) {
        spatial->Begin(s);
        spatial->Clear();
        if (anires::sequence%8) spatial->Fill(s.mask,s.area,s.fill);
        std::memcpy(attrs.object+0xdc/4,&s.primary,16);
        std::memcpy(spatial->bp+0xdc/4,&s.alternate,16);
    }
    void Block() {
        for (U layer:{0,1}) spatial->Fill(layer,{0,0,16,16},true);
    }
    void Clear() {
        if (anires::sequence%2) Call(0x65a560,{Sites()});
        else Call(0x658080,{0,P(builder)});
    }
    void Set(Pos pos,U id) {
        U bp=id==1?P(attrs.object):id==2?P(spatial->bp):0;
        Call(0x658000,{0,P(builder)},{P(&pos),bp});
    }
    void Remove(Pos pos) { Call(0x658030,{0,P(builder)},{P(&pos)}); }
    U Id(U bp) const {
        Check(!bp || bp==P(attrs.object) || bp==P(spatial->bp));
        return !bp?0:bp==P(attrs.object)?1:2;
    }
    void Nearest(Vector3 point) {
        Pos pos{-1,-1};
        std::memcpy(unit.words+0xb0/4,&point,sizeof point);
        U bp=Call(0x6580b0,{0,P(builder)},{P(&pos)});
        ShowSite(pos,Id(bp));
    }
    void Dump() {
        bptest::Lexical(map,Sites());
        U p=0,end=0;
        Call(anires::sequence%2?0x65a270:0x65b910,{P(&p),Sites()});
        Call(anires::sequence%2?0x65a280:0x65b920,{P(&end),Sites()});
        Check(p==Word(builder[7]) && end==builder[7]);
        Check(Call(0x65af40,{Sites()})==end && Call(0x65afe0,{Sites()})==end+8);
        Check(Call(0x65aff0,{Sites()})==end+4 && Call(0x65ada0,{Sites()})==builder[8]);
        U count=0;
        while (p!=end) {
            auto key=Word(p+12);
            Show(key);
            Show(Id(Word(p+16)));
            U it=0;
            Check(Call(0x65aed0,{P(&it),Sites()},{P(&key)})==P(&it));
            Check(it==p && Call(0x65bc90,{Sites(),0,P(&key)})==p);
            for (U fn:{0x65a7f0,0x65b430,0x65c390,0x65c3a0}) Check(Call(fn,{P(&it)})==p+12);
            Check(Call(0x65a810,{P(&it),0,P(&end)})==1 && Call(0x65b450,{P(&it),0,P(&p)})==1);
            U next=p,old=0;
            Call(0x65c860,{0,0,P(&next),0,P(&old)});
            Check(old==p);
            Call(count%2?0x65a800:0x65b440,{0,0,0,0,P(&p)});
            Check(p==next);
            Call(count%2?0x65c3b0:0x65c850,{0,0,0,0,P(&next)});
            Check(next==it);
            ++count;
        }
        Check(count==builder[8]);
        std::putchar('\n');
    }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            buildersites::Fill(*this,i);
            if (i&1) a.Write(map,builder+6);
            else Call(0x65b560,{},{P(&a),Sites(),1,0});
        }
        Call(Slot(P(&a),8),{0,P(&a)},{4});
        for (U j=0;j<4;++j) {
            Call(Slot(P(&a),8),{0,P(&a)},{j/2});
            U ref[2]{};
            Call(0x5a3630,{},{P(ref),j==1 || j==2 ? P(attrs.object) : 0});
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,0});
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Set({32767,32767},2);
            if (i&1) a.Read(map,builder+6);
            else Call(0x65b480,{},{P(&a),Sites(),1,0});
            Dump();
        }
        Call(0x65b480,{},{P(&a),Sites(),1,0});
        Check(builder[8]==2 && !Word(Word(builder[7])+16) && Word(Word(builder[7]+8)+16)==P(attrs.object));
        Dump();
        Show(attrs.catalog.finds);
    }
};
} // namespace buildersites

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<buildersites::Original>(argc>1?std::atoi(argv[1]):256,"buildersites32.tmp");
}
