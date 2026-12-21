#include "fresh_script.h"
#include "../simorders_fixture.h"

namespace simorders {
using armycreate::Show;
static U __fastcall SiloBuild(U self,U,U kind) {
    Show(Word(self+4));Show(kind);
    return 0;
}
static void Play(U sim,const Trial& d) {
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    U rules=Word(sim+0x8cc),arm=Word(Word(sim+0x938)),units[6]{};
    for (U j=0;j<d.count;++j) {
        spawn32::Creation data{};
        data.army=arm;
        data.bp=Call(0x5b6f60,{0,rules},{U(j!=0)});
        Verify(data.bp);
        data.pose[0]=1;data.pose[4]=d.x+float(5*j);data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
        data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
        U u=units[j]=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
        Verify(u && Word(u+0x75c));
        Word(u+0x730)=j%2 ? 0x43800000:0;
        Word(u+0x738)=d.caps[j];
    }
    Word(units[1]+0x18c)|=((d.order-123)&64)<<2;
    U tmp[13]{},table[5]{};
    Call(0x4fb060,{},{P(tmp)});
    blueprint32::Get(attached,table,"expired");
    Call(0x4fb3a0,{P(table),P(tmp)});
    blueprint32::Release(table);
    Call(0x4fb400,{},{P(tmp)});
    U vtable[9]{},mock[6][2]{},saved[6]{};
    vtable[8]=reinterpret_cast<U>(SiloBuild);
    for (U j=0;j<d.count;++j) {
        mock[j][0]=P(vtable);mock[j][1]=j;
        saved[j]=Word(units[j]+0x860);
        Word(units[j]+0x860)=j==2 && d.order%2 ? 0:P(mock[j]);
    }
    Run(d.silos);
    for (U j=0;j<d.count;++j) Word(units[j]+0x860)=saved[j];
    Run(d.probe);
    // Give one carrier a passenger, once duplicated and once absent.
    U actor=units[1],rider=units[2],children[2]{rider+8,rider+8};
    U begin=Word(actor+0x1e8),end=Word(actor+0x1ec);
    Verify(begin==end && !Word(rider+0x1f4) && !Word(rider+0x77c));
    const U count=(d.order-123)%3;
    Word(actor+0x1e8)=P(children);
    Word(actor+0x1ec)=P(children+count);
    if (count) Word(rider+0x1f4)=actor+12;
    if (count && d.order%4) Word(rider+0x77c)=actor+4;
    Run(d.transport);
    Word(rider+0x1f4)=Word(rider+0x77c)=0;
    Word(actor+0x1e8)=begin;Word(actor+0x1ec)=end;
    // The only reads from this substituted owner are index and alliance sets.
    U neutral[0x210/4]{};
    neutral[2]=Word(arm+8)+1;
    Word(units[2]+0x1b0)=P(neutral);
    Run(d.capture);
    Word(units[2]+0x1b0)=arm;
    Word(units[1]+0x18c)&=~0x100u;
    Run(d.production);
    U ability[0x380/4]{},entries[6][14]{},prev[6]{};
    const auto text=[](U p,const char* value) {
        auto n=std::strlen(value);
        std::memcpy(reinterpret_cast<void*>(p+4),value,n+1);
        Word(p+0x14)=U(n);Word(p+0x18)=15;
    };
    text(P(ability)+8,"base");text(P(ability)+0x64,"alpha");
    for (U j=0;j<d.count;++j) {
        U u=units[j];
        prev[j]=Word(u+0x5b8);
        Verify(prev[j]==Word(u+0x5bc));
        U* info=entries[j];
        info[0]=0x1361d10;info[1]=P(ability);info[2]=info[3]=~0u;
        info[5]=d.Enabled(j);
        text(P(info)+24,"slot");
        Word(u+0x5b8)=P(info);Word(u+0x5bc)=P(info+14);
    }
    Run(d.ability);
    for (U j=0;j<d.count;++j) {
        U u=units[j],immediate=Word(u+0x764);
        Show((Word(immediate+12)-Word(immediate+8))/8);
        for (U p=Word(immediate+8);p!=Word(immediate+12);p+=8) {
            U c=Word(p)-4;
            Verify(c+4);
            Show(Word(c+0x40));Show(Word(c+0x98));Show((Word(c+0x104)-Word(c+0x100))/4);
            const auto& data=*reinterpret_cast<const reftest::Text*>(c+0x60);
            Show(data.size);
            for (U k=0;k<data.size;++k) Show(static_cast<unsigned char>(reftest::Data(data)[k]));
            U target[5]{};
            Call(0x6a0d60,{P(target),c+0x124});
            for (U word:target) Show(word);
        }
        Word(u+0x5b8)=Word(u+0x5bc)=prev[j];
    }
    for (auto unit:units) {
        if (!unit) continue;
        U q=Word(unit+0x75c);
        Show((Word(q+0x14)-Word(q+0x10))/8);
        for (U p=Word(q+0x10);p!=Word(q+0x14);p+=8) {
            U c=Word(p)-4;
            Verify(c+4);
            Show(Word(c+0x40));Show(Word(c+0x98));Show((Word(c+0x104)-Word(c+0x100))/4);
            Show((Word(c+0x148)>>16)&255);
            Show(Word(c+0x44));
            if (Word(c+0x44)!=~0u) for (U a=0x48;a<0x5c;a+=4) Show(Word(c+a));
            if (Word(c+0x98)==9 || Word(c+0x98)==10 || Word(c+0x98)==29) {
                Show(Word(Word(c+0x5c)+0x5c));
                U cells=Word(c+0xc8),end=Word(c+0xcc);
                Verify(end>=cells && end-cells<=16);
                Show((end-cells)/4);
                for (U i=cells;i!=end;i+=4) Show(Word(i));
            }
            if (Word(c+0x98)==30) {
                const auto& text=*reinterpret_cast<const reftest::Text*>(c+0x60);
                Show(text.size);
                for (U j=0;j<text.size;++j) Show(static_cast<unsigned char>(reftest::Data(text)[j]));
            }
            Show((Word(c+0x158)-Word(c+0x154))/8);
            for (U p=Word(c+0x154);p!=Word(c+0x158);p+=8) Show(Word(Word(p)-4+0x40));
            U target[5]{};
            Call(0x6a0d60,{P(target),c+0x124});
            for (U word:target) Show(word);
        }
    }
    for (U j=0;j<d.count;++j) {
        U u=units[j];
        Word(u+0x738)|=0x00340002u;
        if (j && (d.order+j)%2) Word(u+0x358)=5;
    }
    for (auto* code:{&d.control,&d.finish}) {
        Run(*code);
        for (U u:units) if (u) {
            U q=Word(u+0x75c);
            Show((Word(q+0x14)-Word(q+0x10))/8);
            for (U p=Word(q+0x10);p!=Word(q+0x14);p+=8) Show(Word(Word(p)-4+0x98));
            U b=Word(u+0x85c);
            Show(b ? (Word(b+0x68)-Word(b+0x64))/8:0);
            if (b) for (U p=Word(b+0x64);p!=Word(b+0x68);p+=8) {
                U c=Word(p)-4;
                Show(Word(c+0x98));Show((Word(c+0x148)>>16)&255);
                U target[5]{};
                Call(0x6a0d60,{P(target),c+0x124});
                for (U word:target) Show(word);
            }
        }
    }
}
} // namespace simorders
int main(int argc,char** argv) {
    return freshscript::Cases<simorders::Trial>(argc,argv,
        {0x106b1a0,0x107cc20,0x107cc30,0x107cc40,
         0x107d140,0x107d150,0x107d160,0x107d170,0x107d180,0x107d190,0x107d1a0,
         0x107d1b0,0x107d1c0,0x107d1d0,0x107d1e0,0x107d1f0,0x107d200,0x107d210,
         0x107d220,0x107d230,0x107d240,0x107d250,0x107d260,0x107d270,0x107d280,
         0x107d290,0x107d2a0,0x107d2b0,0x107d2c0,0x107d2d0,0x107d2e0,0x107d2f0,0x107d300,0x107d310,
         0x107d320,0x107d330,0x107d340,0x107d350,0x107d360,0x107d370,0x107d380,
         0x107d390,0x107d3a0,0x107d3b0},simorders::Play);
}
