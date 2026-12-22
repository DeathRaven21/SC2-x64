#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../iconvector_fixture.h"

namespace iconvector {
struct Count { U table=0,strong=1,weak=1; };
struct Texture { U id; Count* ref; };
struct Record {
    U entity,army,pos[3];
    Texture texture[3];
    unsigned char flag[5];
};
static_assert(sizeof(Record)==52);
struct Layer {
    Count ref[4];
    stats32::Vector<Record> data{};
    Layer() { Call(0xa62350,{P(&data)}); }
    U Size() { return Call(0xa62490,{P(&data)}); }
    U Capacity() { return data.begin ? U(data.cap-data.begin):0; }
    void Reserve(U count) { Call(0xa62370,{0,P(&data)},{count}); }
    void Place(U at,Record& entry) {
        Record* result=nullptr;
        U pos=P(data.begin)+at*52;
        Check(Call(0xa627e0,{0,0,0,0,0,P(&data)},{P(&result),pos,P(&entry)})==P(&result));
        Check(result==data.begin+at);
    }
    void Alias(U at,U index) { Place(at,data.begin[index]); }
    void Insert(U at,const Input& arg,bool append) {
        Record r{};
        Call(0xa5e380,{P(&r)});
        r.entity=arg.entity;
        r.army=arg.army;
        for (U j=0;j<3;++j) {
            r.pos[j]=arg.pos[j];
            U id=arg.id[j];
            if (id) {
                r.texture[j]={id,&ref[id-1]};
                ++r.texture[j].ref->strong;
            }
        }
        for (U j=0;j<5;++j) r.flag[j]=(arg.bits>>j)&1;
        if (append) Call(0xa624c0,{P(&data)},{P(&r)});
        else Place(at,r);
        Call(0xa5fa30,{},{P(&r)});
    }
    void Erase(U first,U last) {
        Record* it=nullptr;
        Check(Call(0xa62840,{},{P(&data),P(&it),P(data.begin+first),P(data.begin+last)})==P(&it));
        Check(it==data.begin+first);
    }
    void Clear() { Call(0xa62550,{P(&data)}); }
    void Release() {
        Call(0xa62360,{P(&data)});
        Check(!data.begin && !data.end && !data.cap);
    }
    void Dump() {
        Print(Size()); Print(Capacity());
        for (U i=0;i<Size();++i) {
            auto& r=data.begin[i];
            Check(Call(0xa624b0,{i,P(&data)})==P(&r));
            Input v{r.entity,r.army,{},{},0};
            for (U j=0;j<3;++j) {
                v.pos[j]=r.pos[j];
                v.id[j]=r.texture[j].id;
            }
            for (U j=0;j<5;++j) v.bits|=U(r.flag[j])<<j;
            Print(v);
        }
        for (auto& p:ref) { Check(p.weak==1);Print(p.strong); }
    }
};
} // namespace iconvector
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    int rc=iconvector::Run<iconvector::Layer>(argc,argv);
    vector32::Cleanup(0xa62370,{0xa62478});
    vector32::Cleanup(0xa62f00,{0xa630ac,0xa63183});
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0xa62990);
    iconvector::Check(vector32::captured);
    return rc;
}
