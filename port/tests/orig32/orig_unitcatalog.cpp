#include "unit_types.h"
#include "catalog_tree.h"
#include "weapon.h"
#include "../unitcatalog_fixture.h"

namespace unitcatalog {
using namespace blueprint32;
struct Driver {
    Environment env;
    U rules[0x1f8/4]{0x135e86c};
    U root[2]{P(root),P(root)};
    rulecatalog::Tree weapons;
    std::vector<U> entries;
    std::vector<unsigned char> converted;
    Driver() {
        rules[0x3c/4]=P(env.vm.wrapper);
        rules[0x54/4]=P(root);
        Word(P(OrigTlsBlock())+4)=P(rules);
        Call(0x500e80,{0x1528284,0,0,0,0,P(env.vm.wrapper)});
        blueprint32::Run(env.vm,"__blueprints={}");
    }
    ~Driver() {
        for (U w:entries) Call(Slot(w,2),{0,w},{1});
        Call(0x566d30,{},{P(rules)+0x50});
        Word(P(OrigTlsBlock())+4)=0;
    }
    void Input() {
        U tmp[5]{};
        Call(0x46f450,{0,P(tmp)},{P(env.vm.wrapper),U(-1)});
        Set(env.L,tmp,"input");
        Release(tmp);
    }
    void Footprints() {
        Input();
        Call(0x426690,{},{env.L,1});
        blueprint32::Run(env.vm,"SpecFootprints(input)");
    }
    void AddWeapon(const std::string& key) {
        reftest::Text text;
        text.assign(key.data(),key.size());
        U w=P(std::calloc(1,weapon32::Size));
        Check(Call(0x5a8050,{0,P(&text)},{w,P(rules)})==w);
        Check(Word(w+0x5c)==entries.size());
        Input();
        converted.push_back(env.Apply(w,Lookup(weapon32::Descriptor)));
        blueprint32::Run(env.vm,"__blueprints["+std::to_string(entries.size())+"]=input");
        weapons.Add(key,reinterpret_cast<void*>(w));
        entries.push_back(w);
        rules[0x1e0/4]=P(entries.data());
        rules[0x1e4/4]=P(entries.data()+entries.size());
        rules[0x1e8/4]=P(entries.data()+entries.capacity());
    }
    void Link() { weapons.Finish(P(rules)+0x11c); }
    std::string Unit(const std::string& id) {
        reftest::Text text;
        text.assign(id.data(),id.size());
        U raw[0x900/4]{},obj=P(raw),type=Lookup(0x1539c60);
        Check(Call(0x590ad0,{0,P(rules)},{obj,P(&text)})==obj);
        Check(env.Apply(obj,type));
        entitytest::trace.clear();
        Call(Slot(obj,3),{0,obj});
        std::string result=U32((Word(obj+0x8e8)-Word(obj+0x8e4))/4);
        for (U p=Word(obj+0x8e4);p!=Word(obj+0x8e8);p+=4) {
            U w=Word(p),ordinal=Word(w+0x5c);
            Check(Call(0x5b6f60,{0,P(rules)},{ordinal})==w);
            U tmp[5]{};
            Check(Call(0x55b530,{0,0,0,0,w,P(tmp)},{P(env.vm.wrapper)})==P(tmp));
            Call(0x4267e0,{0,P(tmp)});
            result+=U32(ordinal)+U32(converted.at(ordinal))+bpdata::Text(bpdata::Export(env.L,-1));
            Call(0x426690,{},{env.L,1});
            Release(tmp);
        }
        result.append(reinterpret_cast<char*>(obj+0xdc),32);
        result+=env.Snapshot(obj,type);
        Call(Slot(obj,2),{0,obj},{0});
        return result;
    }
};
} // namespace unitcatalog

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv)) || !OrigTlsBlock()) return 2;
    script32::Runtime runtime;
    unit32::Register();
    weapon32::RegisterWeapon();
    Call(0x1066540);
    Call(0x5acf10);
    Call(0xb661b0);
    int result=unitcatalog::Run<unitcatalog::Driver>(argc,argv);
    entitytest::Shutdown();
    return result;
}
