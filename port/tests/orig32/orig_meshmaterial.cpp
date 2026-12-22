#include "unitmaterial.h"
#include "vector_unwind.h"
#include "../meshmaterial_fixture.h"

namespace meshmaterial {
using sh32::Word;
struct Original {
    static void Setup() {
        bvser32::Redirect();
        vector32::Cleanup(0x9e82b0,{0x9e831e});
    }
    static Material& New() {
        auto p=Call(0xefe00e,{},{sizeof(Material)});
        Check(Call(0x9d9e20,{},{p})==p);
        return *reinterpret_cast<Material*>(p);
    }
    static void Copy(const Input& in) {
        Material& source=New();
        Material& dest=New();
        U controls[24][3]{};
        Sheet sheets[24]{};
        U c=0;
        Check(Call(0x9e82b0,{0,P(&c)},{P(&dest)})==P(&c));
        Check(Word(c+4)==1 && Word(c+8)==1 && Word(c+12)==P(&dest));
        Check(!Call(0x9e92b0,{0,c},{0x153b4b4}));
        stats32::Init(source.file,in.text[16].c_str());
        stats32::Init(source.technique,in.text[17].c_str());
        stats32::Init(source.state,in.text[19].c_str());
        source.blend=Blend();
        source.alpha=Alpha();
        source.animateUV=bool(serial&2);
        source.mode=serial%4;
        source.ordinal=in.ordinal;
        for (U i=0;i<4;++i) source.prefix[i]=serial+i;
        if (U n=serial%9) {
            auto& d=source.defines;
            d.begin=reinterpret_cast<sh32::Define*>(Call(0xefe00e,{},{U(n*sizeof(sh32::Define))}));
            d.end=d.cap=d.begin+n;
            for (U i=0;i<n;++i) {
                stats32::Init(d.begin[i].key,in.text[i].c_str());
                stats32::Init(d.begin[i].value,in.text[18].c_str());
            }
        }
        for (U i=0;i<8;++i) {
            stats32::Init(source.samplers[i],Name(0,i).c_str());
            stats32::Init(dest.samplers[i],Name(1,i).c_str());
        }
        for (U i=0;i<24;++i) {
            sheets[i].id=i;
            controls[i][1]=2;
            controls[i][2]=1;
            (i<12?source:dest).textures[i%12]={sheets+i,P(controls[i])};
        }
        for (U i=0;i<6;++i) {
            auto& pass=source.passes[i];
            pass.programs[4]=int(serial+i);
            pass.bound=(i+serial)&1;
            pass.bindings[3]={i+55,i+77};
        }
        Check(Call(0x9da4a0,{},{P(&dest),P(&source)})==P(&dest));
        Check(Call(0x9da4a0,{},{P(&dest),P(&dest)})==P(&dest));
        Field(dest.file.c_str()); Field(dest.technique.c_str()); Field(dest.state.c_str());
        for (auto* d=dest.defines.begin;d!=dest.defines.end;++d) {
            Field(d->key.c_str());
            Field(d->value.c_str());
        }
        Flags(dest.blend,dest.alpha,dest.animateUV);
        Flags(dest.mode,dest.ordinal);
        Flags(dest.prefix[0],dest.prefix[1]); Flags(dest.prefix[2],dest.prefix[3]);
        for (auto& name:dest.samplers) Field(name.c_str());
        for (auto& t:dest.textures) Value(t.sheet->id);
        for (auto& t:controls) Value(t[1]);
        for (U i=0;i<6;++i) {
            auto& pass=dest.passes[i];
            Check(pass.bindings[3].stages==i+55 && pass.bindings[3].sampler==i+77);
            Flags(pass.programs[4],pass.bound);
        }
        Call(0x9e9400,{0,0,0,0,P(&source)});
        Check(!--Word(c+4));
        Call(0x9e9290,{0,c});
        Check(!--Word(c+8));
        Call(0x9e9310,{0,c},{1});
        for (auto& ref:controls) Check(ref[1]==1 && ref[2]==1);
    }
    static void Sort(Sample s) {
        static Material materials[MaxCount]{};
        U controls[MaxCount][3]{};
        struct Pair { Material* value;U* refs; } values[MaxCount]{};
        for (U i=0;i<s.n;++i) {
            controls[i][1]=2;
            controls[i][2]=1;
            materials[i].mode=s.Key(i);
            values[i]={materials+i,controls[i]};
        }
        U first=P(values),last=P(values+s.n);
        Call(0x9e8330,{},{first,last,U(s.budget),0});
        auto trace=[&] {
            for (U i=0;i<s.n;++i) {
                U index=U(values[i].value-materials);
                Check(index<s.n && values[i].refs==controls[index] && controls[i][1]==2);
                Value(index);
            }
        };
        trace();
        std::putchar(' ');
        Call(0x9ea580,{},{first,last,0});
        Call(0x9eb0f0,{},{first,last,0});
        trace();
    }
};
} // namespace meshmaterial

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshmaterial::Run<meshmaterial::Original>(argc,argv);
}
