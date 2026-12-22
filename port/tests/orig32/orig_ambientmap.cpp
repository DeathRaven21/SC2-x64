#include "ambient_map.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../ambientmap_fixture.h"

namespace ambientmap {
struct Original {
    Tree data;
    Original() { Check(Call(0xa9fa80,{0,0,0,0,P(&data)})==P(&data)); }
    ~Original() {
        Call(0xa9fab0,{P(&data)});
        Check(!data.head && !data.count);
    }
    U Size() const { return data.count; }
    static void Output(U node) {
        Check(!Word(node+40));
        Emit(sti32::strings::Text(node+12),sti32::strings::Text(node+44));
    }
    void Insert(U hint,const std::string& key,const std::string& value) {
        U node=data.Insert(data.At(hint),key,value);
        Check(sti32::strings::Text(node+12)==key);
        Output(node);
    }
    void Trace() const {
        Print(Size());
        U first=0,last=0;
        Check(Call(0xa9fae0,{P(&first),P(&data)})==P(&first));
        Check(Call(0xa9faf0,{P(&last),P(&data)})==P(&last));
        Check(!Size()==bool(Call(0xa9fb00,{0,P(&data)})&255));
        Check(last==data.head && first==Word(data.head));
        if (Size()) {
            auto root=Word(data.head+4);
            Check(Call(0xaa0610,{root})==first && Call(0xaa05f0,{root})==Word(data.head+8));
        }
        for (U n=0;n<data.count;++n) {
            Output(first);
            auto next=data.Next(first);
            Check(data.Prev(next)==first);
            first=next;
        }
        Check(first==last);
    }
    void Erase(U first,U last) {
        auto end=data.At(last);
        Check(data.Erase(data.At(first),end)==end);
    }
    static void Limit() {
        vector32::Cleanup(0xaa08a0,{0xaa091b});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="map/set<T> too long";
        U raw[]{0,0,0x4444443};
        Call(0xaa03e0,{0,0,0,0,0,P(raw)},{0,0,0});
        Check(vector32::captured);
    }
};
} // namespace ambientmap
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return ambientmap::Run<ambientmap::Original>(argc,argv);
}
