#include "animmap_native.h"
#include "animkeys_fixture.h"
#include "gpg/ByteString.h"
#include <iterator>

namespace animkeys {
using namespace Moho;
struct Native {
    animmap::Rules rules;
    UnitAnimationMap map;
    static void Init() {}
    U Size() const { return U(map.mEntries.size()); }
    void Strings(const std::string& text,U count) {
        gpg::ByteString value,copy,full;
        value.Assign(text.c_str(),count);
        copy.Assign(value.Data());
        full.Assign(text.c_str());
        Check(!copy.Data() || copy.Data()!=value.Data());
        Check(gpg::ByteString::Equal(value.Data(),copy.Data()));
        Bytes(value.Data(),count?count:U(std::strlen(text.c_str())));
        Bytes(copy.Data(),U(std::strlen(copy.Text())));
        Bytes(full.Data(),U(std::strlen(full.Text())));
    }
    void Add(const std::string& name,U mode,U payload) {
        U old=Size();
        if (!mode) map.Declare(name);
        else {
            UnitAnimationMap::Layers value{};
            for (auto& slot:value) {
                U kind=payload%3;payload/=3;
                if (kind==1) slot={UnitAnimationSlot::Pack,&rules.pack,nullptr};
                if (kind==2) slot={UnitAnimationSlot::Raw,nullptr,&rules.one};
            }
            if (mode==1) map.mEntries.emplace(name.c_str(),value);
            else {
                auto hint=mode==2?map.mEntries.begin():mode==3?map.mEntries.end():
                          std::next(map.mEntries.begin(),Size()/2);
                map.mEntries.emplace_hint(hint,name.c_str(),value);
            }
        }
        auto* slots=map.Find(name);
        Check(slots && static_cast<const UnitAnimationMap&>(map).Find(name)==slots);
        std::printf("%u%u%u",Size()-old,unsigned((*slots)[0].mKind),unsigned((*slots)[1].mKind));
    }
    void Erase(U begin,U end) {
        auto& m=map.mEntries;
        auto at=m.erase(std::next(m.begin(),begin),std::next(m.begin(),end));
        Check(at==std::next(m.begin(),begin));
    }
    void Trace() const {
        std::printf(" %u:",Size());
        for (auto& e:map.mEntries) {
            Name(e.first.c_str());
            for (auto& v:e.second) {
                Check((v.mKind==UnitAnimationSlot::Pack)==bool(v.mPack));
                Check((v.mKind==UnitAnimationSlot::Raw)==bool(v.mRaw));
                std::printf("%u",unsigned(v.mKind));
            }
        }
        std::printf(" ");
    }
};
} // namespace animkeys

int main(int argc,char** argv) {
    return animkeys::Cases<animkeys::Native>(argc,argv);
}
