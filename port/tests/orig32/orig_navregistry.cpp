#include "navigation_agent.h"
#include "path_obstacles.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../navregistry_fixture.h"

namespace navregistry {
using namespace nav32;
struct Original {
    U groups[types]{};
    U agents[types]{};
    Original() {
        for (U i=0;i<types;++i) {
            auto g=Call(0xefe00e,{},{0xb0});
            std::memset(reinterpret_cast<void*>(g),0,0xb0);
            Check(Call(0xb3cc60,{},{g})==g);
            Write(g,i+1);
            auto h=groups[i]=Call(0xefe00e,{},{12});
            Write(h,g);Write(h+4,1);Write(h+8,1);
            agents[i]=i+1;
        }
    }
    void Release() {
        for (U i=0;i<types;++i) {
            U h=groups[i];
            Check(Read(h+4)==1);
            Call(i&1?0xb435d0:0xb43de0,{0,0,0,0,0,P(groups+i)});
            Out(groups[i]!=0);Out(Read(h)!=0);
            Call(0xb37d90,{0,0,0,0,P(&h)});
        }
    }
    void Table(const Trial& d) {
        U table[11]{},t=P(table);
        Call(0xb42f10,{},{t});
        Write(table[2],0);
        U one=1;
        Out(Call(0xb43070,{0,t},{P(&one)})&255);
        Out(Read(table[2]));
        U n=d.n+4;
        for (U j=0;j<n+2;++j) {
            if (j==n) {
                Call(0xb430a0,{0,3,0,0,t});
                Call(0xb430a0,{0,1,0,0,t});
            }
            U id=0,payload=27+j;
            Call(0xb43050,{P(&id),0,0,0,t},{P(&payload)});
            Out(id);Check(Read(table[2]+12*id)==payload);
        }
        for (U id=Read(table[2]+4);id;id=Read(table[2]+12*id+4)) Out(id);
        Out(0);
        Call(0xb42fb0,{},{t});
    }
    void List(const Trial& d) {
        U list[2]{};
        for (U n:{d.n,17u,0u,3u,d.n+1}) {
            Call(0xb43470,{n,P(list)});
            Out(list[0]?(Read(list[0]-4)-list[0])/4:0);
        }
        Call(0xb39670,{P(list)});
    }
    void Counts() const { for (U h:groups) Out(Read(h+4)); }
    void Buffer(const Trial& d,bool shared) {
        U table[5]{},*v=table+1;
        if (shared) Call(0xb43b10,{},{P(table)});
        else Call(0xb43910,{P(table)});
        Check(v[2]-v[1]==12 && !Read(v[1]+4) && !Read(v[1]+8));
        U cleanup=shared?0xb43bd0:0xb439a0;
        Call(cleanup,{0,0,0,0,P(v)});
        for (U j=0;j<d.n;++j) {
            U token=d.data[j],item[]{token?(shared?groups[token-1]:P(agents+token-1)):0,j+1,~j};
            U at=d.at[j],offset=d.alias[j],out=0;
            U source=offset==j?P(item):v[1]+12*offset;
            Call(shared?0xb44010:0xb43e80,{0,0,0,0,0,P(v)},{P(&out),v[1]+12*at,source});
            Check(out==v[1]+12*at);
            Out((v[3]-v[1])/12);
            if (shared) Counts();
        }
        U copy[limit][3]{};
        if (shared) {
            Call(0xb44ea0,{0,0,0,0,v[2]},{v[1],P(copy)});
            Counts();
        } else Call(0xb44b00,{0,v[1],v[2]},{P(copy)});
        for (U j=0;j<d.n;++j) {
            auto p=copy[j][0];
            Out(p?Read(shared?Read(p):p):0);
            Out(copy[j][1]);Check(copy[j][2]==~(copy[j][1]-1));
        }
        if (shared) {
            Call(0xb44590,{0,P(copy+d.n)},{P(copy)});
            Counts();
        }
        Call(cleanup,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
        Counts();
    }
    static void Limits() {
        vector32::Cleanup(0xb44260,{0xb443e7,0xb443f3});
        vector32::Cleanup(0xb445b0,{0xb4475e,0xb44825});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (auto f:{0xb444c0u,0xb448b0u}) {
            vector32::captured=false;
            Call(f);
            Check(vector32::captured);
        }
    }
};
} // namespace navregistry
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();pathstamp32::Prepare();
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    return navregistry::Run<navregistry::Original>(argc,argv);
}
