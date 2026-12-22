#include "BuildTemplate.h"
#include "templatecopy_fixture.h"
#include <vector>

namespace templatecopy {
using namespace Moho;
struct Native {
    BuildTemplate value;
    void Insert(U at,U count,U base) {
        std::vector<BuildTemplate::Entry> entries;
        for (U i=0;i<count;++i) {
            U id=base+i;
            entries.push_back({{floats::FromBits(Bits(id,0)),floats::FromBits(Bits(id,1)),
                                floats::FromBits(Bits(id,2))},id,Name(id)});
        }
        if (count) value.Insert(at,entries.data(),entries.data()+count);
    }
    void Stamp() {
        value.mWidth=floats::FromBits(Bits(trial,0));
        value.mHeight=floats::FromBits(Bits(trial,1));
        for (auto& e:value.mTemplate)
            e.offset={floats::FromBits(Bits(e.index,0)),floats::FromBits(Bits(e.index,1)),
                      floats::FromBits(Bits(e.index,2))};
    }
    void Trace() const {
        auto& entries=value.mTemplate;
        Header(U(entries.size()),U(entries.capacity()),entries.IsInline(),
               floats::Bits(value.mWidth),floats::Bits(value.mHeight));
        for (auto& e:entries)
            Item(e.index,floats::Bits(e.offset.x),floats::Bits(e.offset.y),floats::Bits(e.offset.z),e.name);
    }
    void Snapshot() const { Native copy(*this); copy.Trace(); }
    void Set(const Native& other) { value=other.value; }
    void Erase(U first,U last) { value.Erase(first,last); }
    void Clear() { value.ClearTemplate(); }
};
} // namespace templatecopy
int main(int argc,char** argv) { return templatecopy::Run<templatecopy::Native>(argc,argv); }
