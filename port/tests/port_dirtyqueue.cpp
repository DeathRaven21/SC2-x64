#include "../src/moho/SimDirtyArchive.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"
#include "dirtyqueue_fixture.h"

namespace dirtyqueue {
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    Unit units[count/2];
    Entity entities[count/2+1];
    Entity* At(unsigned i) {
        return i&1 ? static_cast<Entity*>(&units[i/2]):&entities[i/2];
    }
    void Attach(unsigned i) { At(i)->mDirty.MoveToTailOf(&sim.mDirty); }
    void Save(FILE* file) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        for (unsigned i=0;i<count;++i) a.PreRegisterOwned(REF_MakeDynamic(At(i)));
        WriteDirtyEntities(a,sim);
        if (a.mResets) std::abort();
    }
    void Load(FILE* file) {
        BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        for (unsigned i=0;i<count;++i) a.PreRegister(REF_MakeDynamic(At(i)));
        ReadDirtyEntities(a,sim);
    }
    void CheckOrder(Input input) {
        auto* p=&sim.mDirty;
        for (unsigned j=0;j<=input.Size();++j) {
            auto* e=At(j ? input.Index(j-1):count);
            if (p->mNext!=&e->mDirty || p!=e->mDirty.mPrev) std::abort();
            p=p->mNext;
        }
        if (p->mNext!=&sim.mDirty || sim.mDirty.mPrev!=p) std::abort();
    }
};
} // namespace dirtyqueue

int main(int argc,char** argv) {
    Moho::Unit::RegisterReflection();
    gpg::SER_RunHelpers();
    return dirtyqueue::Run<dirtyqueue::Native>(argc,argv);
}
