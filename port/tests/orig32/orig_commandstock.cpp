#include "user_order.h"
#include "frontend_scene.h"
#include "../commandstock_fixture.h"

namespace commandstock {
using frontend32::Control;
using bvser32::Word;
using Text=stats32::Text;
static Text& Field(Control& c,U off) { return *reinterpret_cast<Text*>(c.data+off/4); }
static Text& Name(int j) { return *reinterpret_cast<Text*>(0x18f3418+j*28); }
static Control* base;
static Result* target;
static void Refresh(U address) {
    for (int j=0;j<8;++j) if (base[j].Address()==address) {
        ++target->slots[j].pushes;
        return;
    }
    std::abort();
}
static void __fastcall PrepareTexture(U) {}
static void __stdcall Assign(Control* c,const Text* text,U,U) {
    stats32::Take(Field(*c,0x7c));
    stats32::Init(Field(*c,0x7c),text->c_str());
}
static U __fastcall Blueprint(U self) { return Word(self-0x1c0+0x6f0); }
static U __fastcall Attributes(U self) { return Word(self-0x1c0+0x6f4); }
static U __fastcall Category(U unit) { return Word(unit+0x6f8); }

struct Player {
    Control buttons[8],counts[8],clocks[8];
    frontend32::Scene panel;
    orders32::Unit units[4];
    U table[18]{},bp[4][0x960/4]{},attributes[4][0xb0/4]{};
    U view[0x600/4]{},army[0x220/4]{},armies[1]{P(army)};
    U weapons[2][0x150/4]{},pointers[2]{P(weapons[0]),P(weapons[1])};
    static constexpr U paths[]={0xa0,0xd8,0xbc,0xf4};

    Player() {
        base=buttons;
        frontend32::refresh=Refresh;
        panel.Reset(true,true);
        for (int j=0;j<8;++j) {
            buttons[j].Init(Key(j).c_str());
            counts[j].Init((Key(j)+"_num").c_str());
            clocks[j].Init(("sb_"+Key(j)).c_str());
            for (auto* c:{buttons+j,counts+j,clocks+j}) panel.Add(*c);
        }
        Word(0x18f33d0)=panel.Address();
        Word(0x18ca63c)=P(view);
        view[0x408/4]=P(armies);
        view[0x40c/4]=P(armies+1);
        table[8]=P(reinterpret_cast<void*>(Blueprint));
        table[17]=P(reinterpret_cast<void*>(Attributes));
        bp[0][0x8e4/4]=P(pointers);
        bp[0][0x8e8/4]=bp[0][0x8ec/4]=P(pointers+2);
        weapons[0][0x134/4]=1;
        weapons[1][0x134/4]=0x100;
    }
    void Apply(Trial t,Result& result) {
        target=&result;
        orders32::Selection selection;
        for (int j=0;j<t.Count();++j) {
            auto& u=units[j];
            u.Init(100+j);
            u.data[0x1c0/4]=P(table);
            u.data[0x6f0/4]=P(bp[j]);
            u.data[0x6f4/4]=P(attributes[j]);
            u.data[0x6f8/4]=t.Tele(j);
            attributes[j][0xa8/4]=t.Mask(j);
            bp[j][0x660/4]=Bits(t.Price(0));
            bp[j][0x658/4]=Bits(t.Duration(j,0));
            bp[j][0x664/4]=Bits(t.Duration(j,1));
            u.data[0x238/4]=U(t.Stamp(j,0));
            u.data[0x23c/4]=U(t.Stamp(j,1));
            u.data[0x260/4]=Bits(t.Progress(j));
            for (int r=0;r<3;++r) for (int k=0;k<3;++k)
                u.data[0x264/4+3*r+k]=U(t.Silo(j,r,k));
            selection.Append(u.Address());
        }
        for (int k=0;k<2;++k) {
            weapons[k][0x94/4]=Bits(t.Price(1+2*k));
            weapons[k][0x90/4]=Bits(t.Price(2+2*k));
        }
        view[0x4c0/4]=t.Focus()?0:~0u;
        view[0x474/4]=t.Tick();
        view[0x47c/4]=Bits(t.Fraction());
        army[0x98/4]=Bits(t.Funds(1));
        army[0x9c/4]=Bits(t.Funds(0));
        for (int j=0;j<8;++j) {
            stats32::Init(Name(j),t.Command(j));
            buttons[j].Flag(0x9d)=(t.i+j)%2;
            buttons[j].data[0x50/4]=j+10;
            for (int k=0;k<4;++k)
                stats32::Init(Field(buttons[j],paths[k]),("old"+std::to_string(k)).c_str());
            counts[j].Flag(0x78)=clocks[j].Flag(0x78)=1;
            stats32::Init(Field(counts[j],0x7c),"prior");
            counts[j].data[0xe8/4]=1111;
            clocks[j].data[0xac/4]=2222;
            clocks[j].data[0xa4/4]=Bits(.25f);
        }
        for (int i=0;i<4;++i) Word(0x18f3704+4*i)=U((i%2?1:-1)*11*(i+1));
        Call(0xbc47a0,{},{selection.Address(),U(t.Preserve())});
        for (int i=0;i<4;++i) result.stock[i]=int(Word(0x18f3704+4*i));
        for (int j=0;j<8;++j) {
            auto& r=result.slots[j];
            r.command=Name(j).c_str();
            stats32::Take(Name(j));
            r.tag=buttons[j].data[0x50/4];
            r.enabled=buttons[j].Flag(0x9d);
            r.count=counts[j].Flag(0x78);
            r.number=Field(counts[j],0x7c).c_str();
            stats32::Take(Field(counts[j],0x7c));
            r.tint=counts[j].data[0xe8/4];
            r.clock=clocks[j].Flag(0x78);
            r.bar=clocks[j].data[0xac/4];
            r.fill=clocks[j].data[0xa4/4];
            for (int k=0;k<4;++k) {
                auto& text=Field(buttons[j],paths[k]);
                r.textures[k]=text.c_str();
                stats32::Take(text);
            }
        }
    }
};
} // namespace commandstock
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb28260,reinterpret_cast<void*>(commandstock::PrepareTexture));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(commandstock::Assign));
    HookJump(0xaacdb0,reinterpret_cast<void*>(commandstock::Category));
    return commandstock::Run<commandstock::Player>(argc>1?std::atoi(argv[1]):2048);
}
