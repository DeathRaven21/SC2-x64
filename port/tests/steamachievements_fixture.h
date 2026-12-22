#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace steamachievements {
using U=unsigned;
using Id=std::uint64_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"achievement check %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U App() const { return 0xde310000+i; }
    Id UserId() const { return 0xabcc3200d1211100ULL+(Id(i)<<23); }
    Id Token(U number) const { return i%13==5?0:UserId()+number; }
    bool Enabled() const { return i%3==0; }
    bool Stats() const { return i%17!=3; }
    bool User() const { return i%17!=5; }
    bool LoggedOn() const { return i%17!=9; }
    bool Valid() const { return Stats() && User() && LoggedOn(); }
    bool Owner() const { return i%11!=4; }
    U Key() const { return i%47; }
    std::string Argument() const {
        switch (i%7) {
        case 0: return "nil";
        case 1: return "true";
        case 2: return "'17.5'";
        case 3: return "'text'";
        case 4: return "46.75";
        case 5: return "{}";
        default: return std::to_string(Key());
        }
    }
};
inline Trial trial{};
inline U requests=0;
inline std::vector<std::string> keys;
inline void Form(const char* name,const char* category,const char* help) {
    std::printf(" [%s.%s.%s]",name,category,help);
}
inline void Row(U i,const char* key,bool earned,const std::string& name,const std::string& desc) {
    if (keys.size()<=i) {
        Check(keys.size()==i);
        keys.push_back(key);
        std::printf(" %s",key);
    } else Check(keys[i]==key);
    std::printf(" [%d.%s.%s]",earned,name.c_str(),desc.c_str());
}
inline U Index(const char* key) {
    for (U i=0;i<keys.size();++i) if (keys[i]==key) return i;
    Check(false);
    return 0;
}
inline void Watch(U event,U size,Id id,bool active) {
    std::printf(" %c%u.%u.%llx",active?'+':'-',event,size,(unsigned long long)id);
}
inline Id Request(Id id) {
    Check(id==trial.UserId());
    std::printf(" Q%u",++requests);
    return trial.Token(requests);
}
inline bool Earned(const char* key,bool& value) {
    U n=Index(key);
    bool ok=(n+trial.i+requests)%7!=0;
    if (ok) value=((n+trial.i+requests)%2)==1;
    std::printf(" E%u.%d",n,ok);
    return ok;
}
inline const char* Text(const char* key,const char* field) {
    U n=Index(key);
    bool name=!std::strcmp(field,"name");
    Check(name || !std::strcmp(field,"desc"));
    static std::string result;
    result=(name?"n":"d")+std::to_string(n)+"/"+std::to_string(trial.i+requests);
    if ((n+trial.i)%13==6) result.clear();
    if (n==trial.Key()) result.append(name?117:235,char('a'+n%26));
    std::printf(" %c%u",name?'n':'d',n);
    return result.c_str();
}
inline bool Set(const char* key) {
    std::printf(" +%u",Index(key));
    return trial.i%4!=0;
}
inline bool Store() { std::printf(" W");return trial.i%5!=0; }
struct Event { Id game;int result;char rest[140]; };
static_assert(sizeof(Event)==152);
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        trial={i};
        requests=0;
        std::printf("%u",i);
        {
            Driver d;
            if (!i) d.Forms();
            d.Show();
            d.Apply();
            if (i%4==0) Check(d.RequestAgain()==trial.Valid());
            if (trial.Valid()) {
                Event e{trial.App(),1,{}};
                d.Receive(e,d.Pending()^0x400000000ULL);
                Check(!d.Ready());
                if (i%3==1) {
                    e.game^=0x800000000ULL;
                    d.Receive(e,d.Pending());
                    Check(!d.Ready());
                    e.game=trial.App();
                    Check(d.RequestAgain());
                }
                if (i%4==0) {
                    e.result=2;
                    d.Receive(e,d.Pending());
                    Check(!d.Ready());
                    e.result=1;
                    Check(d.RequestAgain());
                }
                if (i&1) d.Receive(e);
                else d.Receive(e,d.Pending());
                Check(d.Ready());
                d.Show();
                d.Apply();
                e.result=i%3==2?2:1;
                if (i%7==0) ++e.game;
                d.Stored(e);
                if (i%5==2) {
                    Check(d.RequestAgain() && d.Ready());
                    if (i%2) d.Receive(e,d.Pending());
                }
                d.Show();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamachievements
