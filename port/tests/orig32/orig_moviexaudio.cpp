#include "bvser.h"
#include "../moviexaudio_fixture.h"

namespace moviexaudio {
using bvser32::Word;
static U api[11],master[19],voice[27],*engine=api,*output=master,*source=voice;
static U lock,depth,self,destroyed;
static U __stdcall Inc(U* p) { Check(P(p)==0x18ca614);return ++*p; }
static U __stdcall Dec(U* p) { Check(P(p)==0x18ca614);return --*p; }
static U __stdcall Enter(U p,U flags) { Check(!p && !flags);Event('+');return 0; }
static void __stdcall Leave() { Event('-'); }
static U __stdcall Create(U cls,U outer,U ctx,U iid,U* obj) {
    Check(cls==0x139c868 && !outer && ctx==1 && iid==0x139c888);
    if (!Engine()) return ~0u;
    *obj=P(&engine);
    return 0;
}
static U __stdcall Init(U s,U flags,U processors) {
    Check(s==P(&engine));
    return Initialize(flags,processors)?0:~0u;
}
static U __stdcall Release(U s) { Check(s==P(&engine));Event('e');return 0; }
static U __stdcall CreateMaster(U s,U* obj,U n,U rate,U flags,U device,U fx) {
    Check(s==P(&engine) && !flags && !device && !fx);
    if (!Master(n,rate)) return ~0u;
    *obj=P(&output);
    return 0;
}
static void __stdcall GetChannels(U s,U* info) { Check(s==P(&output)); info[1]=Channels(); }
static void __stdcall DestroyMaster(U s) { Check(s==P(&output)); Event('d'); }
static U __stdcall CreateSource(U s,U* obj,const U* f,U flags,float ratio,U cb,U list,U fx) {
    Check(s==P(&engine) && !flags && !cb && !list && !fx);
    Check(f[0]==0x6fffe && f[1]==48000 && f[2]==1152000 && f[3]==0x200018 && f[4]==0x200016);
    Check(f[5]==0x3f && f[6]==3 && f[7]==0x100000 && f[8]==0xaa000080 && f[9]==0x719b3800);
    if (!Source(ratio)) return ~0u;
    *obj=P(&source);
    return 0;
}
static U __stdcall SetMatrix(U s,U dest,U n,U m,const float* levels,U flags) {
    Check(s==P(&source) && dest==P(&output) && !flags);
    Matrix(n,m,levels);
    return 0;
}
static U __stdcall Play(U s,U a,U b) { Check(s==P(&source) && !a && !b);Event('P');return 0; }
static U __stdcall Stop(U s,U a,U b) { Check(s==P(&source) && !a && !b);Event('T');return 0; }
static U __stdcall Flush(U s) { Check(s==P(&source));Event('F');return 0; }
static void __stdcall Destroy(U s) {
    Check(s==P(&source)); ++destroyed;
    // On a failed worker launch the original explicitly destroys the voice
    // before running the object's normal stop/flush/destroy sequence.
    if (mode!=4 || destroyed==2) Event('D');
}
static U __stdcall SubmitBuffer(U s,const U* buf,U opt) {
    Check(s==P(&source) && !opt && !buf[0] && depth==1);
    for (U i=3;i<9;++i) Check(!buf[i]);
    Submit(reinterpret_cast<const float*>(buf[2]),buf[1]);
    return 0;
}
static U __stdcall Ratio(U s,float r,U flags) { Check(s==P(&source) && !flags);Rate(r);return 0; }
static void __stdcall GetState(U s,U* state) { Check(s==P(&source));state[1]=Queue(); }
static void __stdcall InitLock(U p) { Check(!lock);lock=p;self=p-0x33018; }
static void __stdcall DeleteLock(U p) { Check(lock==p && !depth);lock=0; }
static void __stdcall EnterLock(U p) { Check(lock==p && !depth);++depth; }
static void __stdcall LeaveLock(U p) { Check(lock==p && depth==1);--depth; }
static U __cdecl Begin(U sec,U n,U fn,U p,U flags,U tid) {
    Check(!sec && !n && fn==0xa713f0 && p==self && flags==4 && !tid);
    return mode==4?0:97;
}
static U __stdcall Priority(U h,U n) { Check(h==97 && n==2);return 1; }
static U __stdcall Resume(U h) { Check(h==97);return 1; }
static U __stdcall Wait(U h,U delay) { Check(h==97 && delay==~0u && Word(self+0x33038));return 0; }
static U __stdcall Close(U h) { Check(h==97); return 1; }
static void __stdcall SleepFor(U delay) { Check(delay==10);Word(self+0x33038)=1; }
struct Original {
    bool active;
    U p=0;
    Original() {
        destroyed=0;
        Check(!Call(0xa70f30));
        active=(Call(0xa70e40)&255)!=0;
        if (!active) return;
        Check(Call(0xa70e40)==1);
        Call(0xa70eb0);
        p=Call(0xa70f30);
        if (p) Check(p==self && Word(p)==0x139c84c);
    }
    ~Original() {
        if (p) Call(0xa710e0,{0,p});
        Check(destroyed==(mode==4 ? 2u:U(mode>4)));
        if (active) Call(0xa70eb0);
        Check(!lock && !Word(0x18ca614) && !Word(0x18ca618) && !Word(0x18ca61c));
    }
    bool Active() const { return active; }
    bool Ready() const { return p!=0; }
    void Bind(bool on) { Call(0xa711e0,{0,p},{on?U(Samples):0,P(&pass)}); }
    void Start() { Call(0xa71180,{0,p}); }
    void Stop() { Call(0xa711b0,{0,p}); }
    void Reset() { Call(0xa71210,{0,p}); }
    void SetRate(U n) { Call(0xa71220,{0,p},{n}); }
    void Tick() {
        Word(p+0x33038)=0;
        Check(!Call(0xa713f0,{},{p}) && Word(p+0x33038)==1);
    }
};
static void Prepare() {
    bvser32::Redirect();
    api[2]=U(Release);api[5]=U(Init);api[8]=U(CreateSource);api[10]=U(CreateMaster);
    master[0]=U(GetChannels);master[18]=U(DestroyMaster);
    voice[16]=U(SetMatrix);voice[18]=U(Destroy);voice[19]=U(Play);voice[20]=U(Stop);
    voice[21]=U(SubmitBuffer);voice[22]=U(Flush);voice[25]=U(GetState);voice[26]=U(Ratio);
    SetImport(0x10c5470,reinterpret_cast<void*>(Inc));
    SetImport(0x10c546c,reinterpret_cast<void*>(Dec));
    SetImport(0x10c5aec,reinterpret_cast<void*>(Enter));
    SetImport(0x10c5ae8,reinterpret_cast<void*>(Leave));
    SetImport(0x10c5af0,reinterpret_cast<void*>(Create));
    SetImport(0x10c5494,reinterpret_cast<void*>(InitLock));
    SetImport(0x10c5490,reinterpret_cast<void*>(DeleteLock));
    SetImport(0x10c5488,reinterpret_cast<void*>(EnterLock));
    SetImport(0x10c5484,reinterpret_cast<void*>(LeaveLock));
    HookJump(0xf04b7d,reinterpret_cast<void*>(Begin));
    SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
    SetImport(0x10c54a0,reinterpret_cast<void*>(Resume));
    SetImport(0x10c55ac,reinterpret_cast<void*>(Wait));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    SetImport(0x10c54b0,reinterpret_cast<void*>(SleepFor));
}
} // namespace moviexaudio
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    moviexaudio::Prepare();
    return moviexaudio::Run<moviexaudio::Original>(argc,argv);
}
