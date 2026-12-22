#include "ref_view.h"
#include "../templatecopy_fixture.h"
#include <memory>

namespace templatecopy {
struct Entry {
    U x,y,z,id;
    reftest::Text name;
};
static_assert(sizeof(Entry)==0x2c);
struct Original {
    U view[0x3e0/4]{};
    U* entries=view+0x108/4;
    U* width=view+0x3d8/4;
    U* height=width+1;
    Original() { Call(0xa47860,{P(entries),P(entries+4)}); }
    ~Original() { Clear(); }
    void Clear() { Call(0xa8cd90,{0,0,0,0,P(view)}); }
    U Size() const { return (entries[1]-entries[0])/44; }
    U At(U i) const { return Call(0xa8ff40,{i,P(entries)}); }
    void Insert(U at,U count,U base) {
        if (!count) return;
        auto items=std::make_unique<Entry[]>(count);
        for (U i=0;i<count;++i) {
            U id=base+i;
            auto& e=items[i];
            e.id=id;
            e.x=Bits(id,0); e.y=Bits(id,1); e.z=Bits(id,2);
            auto name=Name(id);
            e.name.assign(name.data(),name.size());
        }
        Call(0xa47700,{P(entries)},{At(at),P(items.get()),P(items.get()+count)});
    }
    void Stamp() {
        *width=Bits(trial,0);
        *height=Bits(trial,1);
        for (U i=0;i<Size();++i) {
            U* data=reinterpret_cast<U*>(At(i));
            for (U j=0;j<3;++j) data[j]=Bits(data[3],j);
        }
    }
    void Trace() const {
        Header(Size(),(entries[2]-entries[0])/44,entries[0]==entries[3],*width,*height);
        for (U i=0;i<Size();++i) {
            const auto& e=*reinterpret_cast<const Entry*>(At(i));
            Item(e.id,e.x,e.y,e.z,std::string(reftest::Data(e.name),e.name.size));
        }
    }
    void Snapshot() const {
        Original next;
        Check(Call(0xa8cdf0,{P(view),P(next.width),0,0,P(next.entries)},{P(next.height)})==P(next.entries));
        next.Trace();
    }
    void Set(const Original& other) {
        Call(0xa8ce20,{P(other.entries),0,0,0,P(view)},{*other.width,*other.height});
    }
    void Erase(U first,U last) {
        U after=At(first);
        Check(Call(0xa91db0,{0,At(last),0,0,0,P(entries)},{after})==after);
    }
};
} // namespace templatecopy
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return templatecopy::Run<templatecopy::Original>(argc,argv);
}
