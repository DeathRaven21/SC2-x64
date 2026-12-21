#include "cmdlist_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/CommandList.h"

namespace cmdlist {
using namespace Moho;
using namespace gpg;
static RType *list,*weak;
struct Native {
    CUnitCommand objects[slots];
    CUnitCommandIL immediate;
    CUnitCommandList& v=immediate.mCommands;
    const RIndexed* idx=list->IsIndexed();
    static void Init() {
        COMMAND_RegisterList();
        SER_RunHelpers();
        list=bptest::Describe<CUnitCommandList>();
        weak=RTYPE_Of<WeakPtr<CUnitCommand>>();
        Check(weak==RTYPE_Of<ScopedWeakPtr<CUnitCommand>>());
    }
    static void Finish() {}
    void Push(U i) { immediate.Append(i<slots ? objects+i:nullptr); }
    void Reserve(U count) { ReserveCommands(v,count); }
    void Resize(U n) { idx->SetCount(&v,n); }
    void CheckList() {
        auto count=v.size(),cap=v.capacity();
        auto* begin=v.data();
        CUnitCommandList other;
        other.swap(v);
        Check(v.empty() && other.size()==count && other.data()==begin);
        other.swap(other);
        v.swap(other);
        Check(other.empty() && v.size()==count && v.data()==begin && v.capacity()==cap);
        Check(idx->GetCount(&v)==int(v.size()));
        bptest::Lexical(list,&v);
        for (U i=0;i<v.size();++i) {
            auto ref=idx->SubscriptIndex(&v,i);
            Check(ref.mObj==&v[i] && ref.mType==weak);
            auto copy=REF_Make(&v[i]);
            Check(copy.mObj==ref.mObj && copy.mType==weak);
            auto* obj=v[i].Get();
            Show(obj ? U(obj-objects):slots);
        }
        for (auto& cmd:objects) {
            std::putchar('/');
            for (auto* p=cmd.mWeakHead;p;p=p->mNext) {
                U j=0;
                while (j<v.size() && p!=&v[j]) ++j;
                Check(j<v.size());
                Show(j);
            }
        }
    }
    void Save(FILE* f) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& c:objects) w.PreRegisterOwned(REF_MakeDynamic(&c));
        w.Write(list,&v,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& c:objects) r.PreRegister(REF_MakeDynamic(&c));
        r.Read(list,&v,nullptr);
    }
};
} // namespace cmdlist

int main(int argc,char** argv) {
    return cmdlist::Cases<cmdlist::Native>(argc>1?std::atoi(argv[1]):256,"cmdlist64.tmp");
}
