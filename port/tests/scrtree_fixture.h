#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace scrtree {
using U=std::uint32_t;
static void Check(bool ok) { if (!ok) std::abort(); }
static std::string Narrow(const wchar_t* text) {
    std::string s;
    for (;*text;++text) {
        if (*text<128) s+=char(*text);
        else s+="#"+std::to_string(int(*text));
    }
    return s;
}
struct Row {
    std::string label,type,value;
    U object=0;
    bool expanded=false;
    std::vector<U> children;
    explicit Row(std::string s) : label(std::move(s)) {}
};
static std::vector<Row> rows;
static void Create(int id,U style,const wchar_t* name) {
    std::printf("%d,%x,%s",id,style,Narrow(name).c_str());
    rows.emplace_back("");
}
static void Column(const wchar_t* name,int width,int alignment) {
    std::printf(" %s[%d,%d]",Narrow(name).c_str(),width,alignment);
}
static U Append(U parent,const wchar_t* name) {
    U id=U(rows.size());
    rows.at(parent).children.push_back(id);
    rows.emplace_back(Narrow(name));
    return id;
}
static void Set(U id,int column,const wchar_t* text) {
    Check(column==1 || column==2);
    auto& r=rows.at(id);
    (column==1?r.type:r.value)=Narrow(text);
}
static void Sort(U parent) {
    auto& ids=rows.at(parent).children;
    std::sort(ids.begin(),ids.end(),[](U a,U b) { return rows[a].label<rows[b].label; });
    std::printf(" sort(%s)",rows[parent].label.c_str());
}
static void Expand(U id,bool expand) {
    auto& r=rows.at(id);
    std::printf(" %c%s",expand?'+':'-',r.label.c_str());
    r.expanded=expand;
}
static void Clear(U root) {
    Check(root==1);
    rows.at(root).children.clear();
    rows.erase(rows.begin()+2,rows.end());
}
static U Find(U parent,const std::string& key) {
    for (auto id:rows.at(parent).children)
        if (rows[id].label==key) return id;
    std::abort();
}
static void Dump(U id) {
    const auto& row=rows.at(id);
    std::printf(" [%s:%s:%s",row.label.c_str(),row.type.c_str(),row.value.c_str());
    for (auto child:row.children) Dump(child);
    std::putchar(']');
}
static constexpr const char* keys[]={"absent","num","flag","str","fun","cfun","box","empty","co"};
static constexpr unsigned count=sizeof(keys)/sizeof(keys[0]);
static void Start();
static void Refresh(const std::string&);
static void Activate(U);
static void Finish();
static int Run(unsigned cycles) {
    Start();
    const char* numbers[]={"-0.25","123.456789","-0.000000012345","1.33e17","0","1234567","-983.125","1/0","-1/0","0/0","-0.0","123456.5","-222222.5","1e-36","0.0001","-999999.5"};
    for (U i=0;i<cycles;++i) {
        std::printf("\n%u",i);
        std::string source="absent=nil num="+std::string(numbers[i%(sizeof(numbers)/sizeof(numbers[0]))])+
            " flag="+(i%2?"false":"true")+" str='test"+std::to_string(i)+"' fun=function() end cfun=type "
            "co=coroutine.create(function() end) empty={} box={z='last',a=flag,[3]=num,[false]='key',[{}]='object',nested={x=str,y=nil}}";
        Refresh(source);
        Activate(0);
        Activate(1);
        Activate(Find(1,"str"));
        auto box=Find(1,"box");
        Activate(box);
        Activate(box);
        Activate(box);
        Activate(Find(box,"nested"));
        Activate(Find(1,"empty"));
        Dump(1);
    }
    Finish();
    std::putchar('\n');
    return 0;
}
} // namespace scrtree
