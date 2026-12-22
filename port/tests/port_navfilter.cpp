#include "navfilter_fixture.h"
#include "../src/moho/NavigationPathLayer.h"
#include "../src/moho/PathSearch.h"
#include "gpg/Stream.h"

namespace navfilter {
using namespace Moho;
struct Native {
    NavigationPathLayer layer{0,0};
    void Load(Trial& d) {
        if (d.file) Out(layer.Load("input.cost"));
        else {
            gpg::Stream s;
            s.mReadStart=s.mReadPos=d.bytes.data();
            s.mReadEnd=s.mReadStart+d.bytes.size();
            Out(layer.Read(s));
            Out(s.mReadPos-s.mReadStart);
            // Native-only check on a valid binary file. The original file
            // wrapper can use arbitrary high halves in its product.
            if (d.bytes.size()>4096 && d.bytes[0]=='B') {
                std::ofstream f("native.cost",std::ios::binary);
                Check(bool(f.write(d.bytes.data(),d.bytes.size())));
                f.close();
                NavigationPathLayer check{0,0};
                Check(check.Load("native.cost") && check.bytes==layer.bytes);
                Check(fs::remove("native.cost"));
            }
        }
    }
    void Dump() {
        const auto& g=layer.grid;
        Out(g.width|(U(g.height)<<16));Out(layer.bytes.size());Out(Pack({g.origin.x,g.origin.z}));
        if (layer.bytes.empty()) return;
        std::fwrite(g.data,1,layer.bytes.size(),stdout);
        PathSearch search(g);
        for (unsigned z=1;z+1<g.height;++z)
            for (unsigned x=1;x+1<g.width;++x)
                Out(search.CardinalIndex(z*g.width+x));
    }
    void Apply(const Trial& d) { layer.Diffuse(d.passes,d.distance,d.scale,d.limit); }
};
} // namespace navfilter
int main(int argc,char** argv) { return navfilter::Cases<navfilter::Native>(argc,argv); }
