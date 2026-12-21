#include "groundpass_original.h"
#include "bdf.h"
#include "../groundatlas_fixture.h"

namespace groundatlas {
struct Session {
    U words[0x208/4]{};
    U* pass=nullptr;
    File file;
    explicit Session(BaseIO& io):file(io) {}
    ~Session() {
        if (pass) {
            Call(0xa18fc0,{},{P(pass)});
            Call(0xbbc8a0,{},{P(pass)});
        }
    }
};
static_assert(offsetof(Session,file)==0x20c);
struct OriginalAtlas : Original {
    using Original::Original;
    mapbdf::Reader input;
    Session session{input};
    void Load() {
        stats32::Text path{};
        std::strcpy(path.small,"entry.win.bdf");
        path.size=13;
        path.capacity=15;
        stats32::Text slots[2]{};
        stats32::Vector<stats32::Text> paths{0,slots,slots,slots+2};
        Check((Call(0xa95f20,{0,P(&session)},{P(&path),P(&paths)})&255) && session.pass);
        Check(paths.begin==slots && paths.end<=slots+2);
        for (auto* s=slots;s<paths.end;++s) {
            Text(s->c_str());
            Call(0x4034a0,{0,P(s)});
        }
        if (auto* h=reinterpret_cast<U*>(session.pass[0])) {
            auto* mesh=reinterpret_cast<U*>(h[3]);
            auto* geometry=reinterpret_cast<U*>(session.pass[1]);
            Check(mesh[5]==geometry[2] && mesh[6]==76 && mesh[7]==geometry[4]);
        }
    }
    U Project(gpg::Plane* planes,bool enabled) {
        *reinterpret_cast<unsigned char*>(0x15268b6)=enabled;
        return Original::Project(planes,session.pass);
    }
    void RestoreHeads() {
        auto* p=session.pass;
        Call(0xa1a3e0,{0,1,0,0,0,P(p)},{1280,720});
        for (U offset:{0xcc,0xd4,0xdc,0xe4}) Check(p[offset/4]!=0);
        Call(0xa1a3d0,{P(p)});
        for (U offset:{0xcc,0xd4,0xdc,0xe4}) Check(p[offset/4]==0);
        Call(0xa1a3e0,{0,0,0,0,0,P(p)},{1280,720});
    }
    void Reset() {
        Call(0xa960b0,{0,P(&session)});
        Check(session.pass && !session.pass[0]);
    }
};
} // namespace groundatlas

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    groundpass::Install();
    if (!OrigTlsBlock()) return 3;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x1097ec0,0x1098040,0x1098090,0x1098220}) Call(f);
    int result=groundmesh::Run(argc,argv,groundatlas::Test<groundatlas::OriginalAtlas>);
    Call(0x1098fb0);
    return result;
}
