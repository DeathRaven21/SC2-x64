#include "../src/moho/StatReflect.h"
#include "gpg/Archive.h"
#include "float_fixture.h"

namespace {
using Node = Moho::StatItem;
using Stats = Moho::Stats<Node>;
struct Tree { Stats data; };
Node* Lookup(Stats& s,const char* path) { return s.GetItem(path); }
void Sample(Node& n) { Moho::SampleStats(n,19); }
unsigned History(Node& n) { return unsigned(n.mHistory.size()); }
void Text(Node& n,const char* s,const char* prev) {
    n.mString=s;
    n.mPrevString=prev;
}
void RemoveRoot(Stats& s) { delete s.mRoot; s.mRoot=nullptr; }
gpg::RType *itemType,*treeType;

void Info(gpg::RType* t,unsigned size) {
    unsigned slots=0;
    for (unsigned i=0;i<6;++i) if (t->mFuncs[i]) slots|=1u<<i;
    std::printf("%s %d %d %x %d %d %d %d",t->GetName(),gpg::RTYPE_FindNamed(t->GetName())==t,t->mVersion,
                slots,unsigned(t->mSize)==size,t->mSerLoad!=nullptr,t->mSerSave!=nullptr,t->mSerLoadConstruct!=nullptr);
    if (auto* e=static_cast<const gpg::REnumType*>(t->IsEnumType())) {
        std::printf(" %s",e->mPrefix);
        for (auto& v:e->mEnums) std::printf(" %s=%d",v.mName,v.mValue);
    }
    std::putchar('\n');
}

void Setup() {
    Moho::STATS_RegisterReflection();
    Moho::STATS_RegisterReflection();
    itemType=gpg::RTYPE_Of<Node>();
    treeType=gpg::RTYPE_Of<Stats>();
    for (int phase=0;phase<2;++phase) {
        if (phase) gpg::SER_RunHelpers();
        Info(gpg::RTYPE_Of<Moho::EStatType>(),4);
        Info(gpg::RTYPE_Of<Moho::EPulseMode>(),4);
        Info(itemType,sizeof(Node));
        Info(treeType,sizeof(Stats));
    }
    alignas(Node) unsigned char mem[sizeof(Node)];
    using Fn=gpg::RRef* (*)(gpg::RRef*,void*);
    gpg::RRef ref;
    for (void* p:{static_cast<void*>(mem),static_cast<void*>(nullptr)}) {
        auto* out=reinterpret_cast<Fn>(itemType->mFuncs[3])(&ref,p);
        if (out!=&ref || ref.mType!=itemType || ref.mObj!=p) std::abort();
        if (p) {
            std::puts(static_cast<Node*>(ref.mObj)->mName.c_str());
            reinterpret_cast<void (*)(void*)>(itemType->mFuncs[5])(ref.mObj);
        }
    }
    ref=itemType->NewRef();
    std::puts(static_cast<Node*>(ref.mObj)->mName.c_str());
    ref.Delete();
    reinterpret_cast<void (*)(void*)>(itemType->mFuncs[2])(nullptr);
    reinterpret_cast<void (*)(void*)>(treeType->mFuncs[2])(nullptr);
}

void Save(FILE* file,Stats& s,unsigned mode) {
    gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
    if (mode==1) {
        auto r=gpg::REF_MakeDynamic(&s);
        a.WritePointer(r,gpg::kTrackOwned,nullptr);
        a.WritePointer(r,gpg::kTrackUnowned,nullptr);
    } else if (mode==2) a.Write(itemType,s.Root(),nullptr);
    else if (mode==3) a.WritePointer(gpg::REF_MakeDynamic(s.Root()),gpg::kTrackOwned,nullptr);
    else if (mode==5) itemType->mSerSave(&a,s.Root(),0,nullptr);
    else a.Write(treeType,&s,nullptr);
}
void Load(FILE* file,Stats& s,unsigned mode);
} // namespace

#include "statreflect_script.inc"

namespace {
void Load(FILE* file,Stats& s,unsigned mode) {
    gpg::BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
    if (mode==1) {
        auto* first=a.ReadPointer(nullptr);
        auto* again=a.ReadPointer(nullptr);
        std::printf("%d %d %d ",first==again,first->mType==treeType,first->mState);
        Trace(static_cast<Stats*>(first->mObj)->Root());
    } else if (mode==2) a.Read(itemType,s.Root(),nullptr);
    else if (mode==3) treeType->mSerLoad(&a,&s,1,nullptr);
    else if (mode==5) itemType->mSerLoad(&a,s.Root(),0,nullptr);
    else a.Read(treeType,&s,nullptr);
}
} // namespace

int main(int argc,char** argv) {
    return Run(argc>1?std::atoi(argv[1]):1000,"statreflect_port.tmp");
}
