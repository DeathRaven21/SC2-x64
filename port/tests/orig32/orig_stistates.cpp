#include "sti_states.h"
#include "../stistates_fixture.h"

namespace stistates {
using sti32::Word;
using sti32::Slot;
using sti32::slots;
static U types[5],id;
struct Original {
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        for (U f:{0x608900,0x608950,0x608980,0x609c80,0x6089b0}) Call(f);
        for (auto& s:slots)
            for (U f:{s.helper,s.unlink,s.base,s.unlink+48}) Call(f);
        sti32::RegisterStates();
        id=bvser32::Lookup(0x153cfe0);
        Check(id && Word(id+8)==4 && !Word(id+0x1c) && !Word(id+0x14));
        Describe(0,reinterpret_cast<const char*>(Call(Slot(id,3),{0,id})),nullptr,4,Word(id+12));
        for (U i=0;i<5;++i) {
            const auto& s=slots[i];
            U t=types[i]=bvser32::Lookup(s.descriptor);
            Check(t && (!s.lookup || t==Call(s.lookup)) && Call(Slot(t,8),{0,t})==t);
            Check(!Word(t+0x1c) && !Word(t+0x14));
            Describe(i,reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),
                     reinterpret_cast<const char*>(Word(t+0x64)),Word(t+8),Word(t+12));
            for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
                Token(i,reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
        }
        Call(0xb661b0);
        Check(Word(id+0x1c)==0x608910 && Word(id+0x14)==0x608930);
        for (U i=0;i<5;++i) {
            auto t=types[i];
            Check(Word(t+0x1c)==slots[i].load && Word(t+0x14)==slots[i].load+32);
        }
    }
    static void Finish() {
        for (U i=5;i--;) {
            auto t=types[i];
            for (U fn:{Slot(t,2),Slot(t,2)+32}) {
                U tmp[30]{};
                Call(0x41f430,{},{P(tmp)});
                tmp[0]=Word(t);
                Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
                Check(tmp[0]==0x131f4a4);
            }
            Call(slots[i].exit+16);
            Call(slots[i].exit);
            Check(Word(t)==0x131f4a4 && !Word(t+0x6c));
        }
        for (U fn:{0x608860,0x6088c0}) {
            U tmp[25]{};
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(id);
            Call(fn,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        Call(0x10a3340);
        Call(0x10a32e0);
        Check(Word(id)==0x131f4a4);
    }
    static bool Parse(U k,const std::string& text,int& result) {
        U t=types[k],ref[]{P(&result),t};
        return Call(Slot(t,5),{0,t},{P(ref),P(text.c_str())})&255;
    }
    static std::string Lexical(U k,int value) {
        U t=types[k],ref[]{P(&value),t};
        stats32::Text str{};
        Call(Slot(t,4),{0,t},{P(&str),P(ref)});
        return stats32::Take(str);
    }
    static void Serialize(FILE* f,const std::vector<int>& values) {
        {
            bvser32::Writer a(f);
            for (U i=0;i<values.size();++i) {
                int v=values[i];
                a.Write(types[i%5],&v);
                U value=~U(v);
                a.Write(id,&value);
            }
        }
        std::rewind(f);
        bvser32::Reader a(f);
        for (U i=0;i<values.size();++i) {
            int v=0;
            a.Read(types[i%5],&v);
            U value=0;
            a.Read(id,&value);
            Check(value==~U(v));
            Check(v==values[i]);
        }
    }
};
} // namespace stistates

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return stistates::Run<stistates::Original>(argc,argv,"stistates32.tmp");
}
