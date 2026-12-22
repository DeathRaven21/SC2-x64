#include "script_state.h"
#include "statvalues.h"
#include "../userdirectories_fixture.h"

namespace userdirectories {
static const Trial* sample;
static U finish;
static int __cdecl AtExit(U callback) { finish=callback; return 0; }
static int __stdcall Documents(U owner,int index,U token,U flags,wchar_t* out) {
    Check(!owner && index==5 && !token && !flags);
    std::wstring path;
    if (!sample->Documents(path)) return -1;
    std::memcpy(out,path.c_str(),(path.size()+1)*2);
    return 0;
}
static int __stdcall Create(const wchar_t* path,U security) {
    Check(!security);
    return sample->Create(path);
}
static U __stdcall LastError() { return 183; }
struct Original {
    script32::State state;
    U callbacks[4]{};
    Original() {
        SetImport(0x10c5618,reinterpret_cast<void*>(Documents));
        SetImport(0x10c5460,reinterpret_cast<void*>(Create));
        SetImport(0x10c552c,reinterpret_cast<void*>(LastError));
        HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
        U i=0;
        for (U ctor:{0x108e740,0x108e760,0x108e780,0x108e8d0}) {
            finish=0;
            Call(ctor);
            callbacks[i++]=finish;
        }
        Check(callbacks[0]==0x10be970 && callbacks[1]==0x10be9a0 &&
              callbacks[2]==0x10be9d0 && callbacks[3]==0x10beb00);
        *reinterpret_cast<U*>(0x18ca654)=P(state.wrapper);
    }
    ~Original() {
        *reinterpret_cast<U*>(0x18ca654)=0;
        for (int j=3;j>=0;--j) Call(callbacks[j]);
    }
    void Setup(const Trial& t) {
        sample=&t;
        Check(!state.Run(t.Script().c_str()));
    }
    void Initialize() {
        Call(0xaccd20);
        Check(!state.Top());
    }
    std::string GetPath(U selector) {
        stats32::Text out{};
        U result=selector==2?Call(0xacc150,{},{P(&out)}):
                  Call(selector==0?0xacb980:0xacb9a0,{0,0,0,0,P(&out)});
        Check(result==P(&out) && !state.Top());
        return stats32::Take(out);
    }
};
} // namespace userdirectories
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return userdirectories::Run<userdirectories::Original>(argc,argv);
}
