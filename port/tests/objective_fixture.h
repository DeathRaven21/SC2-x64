#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>

namespace objective {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"objective %d\n",line);std::abort(); }
}
inline void Text(const std::string& s) { std::printf(" %u:%s",U(s.size()),s.c_str()); }
inline void Item(const std::string& id,const std::string& type,const std::string& title,
                 const std::string& description,const std::string& progress,const std::string& image,
                 int start,int timer,int index,const std::string& complete,const std::string& extra) {
    std::printf(" [");
    for (auto* s:{&id,&type,&title,&description,&progress,&image,&complete,&extra}) Text(*s);
    std::printf(" %d/%d/%d]",start,timer,index);
}
inline void Target(int key,const std::string& name,const std::string& type,int tag,bool active,
                   const std::string& value) {
    std::printf(" {%d/%d/%d",key,tag,int(active));
    Text(name);Text(type);Text(value);
    std::printf("}");
}

inline const char* inspect="if type(v)=='table' then result=table.concat(v,'/') else result=tostring(v) end v=nil";
inline std::string Data(U n) {
    std::string s="local data={tag='other',type='PRIMary',title='Main title',description='Long objective description',"
                  "actionImage='/icons/a.dds',targetImage='unused',progress='(1/5)',complete='incomplete',StartTime=24.75,timer=91.5,";
    static const char* targets[]{
        "{}", "{{Type='Research',Name='t1',Value='land_1'}}",
        "{{Type='Position',Value={1,9,3}}}", "{{Type='Position',BlueprintId='uef01',Value={42,8,6},TargetTag=7}}",
        "{{Type='Area',Value={9,8,7,6}},{Type='Timer',Time=23}}",
        "{{Type='Research',Name='t1',Value='land_1'},{Type='Research',Name='t2',Value='air_7'}}",
        "{{Type='Position'},{Type='Area'}}","{{Type='Other'}}"
    };
    s+="targets=";
    s+=targets[n%8];
    s+="} data.title=data.title..' "+std::to_string(n)+"' data.timer="+std::to_string(int(n%331)-123)+".75";
    s+=" data.loading=true local t={alpha=data} assert(SetObjectives(t)==t)";
    return s;
}
inline std::string Update(const char* field,const char* value) {
    return std::string("local t={{tag='alpha',title='ignored',updateField='")+field+
        "',updateData="+value+"}} assert(SetObjectivesUpdate(t)==t)";
}

template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Probe p(i);
        p.Run(Data(i));
        p.Dump();
        p.Run(Update("title","'Changed'"));
        p.Run(Update("progress","'Updated'"));
        if (i%8==1 || i%8==5)
            p.Run(Update("target",i&4?"{Type='Research',Value='air_7:x:y'}":"{Type='Research',Value='land_1:(3/5)'}"));
        else if (i%4==2) p.Run(Update("target","{Type='Position',BlueprintId='unit02',TargetTag=2,Value={1,2,5}}"));
        else if (i%4==3) p.Run(Update("target","{Type='Position',TargetTag=7}"));
        p.Run(Update("complete","'complete'"));
        p.Dump();
        if (i%5==0) {
            p.Run("local t={alpha={type='SECONDARY',progress='copy',title='duplicate'}} SetObjectives(t)");
            p.Run("for k=1,"+std::to_string((i*73u)%32u+1)+
                  " do SetObjectives({['key'..k]={type='bONus',title='Test '..k,StartTime=-k}}) end");
        }
        if (i%3==0) {
            p.Run("local t={} for k=1,"+std::to_string((i*17u)%15u+1)+
                  " do t[k]={Type='Position',TargetTag=((k*5)%13)-4,BlueprintId='tank'..k,Value={k,2,3}} end "
                  "SetObjectives({beta={targets=t,actionImage='/extra.dds'}}) t[1].Value[3]=17 t=nil collectgarbage()");
        }
        p.Run("SetObjectivesUpdate({{tag='alpha',updateField='description',updateData='new description'},"
              "{tag='alpha',updateField='actionImage',updateData='/more/icon.dds'},"
              "{tag='mixed',updateField='title',updateData='nomatch'},"
              "{tag='',updateField='complete',updateData='complete'},"
              "{tag='alpha',updateField='timer',updateData=33},"
              "{tag='alpha',updateField='unknown',updateData='unknown'}})");
        if (i%6==3) {
            p.Run("local t={} for k=1,8 do t[k]={Type='Timer',Time=300-k} end SetObjectives({clock={targets=t}})");
            p.Run("local t={} for k=1,8 do t[k]={Type='Position',Value={k,k,k},TargetTag=8-k} end "
                  "SetObjectives({map={targets=t}})");
        }
        p.Run(Update("complete",i%3?"'failed'":"'complete'"));
        if (i%4==2) {
            p.Run("SetObjectives({one={type='Primary',title='Collect'},two={type='Secondary',title='Defend'}})");
            p.Run("SetObjectivesUpdate({{tag='one',updateField='title',updateData='Collect all'},"
                  "{tag='two',updateField='description',updateData='Hold the line'}})");
        }
        if (i%4==1) p.Run(Update("target","{Type='Research',Value='land_2:missing'}"));
        if (i%4==0) p.Run(Update("target","{Type='Position',TargetTag=-2,Value={2,3,4}}"));
        p.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace objective