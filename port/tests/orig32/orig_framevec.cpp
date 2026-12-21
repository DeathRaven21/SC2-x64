#include "sti_variable.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../framevec_fixture.h"

namespace framevec {
using bvser32::Word;
struct Vector {
    U proxy=0,start=0,end=0,limit=0;
    U At(U i,U stride) const { return start+i*stride; }
    ~Vector() { if (start) Call(0x6213c0,{start}); }
    void Put(U addr,const Case& c,U size,U push,U insert) {
        if (c.alias) addr=At(c.source,size);
        if (c.append) {
            if (size==0x128) Call(push,{P(this)},{addr});
            else Call(push,{0,0,addr,0,0,P(this)});
        } else {
            U out=0,pos=At(c.index,size);
            U result=size==0x128 ? Call(insert,{0,0,0,0,0,P(this)},{P(&out),pos,addr})
                                 : Call(insert,{0,0,addr,0,0,P(this)},{P(&out),pos});
            Check(result==P(&out) && out==At(c.index,size));
        }
        Check(end==At(c.old+1,size));
        Print((limit-start)/size);
    }
};
struct Original {
    batch32::Control owner{0,1,1};
    Vector constants,entries,hidden;
    void Add(const Case& c) {
        U data[]{c.id,0,c.id^0x98761234u,U(bool(c.id&2))};
        constants.Put(P(data),c,16,0x7625a0,0x763730);
        hidden.Put(P(data),c,4,0x7626a0,0x763870);
        sti32::EntityPair entry{};
        entry.id=c.id;
        auto& d=entry.value;
        d.Init();
        d.i18=int(c.id&0x7fffffff);
        Seed(d.f1c[1],c.id);
        d.flags[5]=bool(c.id&32);
        Word(d.arrays.attach[0])=c.id^0xa8150;
        d.arrays.attach[1]=d.arrays.attach[0]+4;
        if (c.id&64) {
            ++owner.strong;
            d.model={nullptr,&owner};
        }
        entries.Put(P(&entry),c,0x128,0x762600,0x763790);
        d.Drop();
        Print(owner.strong);
    }
    void Dump() {
        for (U p=constants.start;p!=constants.end;p+=16) {
            Print(Word(p));
            Print(Word(p+8));
            Print(Word(p+12)&255u);
        }
        for (U p=hidden.start;p!=hidden.end;p+=4) Print(Word(p));
        for (U p=entries.start;p!=entries.end;p+=0x128) {
            auto& v=reinterpret_cast<sti32::EntityPair*>(p)->value;
            Print(Word(p));
            Print(U(v.i18));
            Print(v.f1c[1]);
            Print(U(v.flags[5]));
            Print((v.arrays.attach[1]-v.arrays.attach[0])/4);
            Print(Word(v.arrays.attach[0]));
            Print(v.model.control?v.model.control->strong:0u);
        }
        Call(0x6213a0,{entries.start,0,0,0,0,entries.end});
        Check(owner.strong==1);
    }
};
} // namespace framevec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    vector32::Cleanup(0x764410,{0x76455a,0x764566});
    vector32::Cleanup(0x764630,{0x7647f9,0x764903});
    vector32::Cleanup(0x7649c0,{0x764b0e,0x764b1a});
    vector32::Cleanup(0x767fc0,{0x768025});
    vector32::Cleanup(0x76a2c0,{0x76a328});
    int rc=framevec::Run<framevec::Original>(argc,argv);
    for (unsigned f:{0x76bfb0,0x76be30,0x621440}) {
        vector32::captured=false;
        auto entry=f==0x76be30 ? vector32::CaptureAlignedThrow:vector32::CaptureThrow;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(entry));
        Call(f);
        framevec::Check(vector32::captured);
    }
    return rc;
}
