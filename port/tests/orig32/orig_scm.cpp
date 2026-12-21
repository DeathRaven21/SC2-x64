#include "scm_resource.h"

namespace scmtest {
using scm32::Word;
struct Original : scm32::Resource {
    Original() {
        scm32::Prepare();
        scm32::Ref first{},second{};
        Call(0x5edb80,{0,0,0,0,P(&first)});
        Call(0x5edb80,{0,0,0,0,P(&second)});
        Check(P(first.ptr)==0x18f99fc && first.ptr==second.ptr && first.control!=second.control);
        Check(first.control->strong==1 && second.control->strong==1);
        Check(Call(0x5fa810,{0,P(first.control)},{0x152e03c})==P(first.control)+16);
        Check(!Call(0x5fa810,{0,P(first.control)},{0x153b4b4}));
        auto root=Word(0x18f9a08);
        Check(Call(0x5ed6a0,{0x18f99fc},{P("Root")})==0);
        Check(Call(0x5ed6a0,{0x18f99fc},{P("root")})==~0u);
        Check(Word(root+4)==~0u && Word(0x18f9a0c)==root+136);
        Words(reinterpret_cast<void*>(root+8),108);
        std::puts("");
        Call(0x5d74e0,{P(&first)});
        Call(0x5d74e0,{P(&second)});
    }
    ~Original() {
        Call(0x10a2730);
        for (U f:{0x5edc30u,0x5edc70u}) {
            Check(Call(0x5edc10)==0x18f99fc);
            Call(f,{0,0x18f99fc,0,0,0x18f99fc},{0});
            Check(!Word(0x18f9a08) && !Word(0x18f9a18));
        }
    }
    void ExerciseStorage() {
        Check(!Call(0x5d9990,{0,P(handle.control)},{0}));
        Check(!Call(0x5d9ab0,{0,Word(mesh+0x30)},{0}));
        auto raw=Call(0xefe00e,{},{0xac});
        Check(Call(0x5d7650,{},{raw,P("copy.scm"),mesh+0x24})==raw);
        Call(0x5d9a60,{0,0,0,0,raw});
        scm32::Ref copy{};
        Call(0x5d7ab0,{P(&copy),P(&handle)});
        Check(handle.control->strong==2);
        Call(0x5d7b10,{P(&copy)});
        Call(0x5d9c20,{P(&copy),P(&handle)});
        Check(handle.control->strong==2);
        Call(0x5d9c40,{P(&copy)});
        Check(handle.control->strong==1);
        ++handle.control->weak;
        Call(0x5d8b00,{P(&handle)});
        Check(handle.control->weak==2);

        U base[10]{};
        for (U destroy:{0x5ecf80u,0x5ed120u}) {
            Check(Call(0x5ecbf0,{},{P(base),mesh})==P(base));
            Check(base[0]==0x135fd58 && base[1]==mesh && base[4]-base[3]==Word(mesh+0x50)*136);
            Call(destroy,{0,P(base)},{0});
            Check(!base[3] && !base[7]);
        }
        U bones[4]{},pairs[4]{};
        Call(0x5f15d0,{P(bones)});
        Call(0x5f16b0,{P(pairs)});
        for (U count:{2u,40u,1u,9u,0u}) {
            Call(0x5f1610,{0,count},{P(bones)});
            Call(0x5f1710,{0,count,P(pairs)});
            Check(bones[2]-bones[1]==count*136 && pairs[2]-pairs[1]==count*8);
            Check(Call(0x5f1770,{0,P(pairs)})==count);
            if (count) {
                Check(Call(0x5f16a0,{count-1,P(bones)})==bones[2]-136);
                for (U f:{0x5f1780u,0x5f1790u}) Check(Call(f,{P(pairs),0,count-1})==pairs[2]-8);
            }
        }
        Call(0x5f15e0,{0,0,0,0,P(bones)});
        Call(0x5f16c0,{0,0,0,0,P(pairs)});
        U names[4]{};
        U count=Word(mesh+0x50);
        for (U op:{0x5d66e0u,0x5d6740u}) {
            Call(op,{count+3,0,P(names)});
            Call(op==0x5d66e0 ? 0x5d6530 : 0x5d84c0,{},{op==0x5d66e0 ? header : mesh,P(names)});
            Check(Call(0x5d67b0,{0,P(names)})==count);
            for (U i=0;i<count;++i) {
                U p=Call(0x5d6730,{P(names),0,i});
                Check(!std::strcmp(reinterpret_cast<char*>(Word(p)),
                                   reinterpret_cast<char*>(Word(Word(skeleton+12)+136*i))));
            }
        }
        Call(0xbbc8a0,{},{names[1]});
        auto* sorted=reinterpret_cast<U*>(Word(skeleton+28));
        std::vector<U> reverse(count*2);
        for (U i=0;i<count;++i) {
            reverse[i*2]=sorted[2*(count-i-1)];
            reverse[i*2+1]=sorted[2*(count-i-1)+1];
            if (i) Check(Call(0x5ec660,{0,0,0,0,P(sorted+2*i),P(sorted+2*i-2)})&255);
        }
        Call(0x5f8b80,{},{P(reverse.data()),P(reverse.data()+2*count),0,0});
        Check(!std::memcmp(reverse.data(),sorted,count*8));
    }
    void Summary() {
        if (trial<8) ExerciseStorage();
        Words(reinterpret_cast<void*>(mesh+0x34),56);
        for (U p=Word(mesh+0xa0);p<Word(mesh+0xa4);p+=4) floats::Print(Word(p));
        if (Word(mesh+0x60)>5)
            Words(reinterpret_cast<void*>(Word(mesh+0x94)),Word(mesh+0x64)*20);
        Check(Call(0x5d6f60,{mesh})==Word(mesh+0x50));
        Check(Call(0x5d6f70,{mesh})==mesh+0x2c && Call(0x5d6f80,{mesh})==mesh+8);
        Check(Call(0x5d7010,{skeleton})==skeleton+0x28);
        Check(Call(0x5d6f90,{mesh})==Call(0x5d6ee0,{0,header}));
        Check(Call(0x5d6ee0,{0,header})==header+Word(header+28));
        if (Word(header+4)>5) Check(Call(0x5d6ef0,{0,header})==header+Word(header+48));
        U offset=0;
        for (U f:{0x5d6f30u,0x5d6f40u,0x5d6f20u,0x5d6f10u,0x5d6f00u,0x5d6f50u}) {
            Check(Call(f,{header})==Word(mesh+0x50+offset));
            offset+=4;
        }
        Check(Call(0x5ec4e0,{0,header})==header+Word(header+8));
        Check(Call(0x5ec530,{mesh})==header+Word(header+8));
        Check(Call(0x5ec4f0,{mesh})==Word(mesh+0x5c));
        Check(Call(0x5ec500,{mesh})==Word(mesh+0x54));
        Check(Call(0x5ed720,{skeleton})==Word(mesh+0x54));
        U bounds[6]{0x7f800000,0x7f800000,0x7f800000,0xff800000,0xff800000,0xff800000};
        for (U i=0;i<Word(mesh+0x5c);++i) {
            U v=header+Word(header+16)+68*i;
            Call(0x5d9b90,{P(bounds),v});
            if (i && i+1!=Word(mesh+0x5c)) continue;
            Check(Call(0x5d65b0,{i,header})==v && Call(0x5d65d0,{i,header})==v);
            Check(Call(0x5ec510,{i,mesh})==v);
            U delta=12;
            for (U f:{0x5d65e0u,0x5d6600u,0x5d6620u,0x5d6640u}) {
                Check(Call(f,{i,header})==v+delta);
                delta+=12;
            }
            Check(Call(0x5d65c0,{0,header,i})==header+Word(header+20)+i*4);
            Check(Call(0x5d6660,{i,header})==v+56);
            Check(Call(0x5d6680,{i,header})==v+64);
            Check(Call(0x5d66a0,{i,header},{2})==v+66);
            for (U k=0;k<4;++k) {
                U w=Word(header+20);
                U weight=w ? static_cast<unsigned char>(file[w+4*i+k]) : (k ? 0 : 255);
                Check((Call(0x5d66c0,{0,header,k,0,i})&255)==weight);
            }
        }
        Check(!std::memcmp(bounds,reinterpret_cast<void*>(mesh+0x34),24));
    }
    void Bone(U i) {
        U b=Word(skeleton+12)+136*i;
        auto* name=reinterpret_cast<const char*>(Word(b));
        std::printf("%s %d ",name,Find(name));
        Words(reinterpret_cast<void*>(b+4),132);
    }
};
} // namespace scmtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scmtest::Cases<scmtest::Original>(argc,argv);
}
