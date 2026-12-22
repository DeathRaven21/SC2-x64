#include "navigation_agent.h"
#include "path_obstacles.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../navtables_fixture.h"

namespace navtables {
using namespace nav32;
struct Original {
    U routes[types][3]{},waves[types]{};
    Original() {
        for (U i=0;i<types;++i) {
            waves[i]=i+1;
            routes[i][0]=P(waves+i);
            routes[i][1]=1;
        }
    }
    void Table(const Trial& d) {
        U table[11]{},t=P(table);
        Check(Call(0xb4f720,{},{t})==t);
        auto dump=[&] {
            U count=Call(0xb4f970,{0,0,0,0,t});
            Out(count);Out(Call(0xb4f990,{0,0,0,0,t})&255);Out((table[4]-table[2])/12);
            U a[2]{},b[2]{};
            Call(0xb4f9c0,{P(a),t});Call(0xb4f9e0,{P(b),t});
            Check(a[0]==table[2] && a[0]==b[0] && b[1]==b[0]);
            for (U p=a[1];p!=b[1];p=table[2]+12*Read(p+4)) {
                Check(count--!=0);
                U id=(p-table[2])/12;
                Check(Call(0xb4f960,{id,t})==p);
                Out(id);Out(Read(p));
            }
            Check(count==0);Out(0);
        };
        dump();
        U n=d.n+4;
        for (U j=0;j<n+3;++j) {
            if (j==n) {
                for (U id:{3u,1u,2u}) Call(0xb4f8a0,{0,id,0,0,t});
                dump();
            }
            U id=1,payload=j+11;
            if (j==n) Check(Call(0xb4f880,{id,0,t},{P(&payload)})&255);
            else Call(0xb4f860,{P(&id),0,0,0,t},{P(&payload)});
            Out(id);Out(Call(0xb4f880,{id,0,t},{P(&payload)})&255);
        }
        dump();Call(0xb4f9b0,{t});dump();
        Call(0xb4f7c0,{},{t});
    }
    void Counts() const { for (auto& r:routes) Out(r[1]); }
    void Buffer(const Trial& d,bool shared) {
        U table[5]{},*v=table+1;
        if (shared) Call(0xb50fd0,{},{P(table)});
        else Call(0xb51420,{P(table)});
        Check(v[2]-v[1]==12 && !Read(v[1]+4) && !Read(v[1]+8));
        U cleanup=shared?0xb51090:0xb514b0;
        Call(cleanup,{0,0,0,0,P(v)});
        for (U j=0;j<d.n;++j) {
            U token=d.data[j],item[]{token?(shared?P(routes[token-1]):P(waves+token-1)):0,j+1,~j};
            U at=d.at[j],offset=d.alias[j],out=0;
            U source=offset==j?P(item):v[1]+12*offset;
            Call(shared?0xb52330:0xb524e0,{0,0,0,0,0,P(v)},{P(&out),v[1]+12*at,source});
            Check(out==v[1]+12*at);
            Out((v[3]-v[1])/12);
            if (shared) Counts();
        }
        U copy[limit][3]{};
        if (shared) {
            Call(0xb54450,{P(copy),v[1],0,0,v[2]});
            Counts();
        } else Call(0xb54490,{P(copy),0,v[2]},{v[1]});
        for (U j=0;j<d.n;++j) {
            auto p=copy[j][0];
            Out(p?Read(shared?Read(p):p):0);
            Out(copy[j][1]);Check(copy[j][2]==~(copy[j][1]-1));
        }
        if (shared) {
            Call(0xb53d60,{},{P(copy),P(copy+d.n),0});
            Counts();
        }
        if (d.n>=4) {
            U p=v[1]+12;
            if (shared) {
                U out=0;Call(0xb52d20,{0,0,0,0,0,P(v)},{P(&out),p,p+24});
                Check(out==p);
            } else v[2]=Call(0xb53a80,{0,p+24,v[2]},{p});
        }
        for (U pos=v[1];pos!=v[2];pos+=12) {
            U p=Read(pos);Out(p?Read(shared?Read(p):p):0);Out(Read(pos+4));
        }
        Counts();
        Call(cleanup,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
        Counts();
    }
    static void Limits() {
        vector32::Cleanup(0xb52d90,{0xb52f40,0xb53017});
        vector32::Cleanup(0xb531b0,{0xb53337,0xb53343});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (auto f:{0xb530a0u,0xb53410u}) {
            vector32::captured=false;Call(f);
            Check(vector32::captured);
        }
    }
};
} // namespace navtables
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();pathstamp32::Prepare();
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    return navtables::Run<navtables::Original>(argc,argv);
}
