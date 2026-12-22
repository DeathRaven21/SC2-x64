#include "custom_ai_options.h"
#include "vector_length.h"
#include "../sceneactions_fixture.h"

namespace sceneactions {
using S=stats32::Text;
using customaioptions::Tree;
struct Entry {
    S key{},arg{};
    explicit Entry(U i) {
        Call(0xb11ae0,{P(this)});
        Check(!key.size && !arg.size && key.capacity==15 && arg.capacity==15);
        auto a=Item(i),b=Item(i+3);
        Call(0x405770,{0,P(&key)},{P(a.data()),U(a.size())});
        Call(0x405770,{0,P(&arg)},{P(b.data()),U(b.size())});
    }
    ~Entry() { Call(0xb11b00,{0,0,0,0,P(this)}); }
};
static_assert(sizeof(Entry)==56);
struct List {
    U proxy=0,first=0,last=0,limit=0;
    U At(U index) const { return first+index*56; }
    void Append(const Entry& item) { Call(0xb12690,{P(this)},{P(&item)}); }
    void Show() const {
        State((last-first)/56,(limit-first)/56);
        for (U p=first;p!=last;p+=56) {
            auto* pair=reinterpret_cast<const Entry*>(p);
            Pair(std::string(pair->key.c_str(),pair->key.size),std::string(pair->arg.c_str(),pair->arg.size));
        }
    }
};
struct Original {
    U widget[32]{};
    Tree map{P(widget)+0x34,0,0xb13230,0xb13e00,0xb14050,0xb13f80,0xb13f60};
    List standalone;
    Original() {
        Check(Call(0xb129f0,{0,0,0,0,map.object})==map.object);
        Call(0xb12540,{P(&standalone)});
    }
    ~Original() {
        Call(0xb12630,{0,0,0,0,P(&standalone)});
        Call(0xb12c10,{map.object});
        Check(!standalone.first && !standalone.last && !standalone.limit && !map.End() && !map.Size());
    }
    void Insert(U at,U index,U direct) {
        Entry item(index);
        U tmp[14]{};
        Call(index%2?0xb14840:0xb14a20,{0,0,0,0,0,P(&item)},{P(tmp)});
        if (direct) Call(0xb13520,{},{P(&standalone),standalone.At(at),P(tmp)});
        else {
            U out=0;
            Check(Call(0xb12cf0,{0,0,0,0,0,P(&standalone)},{P(&out),standalone.At(at),P(tmp)})==P(&out));
            Check(out==standalone.At(at));
        }
        Call(0xb11b00,{0,0,0,0,P(tmp)});
    }
    void Trace() {
        standalone.Show();
        List copy{};
        Check(Call(0xb12550,{},{P(&copy),P(&standalone)})==P(&copy));
        copy.Show();
        Call(0xb12da0,{0,0,0,0,P(&copy)});
        Check(!copy.first && !copy.last && !copy.limit);
        for (U operation:{0xb11b50,0xb11b90}) {
            U pair[5]{};
            Call(0xb12550,{},{P(pair+1),P(&standalone)});
            Call(operation,{0,0,0,0,P(pair)});
            Check(!pair[2] && !pair[3] && !pair[4]);
        }
    }
    void Send(U key,const List& list) {
        List arg{};
        Call(0xb12550,{},{P(&arg),P(&list)});
        Call(0xb11d70,{0,P(widget)},{key,arg.proxy,arg.first,arg.last,arg.limit});
    }
    void Add(U key,U count,U index) {
        List input{};
        for (U j=0;j<count;++j) input.Append(Entry(index+j));
        Send(key,input);
        Call(0xb12630,{0,0,0,0,P(&input)});
    }
    void Repeat(U key) {
        U pos=0;
        Call(0xb124e0,{P(&pos),map.object},{P(&key)});
        Check(pos && pos!=map.End() && Word(pos+12)==key);
        Send(key,*reinterpret_cast<List*>(pos+16));
    }
    U Groups() const { return map.Size(); }
    void Erase(U start,U end) {
        U node=map.Erase(start,end);
        std::printf(" next%08x",node==map.End()?~0u:Word(node+12));
    }
    void Dump() {
        map.Each([&](U n) {
            std::printf(" %08x",Word(n+12));
            reinterpret_cast<List*>(n+16)->Show();
        });
    }
};
} // namespace sceneactions

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0xb12550,{0xb12614});
    vector32::Cleanup(0xb13410,{0xb13493});
    vector32::Cleanup(0xb13520,{0xb136f5,0xb137e0});
    vector32::Cleanup(0xb145d0,{0xb14628});
    vector32::Cleanup(0xb148b0,{0xb1490d});
    vector32::Cleanup(0xb14b50,{0xb14ba7});
    sceneactions::Check(Call(0xb13dc0)==0xffffffffu/20);
    sceneactions::Check(Call(0xb13de0)==0xffffffffu/56);
    int result=sceneactions::Run<sceneactions::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0xb13870);
    sceneactions::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    vector32::expectedMessage="map/set<T> too long";
    vector32::captured=false;
    unsigned full[]={0,0,0xccccccbu};
    Call(0xb12a60,{0,0,0,0,0,P(full)},{0,1,0});
    sceneactions::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}