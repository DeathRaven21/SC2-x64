#include "GSMConnection.h"
#include "GSMGameData.h"
#include "gsmmode_fixture.h"

namespace gsmmode {
using namespace Moho;
struct Native {
    GSMConnection link;
    bool calls=false;
    explicit Native(U initial) {
        if (!initial) return;
        auto lobby=std::make_shared<GSMConnection::Lobby>();
        lobby->mode=initial;
        lobby->beginLAN=[this](const GSMGameData&,U) { calls=true; };
        lobby->beginSteam=[this](const GSMGameData&) { calls=true; };
        link.SetLobby(lobby);
        hasCallbacks=true;
    }
    bool hasCallbacks=false;
    void Activate() {
        calls=false;
        U previous=Mode();
        Check(link.Start(GSMGameData{},0));
        Check(link.Phase()==1 && calls==(hasCallbacks && (previous==1 || previous==3)));
    }
    void Set(U mode,bool available) { link.SetMode(mode,available); }
    U Mode() const { return link.Mode(); }
};
} // namespace gsmmode
int main(int argc,char** argv) { return gsmmode::Run<gsmmode::Native>(argc,argv); }
