#include "construction_maps.h"

namespace constructionmaps {
struct Original : Maps {
    Original() {
        for (U f:{0x90b400,0x90c830}) {
            U empty[3]{};
            Check(Call(0x90c740,{0,0,0,0,P(empty)})==P(empty));
            Call(f,{P(empty)});
            Check(!empty[1] && !empty[2]);
        }
    }
    void Save(FILE* f,U n) {
        Writer a(f);
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Utility utility;
            U m=P(&utility);
            Fill(m,{i});
            for (auto offset:{8,0x14,0x24}) {
                U field=m+offset,owner[2]{};
                if (i%3==0) a.Write(offset==8 ? strings:offset==0x14 ? vec:names,reinterpret_cast<void*>(field));
                if (i%3==1) Check(Call(offset==8 ? 0x90f9d0:offset==0x14 ? 0x911470:0x9114b0,
                                      {0,0,0,0,0,P(&a)},{field,P(owner)})==P(&a));
                if (i%3==2) Call(offset==8 ? 0x9100e0:offset==0x14 ? 0x911780:0x9117f0,{},{P(&a),field,P(owner)});
            }
        }
        Call(Slot(P(&a),8),{0,P(&a)},{4});
        for (U k=0;k<4;++k) {
            auto text=Data::Key(k/2);
            reftest::Text key;
            key.assign(text.data(),text.size());
            Call(Slot(P(&a),2),{0,P(&a)},{P(&key)});
            U ref[2]{};
            Call(0x5a3630,{},{P(ref),k==1 || k==2 ? P(attrs.object) : 0});
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,0});
        }
    }
    void Load(FILE* f,U n) {
        Reader a(f);
        attrs.Bind(a);
        Utility utility;
        U m=P(&utility);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            for (auto offset:{8,0x14,0x24}) {
                U field=m+offset,owner[2]{};
                if (i%3==0) a.Read(offset==8 ? strings:offset==0x14 ? vec:names,reinterpret_cast<void*>(field));
                if (i%3==1) Check(Call(offset==8 ? 0x90f940:offset==0x14 ? 0x9113f0:0x911430,
                                      {P(&a)},{field,P(owner)})==P(&a));
                if (i%3==2) Call(offset==8 ? 0x9100b0:offset==0x14 ? 0x911750:0x9117c0,
                                 {0,0,0,0,P(&a)},{field,P(owner)});
            }
            Verify(m,{i});
        }
        Call(0x90dc00,{},{P(&a),m+0x24,1,0});
        U head=Word(m+0x28);
        Check(Word(m+0x2c)==2 && !Word(Word(head)+40) && Word(Word(head+8)+40)==P(attrs.object));
        std::printf("lookups %u\n",attrs.catalog.finds);
    }
};
} // namespace constructionmaps
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<constructionmaps::Original>(argc>1?std::atoi(argv[1]):512,"constructionmaps32.tmp");
}
