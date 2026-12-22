#pragma once
#include "campaignmenu_fixture.h"

namespace campaignoperation {
using campaignmenu::Check;
using campaignmenu::U;
inline constexpr const char* names[]{"t_op_title","t_op_text","op_movie","op_image",
                                    "progress_prev","progress_sc2_ca_u01","progress_sc2_ca_tut_02"};
inline constexpr char setup[]=R"(
function begin(i)
    trace=''
    f=i%4==0 and "Tutorial" or "UEF"
    local v=i%9
    local pc={movie='pc_movie'}
    local pad={movie='/movies/very_long_gamepad_name.usm'}
    if v==1 then pc.movie=nil pad.movie=nil end
    if v==2 then pc.movie='fail' pad.movie='fail' end
    info={[f]={pc=pc,gamepad=pad}}
    seq={ [f]={'SC2_CA_U01','SC2_CA_TUT_02','Third'} }
    if i%13==0 then seq=nil end
    if i%13==1 then seq[f]=nil end
    if i%13==2 then seq[f]={} end
    omit=i%13==3
end
function changeMovie()
    info[f].pc.movie='/movies/replacement_pc_preview.usm'
    info[f].gamepad.movie='pad2'
end
function clearMovies()
    info[f].pc.movie=nil
    info[f].gamepad.movie=nil
end
function import(path)
    trace=trace..' ('..path..')'
    if path=='/lua/ui/campaign/campaignmanager.lua' then return {campaignSequence=seq} end
    if omit then return nil end
    return {OPERATION_NUMBER='02: ',OPERATION_NAME='Name',OPERATION_DESC='Narrative text'}
end
function LOC(s)
    trace=trace..' ['..s..']'
    return 'localized '..s
end
)";

struct Case {
    U i;
    const char* Faction() const { return i%4?"UEF":"Tutorial"; }
    bool Controller() const { return i&32; }
    int First() const { return i%7==2?-1:i%5==3?3:0; }
    int Second() const { return (i/5)%3; }
    bool Replace() const { return (i/8)%3==1; }
    bool Loop() const { return i&2; }
    std::string Script() const { return "begin("+std::to_string(i)+")"; }
};
inline void Prepared(const char* path) { std::printf(" [%s]",path); }
inline void State(int index,const char* op,bool visible,bool playing,const char* movie,
                  const char* name,const char* description) {
    std::printf(" %d/%s/%d%d(%s):%s|%s",index,op,visible,playing,movie,name,description);
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        probe.Test(Case{U(i)});
        std::puts("");
    }
    return 0;
}
} // namespace campaignoperation