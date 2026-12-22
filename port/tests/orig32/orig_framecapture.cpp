#include "bvser.h"
#include "statvalues.h"
#include "../framecapture_fixture.h"

namespace framecapture {
using bvser32::Word;
struct Ref { U value=0,*count=nullptr; };
struct Sheet {
    U table,id,counts[3]{0,1,1};
};
static Sheet sheets[4]{};
static U callbacks[56]{},resources[23]{},renderer[25]{},texture[6]{};
static U pool=P(resources),graphics=P(renderer),nextSheet=0,finish=0,finishSnap=0,head=13;
static bool available=false,snapshot=false;

static U __thiscall GetRenderer(void*) {
    Print(U(available));
    return available?P(&graphics):0u;
}
static U __thiscall GetResources(void*) { return P(&pool); }
static Ref* __thiscall HeadColor(void*,Ref* out,U i) {
    Check(!i); *out={P(&head),nullptr}; return out;
}
static void __thiscall Stretch(void*,U* from,U* to,U a,U b,U linear) {
    Check(from==&head && !a && !b && linear==U(!snapshot));
    Print(*to);
}
static Ref* __thiscall Readback(void*,Ref* out,U* target,Ref previous) {
    Print(*target);
    Print(previous.value?reinterpret_cast<Sheet*>(previous.value)->id:0u);
    if (previous.count) {
        Check(previous.count[1]==3+U(P(previous.count)==Word(snapshot?0x193731c:0x19373c4)));
        --previous.count[1];
    }
    auto& sheet=sheets[nextSheet];
    *out={P(&sheet),sheet.counts};
    ++sheet.counts[1];
    return out;
}
static Ref* __thiscall GetTexture(Sheet* self,Ref* out) {
    *out={self->id+10,nullptr};
    return out;
}
static void __thiscall Export(void*,Ref* data,const stats32::Text* file,U format,U destination) {
    Check(!format && !destination && !data->count);
    Filename(data->value,file->c_str());
}
static int __cdecl AtExit(U callback) {
    if (callback==0x10bb890) { Check(!finishSnap); finishSnap=callback; }
    else { Check(!finish && callback==0x10bae60); finish=callback; }
    return 0;
}
static stats32::Text* __cdecl Folder(stats32::Text* out) {
    stats32::Init(*out,Directory().c_str());
    return out;
}
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
struct Original {
    Original() {
        HookJump(0xf21edc,reinterpret_cast<void*>(bvser32::Print));
        HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
        HookJump(0xacc150,reinterpret_cast<void*>(Folder));
        Word(0x1937314)=1;
        Word(0x18f9760)=P(callbacks);
        callbacks[1]=Fn(GetRenderer);
        callbacks[14]=Fn(GetResources);
        callbacks[26]=Fn(HeadColor);
        callbacks[55]=Fn(Stretch);
        resources[22]=Fn(Readback);
        renderer[24]=Fn(Export);
        texture[5]=Fn(GetTexture);
        for (U i=1;i<4;++i) {
            sheets[i].table=P(texture);
            sheets[i].id=i;
        }
        Check(Call(0x9fd99d)==0x9fd97a);
    }
    static void String(U at,const std::string& value) {
        Call(0x405770,{0,at},{P(value.c_str()),U(value.size())});
    }
    void Begin(const Trial& s) {
        Word(0x18ca568)=s.start;
        Word(0x18c98ac)=s.remaining;
        String(0x1529f60,s.stamp);
        String(0x1529f7c,s.folder);
    }
    void Capture(bool ready,U target,U pick) {
        available=ready;
        nextSheet=pick;
        Call(0x9fd750,{},{P(&target)});
        Print(Word(0x18ca568)); Print(Word(0x18c98ac)); Print(Call(0x9fd740));
        for (U i=1;i<4;++i) Print(sheets[i].counts[1]);
    }
    void Projection(const Picture& p) {
        Word(0x15268d4)=p.rows;
        Word(0x15268d8)=p.columns;
        U camera[0x11c/4]{},result[16]{};
        std::memcpy(camera+0xdc/4,p.matrix,sizeof p.matrix);
        Call(0x9fec90,{P(result),P(camera)},{U(p.row),U(p.column)});
        Print(result);
    }
    void Snapshot(const Picture& p,bool ready,U value,U pick) {
        Word(0x18f9530)=p.sequence;
        available=ready; nextSheet=pick; snapshot=true;
        U counts[3]{0,2,1};
        Call(0x9feeb0,{},{U(p.row),U(p.column),U(p.single),P(&value),P(counts)});
        Check(counts[1]==1);
        Print(Word(0x18f9530));
        for (U i=1;i<4;++i) Print(sheets[i].counts[1]);
        snapshot=false;
    }
    void Finish() {
        if (finishSnap) Call(finishSnap);
        if (finish) Call(finish);
        for (U i=1;i<4;++i) Check(sheets[i].counts[1]==1);
        Call(0x4034a0,{0,0x1529f60});
        Call(0x4034a0,{0,0x1529f7c});
    }
};
} // namespace framecapture
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return framecapture::Run<framecapture::Original>(argc,argv);
}
