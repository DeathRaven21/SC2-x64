#include "orig32.h"
#include <vector>

namespace fields {
struct Field {
    const char* mName;
    void* mType;
    int mOffset,mV;
    const char* mDesc;
};
static_assert(sizeof(Field)==0x14);
struct Type {
    std::vector<Field> mFields;
    void Finish() {
        uint32_t object[25]{};
        object[15]=P(mFields.data());
        object[16]=object[17]=object[15]+uint32_t(mFields.size()*sizeof(Field));
        Call(0xb5c6e0,{0,P(object)});
    }
};
}
#include "../rfieldorder_fixture.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return fields::Run(argc,argv);
}
