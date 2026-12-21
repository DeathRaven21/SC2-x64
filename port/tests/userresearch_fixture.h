#pragma once
#include "userorders_fixture.h"

namespace userresearch {
using userorders::U;
using userorders::Show;
using userorders::Wire;

template<class Client> int Run(int argc,char** argv) {
    auto n=argc>1?std::atoi(argv[1]):384;
    for (int i=0;i<n;++i) {
        U index=i,source=i%31==30?255:i%255,beat=i%2?0xfffffffcu:30+index;
        Client client(source);
        Show(i);Show(source);
        U ids[12];
        for (U k=0;k<12;++k) {
            ids[k]=((source+1)%255<<24)|(17*k+1);
            client.Create(ids[k],k+1,true,beat);
            client.Confirm(ids[k],k%2,(index+k)%2,index*100+k);
        }
        client.Apply(ids,index%13);
        client.Read(ids[0]);
        // Append, remove just the first occurrence, and coalesce army edits
        // when the same command changes on both queues within a single beat.
        for (U k=0;k<36;++k) {
            U id=ids[(index+k/6)%12];
            switch ((k+index)%8) {
            case 0:client.Remove(id,beat+k/9);break;
            case 1:client.Add(id,beat+k/9,1);break;
            default:client.Add(id,beat+k/9,0);
            }
            if (k%6==5) client.Read(id);
        }
        client.Advance(beat);
        client.Read(ids[index%12]);
        client.Clear(beat+4);
        for (U k=0;k<10;++k) {
            U id=ids[k];
            client.Add(id,beat+4+k,0);
            client.Remove(id,beat+4+k);
        }
        client.Read(ids[0]);
        client.Advance(beat+13);
        client.Read(ids[0]);
        client.Erase(ids,3);
        client.Read(ids[0]);
        client.Apply(ids+3,6);
        std::putchar('\n');

        for (U k=0;k<8;++k) {
            U army=(index+k)%2;
            Show(i);Show(k);
            client.Submit(army,beat+14+k,120+k,index%4,(index+k)%6==3);
            U id=client.Last(army);
            client.Read(id,army);
            if (id!=~0u && k%2) client.Create(id,0xfeed,true,beat+22);
            client.Advance(beat+15+k);
            client.Read(id,army);
            std::putchar('\n');
        }

        U id=client.Allocate();
        Show(id);
        if (id!=~0u) {
            client.Create(id,42,false,beat);
            client.Erase(&id,1);
            for (U k=0;k<101;++k) {
                client.Advance(beat+24+k);
                if (k>=97) Show(client.Allocate());
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace userresearch
