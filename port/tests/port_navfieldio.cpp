#include "navfieldio_fixture.h"
#include "../src/moho/NavigationDirections.h"
#include "gpg/Stream.h"

namespace navfieldio {
using namespace Moho;
struct Native {
    NavigationDirections dir;
    NavigationWave field;
    explicit Native(const Data& d) {
        dir.grid.origin=field.mField.grid.origin={d.origin.x,d.origin.z};
        dir.id=d.id;dir.flags=B(d.flags);
        std::memcpy(&dir.target,&d.goal,sizeof d.goal);
    }
    void Read(const Data& d,bool file) {
        if (file) {
            Out(dir.Load("data.dir"));Out(field.LoadField("data.fld"));
            return;
        }
        gpg::Stream s;
        auto start=[&](const Buffer& b) {
            s.mReadStart=s.mReadPos=const_cast<char*>(b.data());
            s.mReadEnd=s.mReadStart+b.size();
        };
        start(d.dirs);Out(dir.ReadGrid(s));Out(s.mReadPos-s.mReadStart);
        start(d.costs);Out(field.ReadField(s));Out(s.mReadPos-s.mReadStart);
    }
    void Dump(const Data& d) {
        const auto& a=dir.grid;
        Check(a.data==dir.bytes.data() && field.mField.packedCosts==field.mBytes.data());
        Out(a.width|(U(a.height)<<16));Out(dir.bytes.size());Out(Pack({a.origin.x,a.origin.z}));
        Out(dir.id);Out(Pack({dir.target.x,dir.target.z}));Out(dir.flags);
        Body(a.data,dir.bytes.size());
        const auto& f=field.mField.grid;
        Out(f.width|(U(f.height)<<16));Out(field.mBytes.size()/3);Out(Pack({f.origin.x,f.origin.z}));
        Out(field.mFrontCount);Out(field.mFront.size());
        Body(field.mBytes.data(),field.mBytes.size());Body(field.mFront.data(),4*field.mFront.size());
        for (auto p:d.probes) Out(field.Unreached({p.x,p.z}));
    }
    void Write(const Data& d,bool file) {
        if (file) {
            Out(dir.Save("data.dir"));Out(field.SaveField("data.fld"));
            return;
        }
        Buffer b(d.costs.size()+32);
        gpg::Stream s;
        s.mWriteStart=s.mWritePos=b.data();s.mWriteEnd=b.data()+b.size();
        auto dump=[&] {
            auto n=s.mWritePos-b.data();Out(n);Body(b.data(),n);s.mWritePos=b.data();
        };
        Out(dir.WriteGrid(s));dump();Out(field.WriteField(s));
        // The diagnostic writer omits the pending indices. A reader
        // can consume this stream in full only when its list was empty.
        gpg::Stream input;
        input.mReadStart=input.mReadPos=b.data();input.mReadEnd=s.mWritePos;
        NavigationWave roundTrip;
        Check(roundTrip.ReadField(input)==field.mFront.empty());
        dump();
    }
};
} // namespace navfieldio
int main(int argc,char** argv) { return navfieldio::Cases<navfieldio::Native>(argc,argv); }
