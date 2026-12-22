#include "orig32.h"
#include "../sceneanim_fixture.h"

namespace sceneanim {
struct RawValue {
    U id=0,fields=0,opacity=0;
};
struct RawKey {
    U mode=1,frame=0,count=0,values=0;
};
struct RawTrack {
    U unknown=0,count=0,keys=0;
};
struct Original {
    Case t;
    U definition[6]{},animation[7]{},scene[17]{},entries[6]{},controls[6][33]{};
    U addresses[6]{},ids[6][8]{},methods[6][9]{};
    RawTrack tracks[2]{};
    RawKey keys[2][8]{};
    RawValue data[2][8][5]{};
    U edges[2][8][5][7]{};
    explicit Original(Case trial):t(trial) {
        for (U j=0;j<2;++j) {
            tracks[j]={0,t.Count(j),P(keys[j])};
            for (U k=0;k<8;++k) {
                keys[j][k]={1,U(t.Frame(j,k)),t.Values(j,k),P(data[j][k])};
                for (U n=0;n<5;++n) {
                    data[j][k][n]={t.Target(j,k,n),P(edges[j][k][n]),t.Lane(j,k,n,7)};
                    for (U u=0;u<7;++u) edges[j][k][n][u]=t.Lane(j,k,n,u);
                }
            }
        }
        definition[0]=P("Move");definition[1]=U(t.Rate());definition[2]=t.Loop();
        definition[3]=U(t.Last());definition[4]=t.Tracks();definition[5]=P(tracks);
        scene[2]=P(addresses);scene[3]=P(addresses+6);
        entries[0]=P(animation);
        scene[6]=P(entries);scene[7]=P(entries+1);
        for (U n=0;n<6;++n) {
            addresses[n]=P(controls[n]);
            constexpr U slots[]={0xb18310,0xb10280,0xb12150,0xb25610,0xb12150,0xb18310};
            methods[n][8]=slots[n];
            ids[n][7]=100+n;
            controls[n][0]=P(methods[n]);
            controls[n][18]=P(ids[n]);
            controls[n][32]=Bits(1);
        }
        Check(Call(0xb0f130,{P(animation),P(definition)},{P(scene)})==P(animation));
        Check(Call(0xb0f120,{P(animation)})==U(t.Last()));
        Call(0xb0f110,{P(animation),3});
        Check(Call(0xb0f100,{P(animation)})==3);
        Check(!Call(0xb21400,{0,0,0,0,0,P(scene)},{P("missing")}));
        Check(Call(0xb21400,{0,0,0,0,0,P(scene)},{P("mOvE")})==P(animation));
        Call(0xb21340,{P("missing"),0,0,0,0,P(scene)});
        Call(0xb212f0,{P("missing"),P(scene)},{0,0});
        Call(0xb21360,{P("missing"),0,0,0,0,P(scene)});
    }
    ~Original() { Call(0xb0f160,{P(animation)}); }
    void Lookup(int frame) {
        for (U j=0;j<t.Tracks();++j) {
            auto id=[&](U fn) {
                U key=Call(fn,{},{U(frame),P(tracks+j)});
                return key?int((key-P(keys[j]))/16):-1;
            };
            std::printf(" %d/%d",id(0xb0f710),id(0xb0f760));
            for (U k=0;k<t.Count(j);++k) {
                auto val=Call(0xb0f5e0,{0,P(keys[j]+k),0,0,0,103});
                std::printf(",%d",val?int((val-P(data[j][k]))/12):-1);
            }
        }
        Call(0xb0f290,{0,0,0,0,0,P(animation)},{U(frame)});
        Dump();
    }
    void Interpolate(float fraction) {
        U out[9]{};
        for (U fn:{0xb0f0e0,0xb0f5b0,0xb0f7b0}) {
            std::memset(out,255,sizeof(out));
            Call(fn,{P(out)});
            unsigned first=fn==0xb0f5b0?1:0,end=fn==0xb0f7b0?4:first+7;
            for (U u=0;u<9;++u) Check(out[u]==(u>=first && u<end?0:~0u));
        }
        Check(Call(0xb0f610,{P(out),0,0,0,0,P(&data[1][5][1]),Bits(fraction)},
                   {P(&data[0][0][0])})==P(out));
        for (U u=1;u<9;++u) Value(out[u]);
    }
    void Play(bool reverse) {
        U f=t.Callback()?P(reinterpret_cast<void*>(Callback)):0;
        if (t.Named()) Call(0xb212f0,{P("MOVE"),P(scene)},{U(reverse),f});
        else Call(0xb0f230,{f,P(animation)},{U(reverse)});
    }
    void Pause() {
        if (t.Named()) Call(0xb21340,{P("move"),0,0,0,0,P(scene)});
        else Call(0xb0f270,{P(animation)});
    }
    void Stop() {
        if (t.Named()) Call(0xb21360,{P("Move"),0,0,0,0,P(scene)});
        else Call(0xb0f280,{P(animation)});
    }
    void Update(float delta) { Call(0xb0f170,{P(animation)},{Bits(delta)}); }
    void Dump() {
        Log(animation[2],animation[3],Float(animation[4]));
        for (auto& e:controls) Value(e[32]);
    }
};
static U visits;
void __thiscall NonLinearValue(void*,const U* value) {
    // The mode-zero branch initializes the seven transform lanes, but
    // never writes the trailing opacity. Only inspect the defined lanes.
    for (unsigned i=1;i<8;++i) Check(!value[i]);
    ++visits;
}
void NonLinear() {
    Original trial(Case{3});
    trial.tracks[0].count=2;
    trial.keys[0][0]={1,0,1,P(trial.data[0][0])};
    trial.keys[0][1]={0,4,1,P(trial.data[0][1])};
    trial.data[0][0][0].id=trial.data[0][1][0].id=100;
    trial.methods[0][8]=P(reinterpret_cast<void*>(NonLinearValue));
    Call(0xb0f2c0,{P(trial.tracks)},{P(trial.animation),2});
    Check(visits==1);
    trial.methods[0][8]=0xb18310;
    trial.data[0][1][0].opacity=Bits(.5f);
    Call(0xb0f2c0,{P(trial.tracks)},{P(trial.animation),8});
    Check(trial.controls[0][32]==Bits(.5f));
}
} // namespace sceneanim
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    sceneanim::NonLinear();
    return sceneanim::Run<sceneanim::Original>(argc,argv);
}