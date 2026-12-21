#pragma once
#include "ref_fixture.h"

namespace luareflect {
using namespace reftest;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Ints {
    int count=0,resizes=0,data[12]{};
    void Resize(unsigned n) {
        Check(n<=12);
        count=int(n);
        ++resizes;
    }
};
struct Input {
    int count=-7;
    bool flag=true;
    Text label;
    struct Inner { int x=31; float y=2; } nested;
    Token token=Token(4);
    Ints values;
};
inline int Offset(void* obj,void* field) {
    return int(static_cast<char*>(field)-static_cast<char*>(obj));
}
inline const char* Prepare=R"lua(
function describe(v)
    local k=type(v)
    if k=='number' then return 'N'..v end
    if k=='boolean' then return 'B'..tostring(v) end
    if k=='string' then return 'S'..v end
    if k=='nil' then return '-' end
    assert(false)
end
function record()
    local t=output
    local s=describe(t.value)..':'..describe(t.title)..':'..describe(t.ptr)..':'
    for i=1,14 do
        s=s..describe(t.items[i])..';'
    end
    return s
end
local function bad() error('metamethod') end
function prepare()
    orig={items={},other=true}
    orig.child=orig.items
    for i=1,14 do orig.items[i]='stale' end
    setmetatable(orig,{__index=bad,__newindex=bad})
    setmetatable(orig.child,{__index=bad,__newindex=bad})
    output=orig
end
function check()
    assert(orig==output and output.child==output.items and output.other)
    setmetatable(output,nil)
    setmetatable(output.items,nil)
    result=record()
end
)lua";
inline void Print(bool ok,const Input& v) {
    std::printf(" %d[%d,%d,%s,%d,%g,%d,%d:",int(ok),v.count,int(v.flag),Data(v.label),
                v.nested.x,double(v.nested.y),int(v.token),v.values.resizes);
    for (int j=0;j<v.values.count;++j) std::printf("%d,",v.values.data[j]);
    std::puts("]");
}

template<class VM,class ArrayType>
static int Run(unsigned count) {
    Register();
    VM vm;
    vm.Run(Prepare);
    Shape record(0),inner(0);
    ArrayType array;
    Input sample;
    record.Add("count",types[2],Offset(&sample,&sample.count),0,"");
    record.Add("flag",types[9],Offset(&sample,&sample.flag),0,"");
    record.Add("label",types[11],Offset(&sample,&sample.label),0,"");
    record.Add("nested",&inner,Offset(&sample,&sample.nested),0,"");
    record.Add("token",types[12],Offset(&sample,&sample.token),0,"");
    record.Add("values",&array,Offset(&sample,&sample.values),0,"");
    inner.Add("x",types[2],Offset(&sample.nested,&sample.nested.x),0,"");
    inner.Add("y",types[10],Offset(&sample.nested,&sample.nested.y),0,"");
    for (unsigned i=0;i<count;++i) {
        Graph g(i);
        g.u=0x80000000u+i*6871;
        vm.Write(g.Root(),false);
        vm.Run("result=record()");
        auto text=vm.Result();
        vm.Run("prepare()");
        vm.Write(g.Root(),true);
        vm.Run("check()");
        Check(vm.Result()==text);
        std::printf("%u %s",i,text.c_str());

        Input v;
        v.values.count=int(i%6);
        auto n=std::to_string(i);
        std::string input;
        switch (i%11) {
            case 0: input="{count="+n+",flag=false,label='ok',nested={x='035',y=-1.25},"
                          "token={NEW_OBJECT_TOKEN=true,NULL_POINTER_TOKEN=1},values={1,2,3}}"; break;
            case 1: input="{count=false,flag='yes',label="+n+",nested={x=-14,unknown=true},"
                          "token={NEW_OBJECT_TOKEN=false},values={}}"; break;
            case 2: input="{count='abc',nested={y='2.0'},unknown=true,values={'1','bad','3'}}"; break;
            case 3: input="{missing=123,label='longer string for heap allocation',token='OBJECT_START',values={true,false}}"; break;
            case 4: input="{[true]='unused',flag=0,nested={x=4,missing=5},values={0,1,2,3,4,5}}"; break;
            case 5: input="{count='0xff',label=true,token={['1']=true,['4']=0}}"; break;
            case 6: input="{count=72,nested={x=5,y='fake'},values={7,{},4},token={[true]=false}}"; break;
            case 7: input="{token={UNKNOWN=true},values={1,2,3,4}}"; break;
            case 8: input="{token={[1]=true,[2]=true},label='xx\\000yy'}"; break;
            case 9: input="{nested={x=1,extra='ignored'},values={15},unknown=true}"; break;
            default: input=i&1 ? "nil" : "function() end"; break;
        }
        vm.Run("input="+input);
        Print(vm.Read({&v,&record},i&1),v);
    }
    return 0;
}
} // namespace luareflect
