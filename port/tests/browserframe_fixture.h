#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace browserframe {
using U=unsigned;
inline U trial;
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"browser frame %u %d\n",trial,line);std::abort(); }
}
enum { Server,Region,Mark,Password,Lock,Tag,Avatar,Row,SearchBox,Count };
constexpr const char* names[]{"tab_server","region_checkbox","region_check","password_checkbox",
                              "password_check","label_gamertag","avatar","row","search_edit"};
inline bool Bit(U n) { return ((trial*0x9e3779b9u)>>n)&1; }
inline U Mode() { return trial%2+1; }
inline U Tab() { return trial/4%3; }
inline U Selected() { return trial/5%14-1; }
inline U Filter() { return trial/7%4; }
inline U Status() { return trial/3%4; }
inline U Reason() {
    constexpr U values[]{0,0x2000,0x4000,0x6000,41};
    return values[trial/12%5];
}
inline bool Controller() { return trial%19==1; }
inline U Maps() { return trial/11%6; }
inline std::string MapID(U i) { return "map"+std::to_string(i%3); }
inline std::string Name(U i) { return "display name "+std::to_string(i+trial); }
inline const char* Query() {
    constexpr const char* names[]{"","example","custom search phrase longer than a short string"};
    return names[trial/5%3];
}
inline void Send(const char* event,U value=0) { std::printf(" %s=%u",event,value); }
inline std::string Localize(const char* group,const char* key) {
    return std::string(group?group:"-")+"/"+key;
}
inline void Find(U kind,U filter,bool password,bool dlc) {
    std::printf(" F%u%u%d%d",kind,filter,password,dlc);
}
inline void Frame(bool visible,U mode,U tab,U selected,U pending,U flags,U status,U reason,
                  U count,U servers,U friends) {
    std::printf(" [%u.%u.%u.%d.%u.%u.%u.%u.%u.%u.%u]",visible,mode,tab,int(selected),
                pending,flags,status,reason,count,servers,friends);
}
inline void Prompt(const char* text,const char* cancel) { std::printf(" D%s,%s",text,cancel); }
inline void Locate(const char* query) { std::printf(" Q[%s]",query); }
inline void TagName(const char* value) { std::printf(" T[%s]",value); }
inline U SourceIndex() { return (trial/6)%13; }
inline int Index(U i) { return int((trial+i*3)%14)-1; }
inline const char* SearchValue() { return Bit(9)?"local maps":"a second long synthetic search"; }
inline void ListState(U scroll,U tab,U sort,U prior,U ascending,U selected,U filter,bool password,
                      bool regionMark,bool passwordMark,const std::string& value) {
    std::printf(" A%u/%u/%u/%u/%u/%d/%u/%d%d%d[%s]",scroll,tab,sort,prior,ascending,int(selected),
                filter,password,regionMark,passwordMark,value.c_str());
}
template<class Probe> void Actions(Probe& p) {
    U mouse=Bit(8)?1:0;
    p.StartInput();
    for (U action:{0,3,4,5,6,6,7,7,8,9,10,11,12,12,13,16,17}) {
        Check(p.Action(action,mouse,Bit(2)?"synthetic command argument":""));
        p.List();
    }
    Check(!p.Action(20,13,""));
    p.HideInput();
    Check(p.Action(20,9,""));
    Check(p.Action(20,9,""));
    Check(p.Action(20,13,""));
    p.List();
    Check(p.Action(1,mouse,""));
    p.List();
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Probe p;
        p.Open();
        p.Show();
        if (!Controller()) {
            p.Search();
            p.Update();
            p.Show();
        }
        p.Close();
        p.Show();
        if (!Controller()) Actions(p);
        std::putchar('\n');
    }
    return 0;
}
} // namespace browserframe