#include "../src/moho/ObjectiveHud.h"
#include "../src/moho/SimVectorCount.h"
#include "objectivestore_fixture.h"

namespace objectivestore {
struct Native {
    Moho::ui::ObjectiveHud hud;
    Moho::ui::Objective target;
    explicit Native(U) {}
    void Bounds(int key) const {
        auto& tree=target.targets;
        auto it=tree.lower_bound(key);
        std::printf(" lower %d",it==tree.end()?9999:it->first);
    }
    void Trim(U offset) {
        auto& queue=hud.notifications;
        if (!queue.empty()) {
            auto it=queue.erase(std::next(queue.begin(),offset));
            std::printf(" next %d",it==queue.end()?-1:(*it)->timer);
        }
    }
    void Clear() { target.targets.clear(); }
    void Insert(U pos,U id) {
        auto& v=hud.items;
        if (v.size()==v.capacity()) v.reserve(Moho::SimVectorAppendCapacity<4>(v.size()));
        auto item=std::make_unique<Moho::ui::Objective>();
        item->timer=int(id);
        hud.notifications.push_back(item.get());
        v.insert(v.begin()+pos,std::move(item));
    }
    void Emplace(int key,U tag) {
        Moho::ui::ObjectiveTarget value;
        value.name=Name(tag);
        value.tag=int(tag);
        value.active=tag%2!=0;
        auto& tree=target.targets;
        auto pair=std::make_pair(key,value);
        auto it=tree.emplace_hint(tree.end(),pair);
        Target(it->first,it->second.name.c_str(),it->second.tag,it->second.active);
    }
    U Size() const { return U(target.targets.size()); }
    void Erase(U first,U last) {
        auto& tree=target.targets;
        auto end=std::next(tree.begin(),last);
        Check(tree.erase(std::next(tree.begin(),first),end)==end);
    }
    void Dump() const {
        std::printf(" v%u/%u",U(hud.items.size()),U(hud.items.capacity()));
        for (auto& item:hud.items) std::printf(" %d",item->timer);
        std::printf(" q%u",U(hud.notifications.size()));
        for (auto* item:hud.notifications) std::printf(" %d",item->timer);
        std::printf(" t%u",Size());
        for (auto& [k,v]:target.targets) Target(k,v.name.c_str(),v.tag,v.active);
    }
    static void Limit() {
        std::printf("maximum %u %u\n",0xffffffffu/4,0xffffffffu/88);
        try {
            Moho::SimVectorAppendCapacity<4>(0x3fffffffu);
            Check(false);
        } catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long");
            std::puts(e.what());
        }
    }
};
} // namespace objectivestore
int main(int argc,char** argv) { return objectivestore::Run<objectivestore::Native>(argc,argv); }
