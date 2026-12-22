#include "vector_unwind.h"
#include "vector_length.h"
#include "../mauitexture_fixture.h"

namespace mauitest {
static U __thiscall Dimensions(U* sheet,float* result) {
    result[0]=X(sheet[1]);
    result[1]=Y(sheet[1]);
    result[2]=1;
    return P(result);
}
struct Original {
    U batch[8][5]{},sheet[8][2]{},owners[16][3]{};
    U table[2]{0,P(reinterpret_cast<void*>(&Dimensions))};
    U sources[8][5]{},v[4]{};
    Original() {
        for (U i=0;i<8;++i) {
            batch[i][1]=i;
            batch[i][3]=width[i];
            batch[i][4]=height[i];
            sheet[i][0]=P(table);
            sheet[i][1]=i;
            owners[2*i][1]=owners[2*i+1][1]=1;
            owners[2*i][2]=owners[2*i+1][2]=1;
            U row[]{P(batch[i]),P(owners[2*i]),P(sheet[i]),P(owners[2*i+1]),i&1};
            Call(0x97cec0,{P(sources[i]),P(row)});
        }
    }
    ~Original() {
        for (auto& source:sources) Call(0x97bfd0,{},{P(source)});
        for (auto& owner:owners) Check(owner[1]==1 && owner[2]==1);
    }
    U Size() const { return (v[2]-v[1])/20; }
    U At(U i) const { return v[1]+i*20; }
    void Add(U i) { Call(0x97f950,{P(v)},{P(sources[i])}); }
    void InsertRow(U at,U row) {
        U end=0;
        Check(Call(0x97fad0,{0,0,0,0,0,P(v)},{P(&end),At(at),row})==P(&end));
        Check(end==At(at));
    }
    void Insert(U at,U i) { InsertRow(at,P(sources[i])); }
    void Copy(U at,U i) { InsertRow(at,At(i)); }
    void Erase(U first,U last) {
        U end=0;
        Check(Call(0x97fb40,{},{P(v),P(&end),At(first),At(last)})==P(&end));
        Check(end==At(first));
    }
    void Range(U at,U n) { Call(0x980d80,{},{P(v),At(at),P(sources),P(sources+n),0}); }
    void Trace() {
        U h=0;
        for (U p=v[1];p<v[2];p+=20) {
            U a=vector32::Read(vector32::Read(p)+4);
            U b=vector32::Read(vector32::Read(p+8)+4);
            U flags=a|(b<<8)|((vector32::Read(p+16)&255)<<16);
            h=Hash(Hash(Hash(h,flags),CallSSE(0x97b6b0,{p})),CallSSE(0x97b6f0,{p}));
        }
        for (auto& owner:owners) h=Hash(h,owner[1]-1);
        std::printf(" %u/%u/%08x",Size(),(v[3]-v[1])/20,h);
    }
    void Finish() { Call(0x97f8d0,{P(v)}); }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    int result=mauitest::Cases<mauitest::Original>(argc,argv);
    vector32::Cleanup(0x97fce0,{0x97fe9f,0x97ff73});
    vector32::Cleanup(0x980d80,{0x980f23});
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x980000);
    mauitest::Check(vector32::captured);
    return result;
}
