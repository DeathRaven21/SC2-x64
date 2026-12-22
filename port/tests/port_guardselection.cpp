#include "../src/moho/UserSelectionInsert.h"
#include "guardselection_fixture.h"
#include <memory>
#include <string>

namespace guardselection {
using namespace Moho;
struct Native {
    UserEntity units[24];
    UserSelection group;
    ~Native() {
        group.clear();
        for (auto& u:units) Check(!u.mWeakHead);
    }
    void Add(U key,U target) {
        auto [it,added]=InsertUserSelection(group,units+key,target?units+target-1:nullptr);
        Check(it->first==units+key);
        Show(added);
        auto* e=it->second.Get();
        Show(e?U(e-units+1):0);
    }
    void Expire(U id) { WEAK_InvalidateAll(units[id].mWeakHead); }
    void Copy(U expire) {
        auto copy=std::make_unique<UserSelection>(group);
        Check(copy->size()==group.size());
        Expire(expire);
        for (auto it=copy->rbegin();it!=copy->rend();++it) {
            auto& [key,value]=*it;
            Check(group.at(key).Get()==value.Get());
            Show(U(key-units));
            Show(value.Get()?U(value.Get()-units+1):0);
        }
        copy.reset();
        copy.reset();
    }
    void Trace() const {
        std::putchar(' ');
        Show(U(group.size()));
        for (auto it=group.rbegin();it!=group.rend();++it) {
            Show(U(it->first-units));
            auto* e=it->second.Get();
            Show(e?U(e-units+1):0);
        }
        for (auto& u:units) {
            std::putchar('/');
            for (auto* link=u.mWeakHead;link;link=link->mNext) {
                Check(link->mOwner==&u.mWeakHead);
                for (auto& [key,value]:group) if (&value==link) Show(U(key-units));
            }
        }
    }
    static void Limits() {
        CheckUserSelectionSize(0x15555553);
        try { CheckUserSelectionSize(0x15555554);std::abort(); }
        catch (const std::length_error& ex) { Check(std::string(ex.what())=="map/set<T> too long"); }
    }
};
} // namespace guardselection
int main(int argc,char** argv) { return guardselection::Run<guardselection::Native>(argc,argv); }