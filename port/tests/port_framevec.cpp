#include "framevec_fixture.h"
#include "../src/moho/EntityFrameVector.h"
#include <stdexcept>
#include <string>

namespace framevec {
using namespace Moho;
template<class T> static void Limit() {
    std::vector<T> items;
    T value{};
    bool failed=false;
    try {
        InsertFrameRecords(items,0,0xffffffffu/FrameSlotWidth(&value)+1,value);
    } catch (const std::length_error& e) {
        failed=!std::strcmp(e.what(),"vector<T> too long");
    }
    Check(failed && items.empty());
}
struct Native {
    std::shared_ptr<RScmResource> owner{std::make_shared<int>(),nullptr};
    std::vector<SSTIEntityConstantData> constants;
    std::vector<STIEntityUpdate> entries;
    std::vector<EntId> hidden;
    template<class T> void Put(std::vector<T>& v,const T& input,const Case& c) {
        const auto& source=c.alias?v[c.source]:input;
        auto* slot=c.append ? &AppendFrameRecord(v,source)
                            : &*InsertFrameRecords(v,c.index,1,source);
        Check(slot==&v[c.index] && v.size()==c.old+1);
        Print(U(v.capacity()));
    }
    void Add(const Case& c) {
        EntId id{c.id};
        SSTIEntityConstantData k{id,nullptr,c.id^0x98761234u,bool(c.id&2)};
        Put(constants,k,c);
        Put(hidden,id,c);
        {
            STIEntityUpdate entry;
            entry.mId=id;
            auto& d=entry.mData;
            d.mUnknown18=int(c.id&0x7fffffff);
            Seed(d.mUnknown1C[1],c.id);
            d.mUnknown119=bool(c.id&32);
            d.mAttachments.resize(1,SSTIEntityAttachInfo{EntId{c.id^0xa8150}});
            if (c.id&64) d.mScmResource=owner;
            Put(entries,entry,c);
        }
        Print(U(owner.use_count()));
    }
    void Dump() {
        for (auto& c:constants) {
            Print(c.mEntity.value);
            Print(c.mUnknown08);
            Print(U(c.mUnknown0C));
        }
        for (auto id:hidden) Print(id.value);
        for (auto& p:entries) {
            auto& v=p.mData;
            Print(p.mId.value);
            Print(U(v.mUnknown18));
            Print(v.mUnknown1C[1]);
            Print(U(v.mUnknown119));
            Print(U(v.mAttachments.size()));
            Print(v.mAttachments[0].mEntity.value);
            Print(U(v.mScmResource.use_count()));
        }
        entries.clear();
        Check(owner.use_count()==1);
    }
};
} // namespace framevec
int main(int argc,char** argv) {
    framevec::Limit<Moho::SSTIEntityConstantData>();
    framevec::Limit<Moho::STIEntityUpdate>();
    framevec::Limit<Moho::EntId>();
    return framevec::Run<framevec::Native>(argc,argv);
}
