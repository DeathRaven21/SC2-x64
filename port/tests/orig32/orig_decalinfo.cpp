#include "decal_info.h"

namespace decalinfo {
struct List {
    U words[3]{0,P(head),0};
    U head[2]{P(head),P(head)};
    ~List() { Call(0x8b45a0,{},{P(words)}); }
    void Append(const Info& v) {
        U node=Call(0x8b4d20,{},{P(head),head[1],P(v.words)});
        Call(0x8b4db0,{0,P(words),0,0,0,node});
        head[1]=node;
        Word(Word(node+4))=node;
    }
};
struct Original {
    U info,list;
    Original() {
        Redirect();
        for (U f:{0xb5d550,0xb5e800,0xb5ea60,0x1066fe0,0x1067000,
                  0x8b0890,0x8b08c0,0x8b21f0,0x8b08f0}) Call(f);
        RegisterInfo();
        Call(0xb661b0);
        info=bptest::Describe(0x155f750,0x90);
        list=bptest::Describe(0x155f770,12);
        Check(info==Call(0x8b34b0));
        bptest::ReleaseType(info);
        bptest::ReleaseType(list);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(info);
        Call(0x8b0850,{P(data)});
        Call(0x8b0810,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
    }
    ~Original() {
        for (U f:{0x10b3350,0x10b3380,0x10b3200,0x10b31a0}) Call(f);
    }
    void Save(FILE* f,U n) {
        Writer a(f);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Data d{i};
            Info v;
            U p=P(v.words),owner[2]{};
            Fill(p,d,0);
            switch (i%5) {
            case 0: a.Write(info,v.words); break;
            case 1: Check(Call(0x8b54a0,{0,0,0,0,0,P(&a)},{p,P(owner)})==P(&a)); break;
            case 2: Call(0x8b5a90,{},{P(&a),p,P(owner)}); break;
            case 3: Call(0x8b0870,{},{P(&a),p,0,0}); break;
            case 4: Call(0x8b50d0,{0,0,0,0,0,P(&a)},{p}); break;
            }
            List items;
            for (U j=0;j<d.Count();++j) {
                Fill(p,d,j+1);
                items.Append(v);
            }
            a.Write(list,items.words);
        }
    }
    void Load(FILE* f,U n) {
        Reader a(f);
        List items;
        Info v;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Data d{i};
            U p=P(v.words),owner[2]{};
            Word(p+0x8c)=~i;
            switch (i%5) {
            case 0: a.Read(info,v.words); break;
            case 1: Check(Call(0x8b5460,{P(&a)},{p,P(owner)})==P(&a)); break;
            case 2: Call(0x8b5a60,{0,0,0,0,P(&a)},{p,P(owner)}); break;
            case 3: Call(0x8b0860,{},{P(&a),p,0,0}); break;
            case 4: Call(0x8b4fb0,{p,P(&a)}); break;
            }
            Verify(p,d,0);
            Check(Word(p+0x8c)==~i);
            a.Read(list,items.words);
            Check(items.words[2]==d.Count());
            bptest::Lexical(list,P(items.words));
            U j=0;
            for (U node=items.head[0];node!=P(items.head);node=Word(node)) Verify(node+8,d,++j);
            Check(j==d.Count());
        }
    }
};
} // namespace decalinfo
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<decalinfo::Original>(argc>1?std::atoi(argv[1]):512,"decalinfo32.tmp");
}
