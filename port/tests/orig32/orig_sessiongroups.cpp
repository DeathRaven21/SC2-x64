#include "world_snapshot.h"
#include "session_save.h"
#include "vector_unwind.h"
#include "../sessiongroups_fixture.h"

namespace worldselect {
static void CheckCaptureLifetime() {
    using namespace sessionser;
    vector32::Cleanup(0xa93700,{0xa9376e});
    for (U drop:{0xa8d560,0xa8d590}) {
        for (const auto* name:{"A","Named selection set with allocated storage"}) {
            U pair[8]{};
            pair[7]=15;
            Call(0x405770,{0,P(pair+1)},{P(name),U(std::strlen(name))});
            Call(drop,{0,0,0,0,P(pair)});
            VerifyInput(!pair[6] && pair[7]==15 && !(pair[2]&0xff));
        }
    }
    auto create=[] {
        U p=Call(0xefe00e,{},{16});
        Call(0xa8d530,{0,0,0,0,p});
        Insert(*reinterpret_cast<Record*>(p),{12,"a persistent selection group"});
        return p;
    };
    Shared ref;
    auto object=create();
    VerifyInput(Call(0xa92d90,{0,0,0,0,object,P(&ref)})==P(&ref));
    VerifyInput(ref.ptr==object && ref.control && Word(ref.control+4)==1);
    sessionser::Release(ref);
    VerifyInput(!ref.ptr && !ref.control);
    ref.ptr=create();
    ref.control=Call(0xefe00e,{},{16});
    VerifyInput(Call(0xa939a0,{ref.control},{ref.ptr})==ref.control);
    VerifyInput(Word(ref.control)==0x139e4cc && Word(ref.control+4)==1 &&
                Word(ref.control+8)==1 && Word(ref.control+12)==ref.ptr);
    sessionser::Release(ref);
    Call(0xa93ca0,{create()});
    Call(0xa93ca0,{0});
}

struct Session : Snapshot {
    using Snapshot::Snapshot;
    static U __thiscall NotUnit(U) { return 0; }
    static void Check(const sessionser::Shared& saved,const SavedEntries& expected) {
        VerifyInput(saved.ptr && saved.control);
        const auto& record=*reinterpret_cast<sessionser::Record*>(saved.ptr);
        VerifyInput(record.version2);
        sessionser::Verify(record,expected);
    }
    void Save(FILE* f,const SavedEntries& expected,U omit) {
        U methods[4]{0,0,0,P(reinterpret_cast<void*>(NotUnit))},other=P(methods);
        if (omit<3) map.nodes[omit].value=P(&other);
        sessionser::Shared saved;
        VerifyInput(Call(0xa8d2f0,{},{view.Address(),P(&saved)})==P(&saved));
        if (omit<3) map.nodes[omit].value=units[omit].Address();
        Check(saved,expected);
        VerifyInput(Word(saved.control)==0x139e4cc && Word(saved.control+4)==1);
        VerifyInput(!Call(0xa93a00,{0,saved.control},{0}));
        {
            bvser32::Writer a(f);
            U owner[2]{};
            Call(0xa7ddd0,{P(&saved),P(owner)},{P(&a)});
        }
        sessionser::Release(saved);
    }
    void Load(FILE* f,const SavedEntries& expected) {
        sessionser::Shared saved;
        {
            bvser32::Reader a(f);
            U owner[2]{};
            Call(0xa7dc60,{},{P(&a),P(&saved),P(owner)});
        }
        Check(saved,expected);
        view.data[0x558/4]=saved.ptr;
        view.data[0x55c/4]=saved.control;
        VerifyInput(Word(saved.control+4)==1);
        ++Word(saved.control+4);
        Call(0xa8b8a0,{},{view.Address()});
        VerifyInput(!view.data[0x558/4] && !view.data[0x55c/4] && Word(saved.control+4)==1);
        Check(saved,expected);
        sessionser::Release(saved);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        worldselect::RegisterUnitForms();
        Call(0xab27a0);
        Call(0xab2a60);
        bvser32::Redirect();
        for (uint32_t start:{0x106b3a0,0x106b3c0,0x108d660,0x108d680,0x108d8a0}) Call(start);
        Call(0xb661b0);
        worldselect::CheckCaptureLifetime();
        worldselect::RoundTrip<worldselect::Session>(rules,n,"sessiongroups32.tmp");
        for (uint32_t end:{0x10be420,0x10be330,0x10be2d0,0x10a3340,0x10a32e0}) Call(end);
    });
}
