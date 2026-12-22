#include "gsm_game.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../matchinbox_fixture.h"

namespace matchinbox {
using bvser32::Word;
constexpr U pending=0x18f5cc0,players=pending+8,game=players+16,mutex=pending+0x304;
bool locked;
U transitions;
void __stdcall Lock(U* guard) {
    Check(guard[0]==mutex && !(guard[1]&255) && !locked);
    locked=true;
    guard[1]=1;
}
void __stdcall Unlock() {
    Check(locked);
    locked=false;
    ++transitions;
}
void __stdcall Dialog(U show) {
    Check(!show && (Word(pending)&255) && !locked);
    std::printf(" dismiss");
}

struct Original {
    Original() {
        HookJump(0x41b1f0,reinterpret_cast<void*>(Lock));
        HookJump(0x41b290,reinterpret_cast<void*>(Unlock));
        HookJump(0xc87f20,reinterpret_cast<void*>(Dialog));
        Check(Call(0xc45150,{},{players})==players);
    }
    ~Original() { Call(0xc451a0,{},{players}); }
    void Dismiss() {
        U expected=transitions+(Word(pending)&255);
        Call(0xc46780);
        Check(!(Word(pending)&255) && expected==transitions && !locked);
    }
    void Publish(Case t) {
        gsmgame::Record input;
        gsmgame::Fill(P(&input),t.i);
        gsmgame::Runtime(P(&input),false);
        U source[4]{},copy[4]{};
        Call(0xadd080,{P(source)});
        if (t.Size()) {
            Check(Call(0xade170,{t.Size(),0,0,0,0,P(source)})&255);
            for (U j=0;j<t.Size();++j) {
                U value=source[2];
                Call(0xa99820,{},{value});
                source[2]+=stride;
                gsmplayer::Transfer(value,t.Player(j),false);
                gsmplayer::Runtime(value,false);
                if (t.Special()) {
                    Word(value+0xc)=0x7f800001u+j;
                    Word(value+0x38)=0xff800123u+j;
                }
            }
        }
        Check(Call(0xadd090,{},{P(copy),P(source)})==P(copy));
        Check(!t.Size() || source[1]!=copy[1]);
        Check(copy[2]==copy[3] && copy[2]-copy[1]==stride*t.Size());
        if (t.Special()) {
            for (U j=0;j<t.Size();++j) {
                U p=copy[1]+j*stride;
                Check(Word(p+0xc)==0x7fc00001u+j && Word(p+0x38)==0xffc00123u+j);
                // Distinguish the copy constructor above from assignment
                // and construction into the retained vector below.
                Word(p+0xc)&=~0x400000u;
                Word(p+0x38)&=~0x400000u;
            }
        }
        Call(0xadd170,{P(source)});
        U before=transitions;
        Call(0xc46800,{},{P(&input),t.Value(),copy[0],copy[1],copy[2],copy[3]});
        Check(transitions==before+1 && !locked && (Word(pending)&255));
        Check(Word(game+0x1c)!=Word(P(&input)+0x1c));
        gsmgame::Verify(game,t.i);
        gsmgame::Runtime(game,true);
        U first=Word(players+4),end=Word(players+8),last=Word(players+12);
        Check(end-first==t.Size()*stride && (!t.Size() || first!=copy[1]));
        Check(Call(0xc47360,{0,0,0,0,players},{players})==players);
        Log(Word(pending)&255,Word(pending+0x1d0),(end-first)/stride,(last-first)/stride);
        for (U j=0;j<t.Size();++j) {
            U value=first+j*stride;
            if (!t.Special()) gsmplayer::Transfer(value,t.Player(j),true);
            gsmplayer::Runtime(value,true);
            Row(Word(value+0xc),Word(value+0x38));
        }
        U out=0;
        Check(Call(0xc47eb0,{},{players,P(&out),first+t.First()*stride,first+t.Last()*stride})==P(&out));
        std::printf(" erase%u",(out-first)/stride);
        for (U v=first;v!=Word(players+8);v+=stride) std::printf(" %08x",Word(v+0x10));
    }
};
} // namespace matchinbox

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0xadd090,{0xadd14e});
    vector32::Cleanup(0xae35c0,{0xae3623});
    vector32::Cleanup(0xae4350,{0xae43af});
    int result=matchinbox::Run<matchinbox::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
    Call(0xadfe10);
    matchinbox::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}