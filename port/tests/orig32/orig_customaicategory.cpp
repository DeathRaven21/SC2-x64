#include "custom_ai_owners.h"
#include "../customaicategory_fixture.h"
#include "vector_length.h"

namespace customaicategory {
struct Original {
    static constexpr U rows=0x18f5af8;
    U number,row[12]{};
    explicit Original(U i) : number(i) { Check(Call(0xc3bf90)==rows); }
    ~Original() {
        Call(number%2?0xc3d8c0:0xc3bfb0);
        Check(!Field(rows+4) && !Field(rows+8) && !Field(rows+12));
    }
    U At(U i) const { return Field(rows+4)+48*i; }
    void Start(const std::string& label,U id) {
        Check(Call(0xc32420,{},{P(row)})==P(row));
        Check(!row[8] && !row[9] && !row[10] && !row[11]);
        Set(P(row),label);
        row[11]=id;
    }
    void Push(U at,U id) {
        if (row[8]+4*at==row[9]) Call(0xc3bf10,{0,0,P(row+7),0,0,P(&id)});
        else Call(0xc3f3f0,{},{P(row+7),row[8]+4*at,P(&id)});
        Show((row[10]-row[8])/4);
    }
    void Edit(U n,U id) { Call(0xc3bf10,{0,0,At(n)+28,0,0,P(&id)}); }
    void Clone(U at,U from) { Call(0xc3f6f0,{},{rows,At(at),At(from)}); }
    void Add(U at) {
        if (At(at)==Field(rows+8)) Call(0xc3bfe0,{rows,P(row)});
        else {
            U result=0;
            Check(Call(0xc3d7b0,{0,0,0,0,0,rows},{P(&result),At(at),P(row)})==P(&result));
            Check(result==At(at));
        }
        U copy[12]{};
        Call(0xc44d60,{0,0,0,0,0,P(row)},{P(copy)});
        Check(Read(P(copy))==Read(P(row)) && copy[11]==row[11]);
        Check(copy[9]-copy[8]==row[9]-row[8]);
        if (row[9]!=row[8])
            Check(copy[8]!=row[8] && !std::memcmp(reinterpret_cast<void*>(copy[8]),
                                                   reinterpret_cast<void*>(row[8]),row[9]-row[8]));
        Call(number%2?0xc3beb0:0xc3d6d0,{0,0,0,0,P(copy+7)});
        Check(!copy[8] && !copy[9] && !copy[10]);
        Call(0xc37530,{},{P(copy)});
        Call(0xc37530,{},{P(row)});
    }
    void Assign(U to,U from) {
        Check(Call(0xc43e50,{},{At(from),At(from+1),At(to)})==At(to+1));
    }
    void Erase(U a,U b) {
        U result=0;
        Check(Call(0xc3d820,{},{rows,P(&result),At(a),At(b)})==P(&result));
        Show((result-At(0))/48);
    }
    void Trace() const {
        Size((Field(rows+8)-At(0))/48,(Field(rows+12)-At(0))/48);
        for (U p=At(0);p!=Field(rows+8);p+=48) {
            Text(Read(p));
            Show(Field(p+44));
            U first=Field(p+32),last=Field(p+36);
            Size((last-first)/4,(Field(p+40)-first)/4);
            for (U v=first;v!=last;v+=4) Show(Field(v));
        }
    }
    static void Limits() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        for (U operation:{0xc3f5d0,0xc3f9e0}) {
            vector32::captured=false;
            Call(operation);
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
    }
};

void Cleanup(U operation,std::initializer_list<U> handlers) {
    using vector32::Read;
    U thunk=Read(operation+6);
    Check((Read(thunk)&255)==0xb8);
    U info=Read(thunk+1);
    Check(Read(info)==0x19930522 && Read(info+12)==handlers.size());
    U block=Read(info+16);
    for (U handler:handlers) {
        U entry=Read(block+16);
        Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
        Check(Read(entry+12)==handler);
        bool rethrown=false;
        for (U pc=handler;pc<handler+80;++pc)
            if ((Read(pc)&255)==0xe8 && pc+5+Read(pc+1)==0xf0dc2a) rethrown=true;
        Check(rethrown);
        block+=20;
    }
}
} // namespace customaicategory

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    using namespace customaicategory;
    Cleanup(0xc3be00,{0xc3be95});
    Cleanup(0xc3f3f0,{0xc3f50d,0xc3f519});
    Cleanup(0xc3f6f0,{0xc3f87a,0xc3f95c});
    Cleanup(0xc44870,{0xc448e3});
    Cleanup(0xc44be0,{0xc44c46});
    Cleanup(0xc44ee0,{0xc44f54});
    return customaicategory::Run<Original>(argc,argv);
}