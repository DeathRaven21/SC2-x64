#include "gsmmsg_fixture.h"
#include "gsmplayer_native.h"
#include "GSMPlayerMessage.h"
#include "Message.h"

namespace gsmplayer {
using namespace Moho;

static void Trial(U i) {
    anires::sequence=i;
    GSMPlayerData p;
    Transfer(p,i,false);
    p.mUnknown08=bool(i&1);
    p.mUnknown3C=bool(i&2);
    p.mUnknown40=PacketString(i,0x40);
    p.mDifficulty=PacketString(i,0x78);
    p.mUnknown94=Metadata(i);
    CMessage message(0x48);
    CMessageStream out(message);
    Check(WriteGSMPlayerData(out,p));
    out.PutByte(char(0x78));
    Dump(message.Data(),message.Size());

    CMessageStream in(static_cast<const CMessage&>(message));
    GSMPlayerData copy;
    Check(ReadGSMPlayerData(in,copy));
    Check(in.GetByte()==0x78 && in.AtEnd());
    Check(copy.mUnknown14==-1 && copy.mUnknown5C=="Uninitialized");
    CMessage mirror(0x48);
    CMessageStream back(mirror);
    Check(WriteGSMPlayerData(back,copy));
    Dump(mirror.Data(),mirror.Size());
    mirror.Resize(mirror.PayloadSize()-1);
    CMessageStream shortRead(static_cast<const CMessage&>(mirror));
    Check(!ReadGSMPlayerData(shortRead,copy));
}
} // namespace gsmplayer

int main(int argc,char** argv) {
    unsigned n=argc>1?std::atoi(argv[1]):512;
    for (unsigned i=0;i<n;++i) gsmplayer::Trial(i);
}
