#include "customaiindex_fixture.h"
#include "../src/moho/CustomAIIndex.h"
#include <iterator>

namespace customaiindex {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    OptionIndex index;
    AIOptionBase entries[12]{};
    explicit Native(U) {}
    static ui::Element* Handle(U key) { return reinterpret_cast<ui::Element*>(std::uintptr_t(key)); }
    U Id(AIOptionBase* entry) const { return entry?1+U(entry-entries):0; }
    template<class Map> auto Insert(Map& map,const typename Map::key_type& key,AIOptionBase* value,U hint) {
        return map.emplace_hint(std::next(map.begin(),hint%(map.size()+1)),key,value)->second;
    }
    void Set(U key,const std::string& name,U id,U assign,U hint) {
        auto* entry=id?entries+id-1:nullptr;
        if (assign) {
            auto& a=index.ByElement(Handle(key));
            auto& b=index.ByRequest(name);
            Value(Id(a));Value(Id(b));
            a=b=entry;
        } else {
            Value(Id(Insert(index.elements,Handle(key),entry,hint)));
            Value(Id(Insert(index.requests,name,entry,hint)));
        }
    }
    void Find(U key,const std::string& name) const {
        Value(Id(index.Find(Handle(key))));Value(Id(index.Find(name)));
    }
    void Trace() const {
        Word(U(index.elements.size()));
        for (auto& e:index.elements) { Word(U(reinterpret_cast<std::uintptr_t>(e.first)));Value(Id(e.second)); }
        Word(U(index.requests.size()));
        for (auto& e:index.requests) { Text(e.first);Value(Id(e.second)); }
    }
    template<class Map> void Remove(Map& map,U a,U b) {
        a%=map.size()+1;b%=map.size()+1;
        if (a>b) std::swap(a,b);
        auto it=map.erase(std::next(map.begin(),a),std::next(map.begin(),b));
        Value(it==map.end()?~0u:Id(it->second));
    }
    void Erase(U a,U b) { Remove(index.elements,a,b);Remove(index.requests,a,b); }
    static void Limits() {
        try { CheckMapSize<8>(0x1ffffffe);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
        try { CheckMapSize<32>(0x7fffffe);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
    }
};
} // namespace customaiindex

int main(int argc,char** argv) { return customaiindex::Run<customaiindex::Native>(argc,argv); }