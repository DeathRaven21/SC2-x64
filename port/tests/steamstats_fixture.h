#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace steamstats {
using U=unsigned;
using Id=std::uint64_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"profile check %d\n",line);std::abort(); }
}
inline U Bits(float x) { U i;std::memcpy(&i,&x,4);return i; }
struct Trial {
    U i;
    bool Enabled() const { return i%17!=1; }
    bool Stats() const { return i%17!=4; }
    bool User() const { return i%17!=6; }
    bool LoggedOn() const { return i%17!=7; }
    bool CanRequest() const { return Enabled() && Stats() && User() && LoggedOn(); }
    U App() const { return 0xf1000000u+i; }
    Id UserId() const { return 0xcabc4400ae120011ULL+(Id(i)<<19); }
    Id RequestId(U count) const { return i%19==5?0:0x5ac0280042347200ULL+count+(Id(i)<<29); }
    U StoreResult() const { return i%3==0?1:i%3==1?8:2; }
};
struct Packet {
    Id game;
    int result;
    U pad;
    Id user;
};
static_assert(sizeof(Packet)==24);
inline Trial trial{};
inline U requests=0,reads=0;
inline std::vector<std::string> keys;
inline void Describe(U i,U kind,const char* key) {
    if (!trial.i) {
        Check(i==keys.size());
        keys.emplace_back(key);
        std::printf(" %u.%u.%s",i,kind,key);
    } else Check(i<keys.size() && keys[i]==key);
}
inline U Index(const char* key) {
    for (U i=0;i<keys.size();++i) if (keys[i]==key) return i;
    Check(false);
    return 0;
}
inline void Watch(U id,U size,Id pending,bool active) {
    std::printf(" %c%u.%u.%llx",active?'+':'-',id,size,(unsigned long long)pending);
}
inline Id Request(Id user) {
    Check(user==trial.UserId());
    auto token=trial.RequestId(++requests);
    std::printf(" ?%llx",(unsigned long long)token);
    return token;
}
inline bool ReadInt(const char* name,int& value) {
    U id=Index(name);
    bool ok=(id+trial.i+ ++reads)%11!=0;
    if (ok) value=int((id+13)*0x12345u+trial.i*21841u+reads);
    std::printf(" i%u.%u",id,ok);
    return ok;
}
inline bool ReadFloat(const char* name,float& value) {
    U id=Index(name);
    bool ok=(id+trial.i+ ++reads)%7!=0;
    if (ok) value=float(int((id+7)*41+reads)-int(trial.i))*0.0625f;
    std::printf(" f%u.%u",id,ok);
    return ok;
}
inline bool WriteInt(const char* name,int value) {
    U id=Index(name);
    std::printf(" I%u.%x",id,U(value));
    return (id+trial.i)%5!=0;
}
inline bool WriteFloat(const char* name,float value) {
    U id=Index(name);
    std::printf(" F%u.%x",id,Bits(value));
    return (id+trial.i)%5!=0;
}
inline bool Update(const char* name,float count,double seconds) {
    U id=Index(name);
    Check(double(float(seconds))==seconds);
    std::printf(" A%u.%x.%x",id,Bits(count),Bits(float(seconds)));
    return (id+trial.i)%7!=0;
}
inline bool StoreData() { std::printf(" W");return trial.i%3!=0; }
inline void Snapshot(bool ready,Id pending,int value,float n,float sum,float duration) {
    std::printf(" =%d.%llx.%x.%x.%x.%x",ready,(unsigned long long)pending,
                U(value),Bits(n),Bits(sum),Bits(duration));
}
template<class Driver> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<trials;++i) {
        trial={i};
        requests=reads=0;
        std::printf("%u",i);
        {
            Driver d;
            for (U j=0;j<181;++j) d.DescribeRow(j);
            auto sample=[&] { d.Show();std::printf(" %d",d.Store()); };
            d.Change();
            sample();
            if (i%4==0) Check(d.RequestAgain()==trial.CanRequest());
            if (trial.CanRequest()) {
                Id game=trial.App();
                Packet data{game,1,0,trial.UserId()};
                d.Receive(data,false,d.Pending()^0x100000000ULL);
                Check(!d.Ready());
                if (i%4==2) {
                    data.game^=0x100000000ULL;
                    d.Receive(data,false,d.Pending());
                    Check(!d.Ready());
                    data.game=game;
                    Check(d.RequestAgain());
                }
                if (i%5==2) {
                    data.result=2;
                    d.Receive(data,false,d.Pending());
                    Check(!d.Ready());
                    data.result=1;
                    Check(d.RequestAgain());
                }
                if (i&1) d.Receive(data);
                else d.Receive(data,i%3!=0,d.Pending());
                Check(d.Ready());
                d.Change();
                sample();
                data.game^=1;
                data.result=2;
                d.Stored(data,false);
                Check(d.Ready());
                data.game=game;
                data.result=int(trial.StoreResult());
                d.Stored(data,i&2);
                d.Show();
                if (i%6==5) {
                    Check(d.RequestAgain());
                    d.Show();
                }
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamstats
