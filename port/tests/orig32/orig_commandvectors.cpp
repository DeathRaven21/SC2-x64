#include "command_vectors.h"
#include "blueprint_types.h"
#include "../commandvectors_fixture.h"

namespace commandvectors {
using namespace bvser32;
using cmd32::Vector;
static U types[2],index[2];

struct Original {
    Vector ids{},cells{};
    Original() { ids.Init(); cells.Init(); }
    ~Original() { ids.Reset(0x605ae0); cells.Reset(0x605a70); }
    static void Init() {
        Redirect();
        for (auto f:{0x106b3a0,0x106b3c0}) Call(f);
        cmd32::RegisterVectors();
        Call(0xb661b0);
        for (U k=0;k<2;++k) {
            types[k]=bptest::Describe(k?0x153d02c:0x153cffc,16);
            U t=index[k]=Call(Slot(types[k],6),{0,types[k]});
            Check(t==types[k]+0x64);
        }
    }
    static void Finish() {
        for (U t:types) bptest::ReleaseType(t);
        cmd32::ReleaseVectors();
        Call(0x10a3340);
        Call(0x10a32e0);
    }
    void Trace(Vector& v,bool cell) {
        U idx=index[cell],t=Lookup(cell?0x1534664:0x153cfe0);
        Check(Call(Slot(idx,1),{0,idx},{P(&v)})==v.size());
        Begin(v.size(),(v.capacity-v.first)/4,v.first==v.original);
        for (U i=0;i<v.size();++i) {
            U ref[2]{},other[2]{};
            Call(Slot(idx,0),{0,idx},{P(ref),P(&v),i});
            Call(cell?0x603f70:0x603f40,{P(&v[i]),0,0,0,P(other)});
            Check(ref[0]==P(&v[i]) && ref[1]==t && !std::memcmp(ref,other,8));
            Show(v[i]);
        }
        bptest::Lexical(types[cell],P(&v));
    }
    void Build(U i) {
        for (U k=0;k<2;++k) {
            auto& v=k?cells:ids;
            v.Resize(k,(i+3*k)%9);
            Trace(v,k);
            for (U j=0;j<v.size();++j) v[j]=Value(i,j+k);
            v.Resize(k,(i*5+k)%11);
            Trace(v,k);
            U data[11]{};
            Check(Call(k?0x6055a0:0x6052d0,{0,v.first,v.end},{P(data)})==P(data)+4*v.size());
            Check(!std::memcmp(data,reinterpret_cast<void*>(v.first),v.size()*4));
        }
        Vector copy{};
        Call(0x605990,{0,0,P(&cells)},{P(&copy)});
        U added[]{Value(i,12),Value(i,13),Value(i,14)};
        for (U n:{3u,1u,2u})
            Call(0x605690,{copy.first+4*(copy.size()/(n+1))},{P(&copy),P(added),P(added+n)});
        Trace(copy,true);
        Call(0x6058c0,{},{P(&cells),P(&copy)});
        copy.Resize(true,i%4);
        Call(0x6058c0,{},{P(&cells),P(&copy)});
        Trace(cells,true);
        copy.Reset(0x605a40);
        ids.Resize(false,i%13);
        cells.Resize(true,(i*7)%13);
        Trace(ids,false);
        Trace(cells,true);
    }
    void Save(FILE* f) {
        Writer w(f);
        w.Write(types[0],&ids);
        w.Write(types[1],&cells);
    }
    void Load(FILE* f) {
        Reader r(f);
        ids.Reset(0x605b10);
        cells.Reset(0x605a70);
        ids.Resize(false,3);
        cells.Resize(true,4);
        r.Read(types[0],&ids);
        r.Read(types[1],&cells);
        Trace(ids,false);
        Trace(cells,true);
    }
};
} // namespace commandvectors
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return commandvectors::Cases<commandvectors::Original>(argc>1?std::atoi(argv[1]):256,"commandvectors32.tmp");
}
