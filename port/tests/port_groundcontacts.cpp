#include "groundcontacts_fixture.h"
#include "../src/moho/GroundContacts.h"

namespace contacts {
struct Native {
    Moho::GroundContacts v;
    void Insert(U pos,U len,U from,bool alias,U seed) {
        Moho::GroundContact values[25]{};
        static_assert(sizeof(values[0])==sizeof(Sample));
        if (!alias) for (U j=0;j<len;++j) {
            auto sample=Generate(seed+j);
            std::memcpy(values+j,&sample,sizeof(sample));
        }
        auto* a=alias?v.begin()+from:values;
        v.InsertRange(v.begin()+pos,a,a+len);
    }
    void Print() { Show(U(v.size()),U(v.capacity()),v.mStart==v.mOriginal,v.mStart); }
    void Reset() { v.ResetStorage(); }
};
} // namespace contacts
int main(int argc,char** argv) { return contacts::Cases<contacts::Native>(argc,argv); }
