#include "sceneactions_fixture.h"
#include "../src/moho/UIActionSequence.h"

namespace sceneactions {
using namespace Moho::ui;
using Actions=std::vector<Action>;
static Action Make(U i) { return {Item(i),Item(i+3)}; }
static void Show(const Actions& list) {
    State(U(list.size()),U(list.capacity()));
    for (const auto& action:list) Pair(action.name,action.argument);
}
struct Native {
    Element widget;
    Actions standalone;
    void Insert(U at,U index,U) { InsertAction(standalone,at,Make(index)); }
    void Trace() {
        Show(standalone);
        Actions copy=standalone;
        Show(copy);
    }
    void Add(U key,U count,U index) {
        Actions pending;
        for (U j=0;j<count;++j) InsertAction(pending,pending.size(),Make(index+j));
        widget.AddActions(int(key),pending);
    }
    void Repeat(U key) { widget.AddActions(int(key),widget.events.at(int(key))); }
    U Groups() const { return U(widget.events.size()); }
    void Erase(U start,U end) {
        auto& events=widget.events;
        auto it=events.erase(std::next(events.begin(),start),std::next(events.begin(),end));
        std::printf(" next%08x",it==events.end()?~0u:U(it->first));
    }
    void Dump() {
        for (auto& [key,items]:widget.events) { std::printf(" %08x",U(key));Show(items); }
    }
};
} // namespace sceneactions

int main(int argc,char** argv) {
    int result=sceneactions::Run<sceneactions::Native>(argc,argv);
    for (int i:{0,1}) {
        try {
            if (i) Moho::ui::CheckEventCount(0xccccccbu);
            else Moho::SimVectorAppendCapacity<56>(0x4924924u);
            sceneactions::Check(false);
        } catch (const std::length_error& e) { std::puts(e.what()); }
    }
    return result;
}