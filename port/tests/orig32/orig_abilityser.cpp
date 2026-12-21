#include "abilitybp.h"
#include "../abilityser_fixture.h"
#include <vector>

namespace abilityser {
using namespace ability32;

struct Driver {
    U type=Lookup(0x15342b4);
    rules32::Rules rules{0x9c};
    Spec other;
    std::vector<Ability*> objects;
    void Metadata() {
        U t=rules.ref[1];
        std::printf("%s %d\n",Name(t),int(Word(t+12)));
        for (int pass=0;pass<2;++pass) {
            U copy[25]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(t);
            Call(Slot(t,9),{0,P(copy)});
            if (pass) Call(0x5b7690,{0,0,0,0,P(copy)});
            else Call(Slot(t,2),{0,P(copy)},{0});
            Check(copy[0]==0x131f4a4);
        }
        stats32::Text text;
        Check(Call(0x54ef50,{P(&text)})==P(&text));
        Check(text.capacity==15 && !text.size && !*text.c_str() && Call(0x54ef40,{P(&text)})==P(text.c_str()));
        for (U a:{0x5b76d0u,0x548170u,0x548890u,0x5488a0u}) Call(a);
        for (U a:{0x547ee0u,0x547f30u,0x5487d0u,0x547f60u,0x547ff0u,0x548020u,0x548830u,0x548050u}) Call(a);
        Check(Word(0x18d0540)==0x18d0540 && Word(0x18cfc68)==0x18cfc68);
        Check(Word(type+0x10)==0x547f10 && Word(type+0x18)==0x548080 && Word(type+0x50)==0x54bb30);
        U stats=Call(0x5488b0);
        ++Word(stats+0x24);
        Call(0x548180);
        Check(!Word(stats+0x24));
    }
    void Save(FILE* file,int count) {
        bvser32::Writer out(file);
        rules.Bind(out);
        U archive=P(&out),owner[2]{},p=P(&rules);
        Check(Call(0x54bb00,{P(&p),P(owner)},{archive})==archive);
        Check(Call(0x54dd40,{P(owner),0},{archive})==archive);
        Call(0x54c840,{P(&p),P(owner),0,0,0,archive});
        for (int i=0;i<count;++i) {
            auto* item=static_cast<Ability*>(std::calloc(1,sizeof(Ability)));
            item->Init(other,"NOT_THIS_ID");
            item->rules=P(&rules);
            auto key=Key(i);
            Call(0x405770,{0,P(&item->resourceId)},{P(key.data()),U(key.size())});
            Check(Call(0x54ef40,{P(&item->resourceId)})==P(item->resourceId.c_str()));
            objects.push_back(item);
            U ref[]={P(item),type};
            for (int j=0;j<2;++j) Call(0xb66e90,{0,0,0,0,0,archive},{P(ref),1,0});
        }
    }
    void Load(FILE* file,int count) {
        bvser32::Reader in(file);
        rules.Bind(in);
        U archive=P(&in),owner[2]{},p=0;
        Check(Call(0x54bb50,{P(owner),archive,0,0,0,P(&p)})==archive && p==P(&rules));
        Check(Call(0x54c830,{P(owner),0,0,0,archive,P(&p)})==archive && !p);
        Check(Call(0x54dce0,{P(owner),0,0,0,archive,P(&p)})==archive && p==P(&rules));
        for (int i=0;i<count;++i) {
            rules.reply=i%5 ? P(objects[i]) : 0;
            U first=0;
            for (int j=0;j<2;++j) {
                U record=Call(0xb66610,{},{archive,0});
                if (!j) first=record;
                Check(record==first && Word(record)==rules.reply && Word(record+4)==type && Word(record+16)==2);
            }
            Check(rules.finds==i+1 && !rules.resolves);
            std::printf("%d %s %d\n",rules.finds,rules.lookup.c_str(),rules.reply!=0);
        }
    }
    void Drop() {
        for (auto* item:objects) Call(Word(type+0x50),{},{P(item)});
        Call(0x54bb30,{},{0});
        Check(!Word(Call(0x5488b0)+0x24));
    }
};
} // namespace abilityser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ability32::RegisterAbility();
    int rc=abilityser::Run<abilityser::Driver>(argc>1 ? std::atoi(argv[1]) : 256,"abilityser32.tmp");
    Call(0x109dcb0);
    Call(0x109dc80);
    Call(0x109dc20);
    Call(0x10a1950);
    ability32::EndTypes();
    return rc;
}
