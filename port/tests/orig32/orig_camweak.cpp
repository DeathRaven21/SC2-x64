#include "bvser.h"
#include "../camweak_fixture.h"

namespace camweak {
using bvser32::Word;
struct Original {
    U unit[owners][8]{},storage[local][2]{};
    U items[4]{P(storage),P(storage),P(storage+local),P(storage)};
    void Insert(U pos,const U* ids,U count) {
        U buffer[24][2]{};
        for (U j=0;j<count;++j) {
            if (ids[j]==owners) continue;
            auto& head=unit[ids[j]][2];
            buffer[j][0]=P(&head);
            buffer[j][1]=head;
            head=P(buffer[j]);
        }
        Call(0x9c6c10,{P(items)},{items[0]+pos*8,P(buffer),P(buffer+count)});
        Call(0x9c6da0,{0,0,P(buffer),0,P(buffer+count)});
    }
    void Repeat(U pos,U start,U len) {
        U first=items[0]+start*8;
        Call(0x9c6c10,{P(items)},{items[0]+pos*8,first,first+len*8});
    }
    void Expire(U j) {
        U& first=unit[j][2];
        while (first) {
            U link=first;
            first=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Collections(U trial) {
        U selected[3]{},tracked[3]{0,Call(0x9c6ae0),0};
        Call(0x9c5d40,{0,0,0,0,P(selected)});
        for (U j=0;j<owners;++j) {
            U out[3]{},subject=P(unit[(j+trial)%owners]),head=tracked[1];
            Call(0x9c5d70,{0,0,0,0,P(out)},{P(selected),subject});
            U link=subject+8;
            const U last=Word(head+4);
            const U next=Call(0x9c7890,{},{head,last,P(&link)});
            Word(last)=Word(head+4)=next;
            Call(0x9c78e0,{0,P(tracked)});
        }
        U copied=0;
        Check(Call(0x9c6800,{P(&copied),P(selected)})==P(&copied));
        Print(copied);Print(Call(0x9c9610,{P(tracked+2)}));
        if (trial&1) Call(0x9c8110,{P(selected)});
        Print(selected[2]);
        Call(0x9c6000,{P(tracked)});
        Call(0x9c5e30,{P(selected)});
        Check(!tracked[1] && !selected[1]);
        U list[2]{},a[2]{},b[2]{};
        list[0]=a[1]=P(b);list[1]=b[0]=P(a);a[0]=b[1]=P(list);
        Call(0x9c5fc0,{P(trial&1?a:b)});
        Check(list[0]==list[1] && list[1]==P(trial&1?b:a));
        Call(0x9c5fc0,{P(trial&1?b:a)});
        Check(list[0]==P(list) && list[1]==P(list));
    }
    void Clear() { Call(0x9c6250,{0,0,0,0,0,P(items)}); }
    void Report(U count) {
        Check((items[1]-items[0])/8==count);
        Print((items[2]-items[0])/8);Print(U(items[0]==items[3]));
        for (U p=items[0];p<items[1];p+=8) {
            U head=Word(p);
            std::putchar('0'+(head?(head-8-P(unit))/sizeof(unit[0]):owners));
        }
        for (auto& u:unit) {
            std::putchar('/');
            U seen=0;
            for (U p=u[2];p;p=Word(p+4)) {
                Check(++seen<=count && p>=items[0] && p<items[1]);
                std::printf("%u,",(p-items[0])/8);
            }
        }
    }
};
} // namespace camweak

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return camweak::Run<camweak::Original>(argc,argv);
}
