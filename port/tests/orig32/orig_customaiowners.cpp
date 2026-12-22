#include "custom_ai_owners.h"
#include "vector_length.h"

namespace customaiowners {
struct Original {
    Trial t;
    Option item;
    U edit[14]{};
    Tree data;
    explicit Original(Trial trial) : t(trial),item(t.Kind()),
        data(Strings(t.Kind()==3?item.Address()+0xa0:P(edit)+0x2c)) {
        Check(Call(0xc3b3d0,{},{P(edit)})==P(edit));
        U p=item.Address(),name=p+Option::name[t.Kind()];
        Call(Slot(p,0),{0,p},{t.Kind()});
        Call(Slot(p,1),{0,p},{U(t.Preset())});
        Set(p+12,t.Value(0));Set(p+40,t.Value(1));
        Set(name,t.Value(2));Set(name+28,t.Value(3));
        Field(name+56)=t.Data();
        Field(name+60)=t.HasControls()?P(edit):0;
        switch (t.Kind()) {
        case 0:
            Call(0xc31e80,{p+0x44,0,0,0,0,0,t.Number()},{0x3f800000u});
            Call(0xc31ea0,{p+0x44},{1,t.Number()});
            break;
        case 1:
            StringCall(0xc32020,p+0x44,t.Value(0));
            StringCall(0xc321c0,p+0x44,t.Value(0));
            break;
        case 2:{
            U key=1;
            Field(p+0x44)=t.Number();
            Field(Call(0xc3b870,{p+0x88,0,0,0,0,P(&key)}))=t.Number();
            break;
        }
        case 3:SetValue(p,t.Value(4));break;
        }
    }
    ~Original() { Call(0xc3abf0,{},{P(edit)}); }
    void ShowBase(U p) const {
        U name=p+Option::name[t.Kind()];
        Check(Field(name+60)==(t.HasControls()?P(edit):0));
        State(Field(p+8),Field(p+4)&255,Field(name+56),Field(name+60)!=0);
        Text(Read(p+12));Text(Read(p+40));
        Text(Read(name));Text(Read(name+28));
    }
    void Show() {
        U p=item.Address();
        ShowBase(p);
        if (t.Kind()==1) Text(Read(p+0x64));
        else if (t.Kind()==3) Text(Read(p+0x44));
        else Word(Field(p+0x44));
    }
    void Assign(U key,const std::string& value) {
        Set(Call(0xc3ba70,{0,P(&key),0,0,0,data.object}),value);
    }
    void Get(U key) const {
        U found=0;
        Check(Call(0xc3bc20,{P(&found),data.object},{P(&key)})==P(&found));
        if (found==data.End()) std::printf(" miss");
        else Text(Read(found+16));
    }
    void Insert(U key,const std::string& value,U hint) {
        U pair[8]{};
        S s{};
        s.capacity=15;Set(P(&s),value);
        Check(Call(0xc3df40,{0,0,P(&s)},{P(pair),P(&key)})==P(pair));
        stats32::Take(s);
        U i=data.Insert(hint%(data.Size()+1),P(pair));
        Call(0xc3cb50,{},{P(pair)});
        Text(Read(i+16));
    }
    void Erase(U i,U j) {
        i%=data.Size()+1;j%=data.Size()+1;
        if (i>j) std::swap(i,j);
        U n=data.Erase(i,j);
        Word(n==data.End()?~0u:Field(n+12));
    }
    static void Print(const Tree& tree) {
        Word(tree.Size());
        tree.Each([](U n){ Word(Field(n+12));Text(Read(n+16)); });
    }
    void Dump() const { Print(data); }
    void Copy() {
        if (t.Kind()==1) {
            U temp[3]{};
            Check(Call(0xc3e200,{},{P(temp)})==P(temp));
            Call(0xc3e260,{P(temp)});
            Check(!temp[1] && !temp[2]);
        } else {
            Option copy(item);
            U p=copy.Address();
            ShowBase(p);
            U temp[3]{};
            switch (t.Kind()) {
            case 0:
                Word(Field(p+0x44));
                Word(CallSSE(0xc31ec0,{0,0,0,0,0,p+0x44},{1}));
                Check(Call(0xc37a40,{},{P(temp),p+0x9c})==P(temp));
                Call(t.i%8?0xc3c6e0:0xc3e1b0,{P(temp)});
                break;
            case 2:
                Word(Field(p+0x44));
                Check(Call(0xc37af0,{},{P(temp),p+0x88})==P(temp));
                Word(Field(Field(temp[1])+16));
                Call(0xc3b970,{P(temp)});
                break;
            case 3:Text(Read(p+0x44));Print(Strings(p+0xa0));break;
            }
        }
        U temp[3]{};
        Check(Call(0xc37b40,{},{P(temp),data.object})==P(temp));
        Check(data.End()!=temp[1]);
        Print(Strings(P(temp)));
        Call(t.i%2?0xc3bbe0:0xc3d370,{P(temp)});
        Check(!temp[1] && !temp[2]);
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="map/set<T> too long";
        U full[]{0,0,0x7fffffe};
        Call(0xc3ec40,{0,0,0,0,0,P(full)},{0,1,0});
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace customaiowners

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    // The only raw references to these two uncalled adapters straddle
    // instruction boundaries. Compare the exact word operations directly.
    unsigned slots[3]{777,3,444};
    customaiowners::Check(Call(0xc3e9c0,{P(slots)})==P(slots+1));
    Call(0xc40520,{P(slots+1),122});
    customaiowners::Check(slots[0]==777 && slots[1]==122 && slots[2]==444);
    customaioptions::MapCleanup(0xc3bb50,0xc3bbc6,0xc3d370);
    customaioptions::MapCleanup(0xc3eb90,0xc3ec27,0xc411c0);
    customaioptions::MapCleanup(0xc3ee80,0xc3ef07);
    customaioptions::MapCleanup(0xc41300,0xc4137a);
    customaioptions::MapCleanup(0xc3c650,0xc3c6c6,0xc3e1b0);
    customaioptions::MapCleanup(0xc407d0,0xc40857);
    customaioptions::MapCleanup(0xc43460,0xc434e7);
    return customaiowners::Run<customaiowners::Original>(argc,argv);
}