#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace admission {
using U=std::uint32_t;
using Byte=unsigned char;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"admission test %d\n",line);std::abort(); }
}
struct Player {
    U id;
    int team;
    Byte slot,start;
    bool human,observer;
    void Print() const {
        std::printf(" %u.%d.%u.%u.%u%u",id,team,slot,start,human,observer);
    }
};
struct Trial {
    U i;
    Byte Limit() const { return i%11==4 ? 0:Byte(2+(i/3)%8); }
    Byte Starts() const { return i%11==1 ? 0:Byte(1+(i/25)%8); }
    Byte Players() const { return i%11==3 ? Limit():Byte((i*13+i/3)%(Limit()+1)); }
    bool Spectators() const { return i%4!=2; }
    bool Direct() const { return i%6==0; }
    bool Prepare() const { return i%5==1; }
    bool Gate() const { return i%17==7; }
    Player Entry(U j) const {
        Byte slot=Byte(i%7==5 ? j/2:Players()-1-j);
        return {i*16+j,int((i+j)%4),slot,Byte((i+j)%StartsNonzero()),
                (i+j)%3!=1,i%5==2 && j%2!=1};
    }
    Byte StartsNonzero() const { return Starts()?Starts():1; }
    Byte Humans() const {
        Byte n=0;
        for (U j=0;j<Players();++j) if (Entry(j).human) ++n;
        return n;
    }
    Player Candidate() const { return {i*16+15,int(i%3)-1,91,92,i%2==1,i%11==7}; }
};
inline bool Gate(Player& p,U& reason,U pass) {
    std::printf(" g%u",pass);
    p.Print();
    if (pass==1 && p.id%5==0) p.team=77;
    if (pass==2 && p.id%7==0) { reason|=0x4000;return false; }
    return true;
}
template<class Client> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        Client client(t);
        U reason=(i<<16)|3u;
        bool ok=client.Enter(t,reason);
        std::printf(" %u.%x",ok,reason);
        client.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace admission
