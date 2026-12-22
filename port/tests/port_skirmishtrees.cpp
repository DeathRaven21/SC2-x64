#include "skirmishtrees_fixture.h"
#include "../src/moho/SkirmishMenu.h"
#include "../src/moho/UIMap.h"
#include <array>

namespace skirmishtrees {
struct Native {
    decltype(Moho::SkirmishMenu::slots) slots;
    Moho::SkirmishMenu::Levels levels;
    Moho::UICustomAI::NameFlags names;
    void Set(int key,bool set) {
        auto& flag=Moho::ui::MapSlot<8>(slots,key);
        Flag(key,flag);
        flag=set;
    }
    void AddLevel(int key,float level) { levels[key]=level; }
    void AddName(const std::string& name,bool set) { names[name]=set; }
    U Size() const { return U(slots.size()); }
    void Insert(U pos,int key,bool set) {
        auto at=slots.emplace_hint(std::next(slots.begin(),pos),key,set);
        Flag(at->first,at->second);
    }
    void Erase(U first,U last) {
        auto at=slots.erase(std::next(slots.begin(),first),std::next(slots.begin(),last));
        std::printf(" next%d",at==slots.end()?99:at->first);
    }
    void Dump() const {
        std::printf(" slots%u",Size());
        decltype(slots)::const_iterator at{};
        at=slots.begin();
        for (;at!=slots.end();++at) Flag(at->first,at->second);
    }
    void Copies(U i) {
        auto snapshot=levels;
        auto pair=std::make_pair(int(i),names);
        levels.clear();
        names.clear();
        std::printf(" levels%zu",snapshot.size());
        for (const auto& [key,value]:snapshot) Level(key,value);
        std::printf(" names%d/%zu",pair.first,pair.second.size());
        for (const auto& [name,set]:pair.second) Name(name,set);
    }
};
} // namespace skirmishtrees

int main(int argc,char** argv) {
    std::array<double,2> pair{-1.25,4.25};
    skirmishtrees::Check(&pair[0]==pair.data() && &pair[1]==pair.data()+1);
    int result=skirmishtrees::Run<skirmishtrees::Native>(argc,argv);
    Moho::ui::CheckMapSize<8>(0x1ffffffdu);
    try {
        Moho::ui::CheckMapSize<8>(0x1ffffffeu);
        skirmishtrees::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}
