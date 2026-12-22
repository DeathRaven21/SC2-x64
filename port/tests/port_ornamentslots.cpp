#include "ornamentslots_fixture.h"
#include "UserOrnaments.h"

namespace ornamentslots {
using Moho::UserOrnaments;
using Slots=UserOrnaments::Slots;
struct Tracked : UserOrnaments::Item {
    explicit Tracked(U n) { id=n; }
    ~Tracked() { Release(id); }
};
struct Native {
    Slots slots;
    std::shared_ptr<UserOrnaments::Item> root[7];
    static void Setup() {
        Slots test;
        try {
            UserOrnaments::Insert(test,0,0x20000000u,{});
            Check(false);
        } catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && test.empty());
        }
    }
    static void Finish() {}
    Native() {
        for (U i=1;i<=6;++i) {
            root[i].reset(new Tracked(i));
            Check(!std::get_deleter<std::default_delete<Tracked>>(root[i]));
        }
        std::unique_ptr<Tracked> pending(new Tracked(7));
    }
    U Size() const { return U(slots.size()); }
    U Capacity() const { return U(slots.capacity()); }
    U Read(U i) const { return slots[i] ? 256*slots[i]->id+U(slots[i].use_count()) : 0; }
    void Insert(U i,U count,U which,bool alias) {
        UserOrnaments::Insert(slots,i,count,alias ? slots[which] : root[which]);
    }
    void Erase(U first,U last) { UserOrnaments::Erase(slots,first,last); }
    void Copy() {
        Slots copy=slots;
        Dump(*this);
        UserOrnaments::Erase(copy,0,copy.size());
    }
    void Unroot() {
        for (auto& item:root) item.reset();
        Dump(*this);
    }
};
} // namespace ornamentslots
int main(int argc,char** argv) {
    return ornamentslots::Run<ornamentslots::Native>(argc,argv);
}
