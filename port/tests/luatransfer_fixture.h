#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace transfer {
static void Check(bool v) { if (!v) std::abort(); }
static void Bytes(const std::string& s) {
    std::printf("%u:",unsigned(s.size()));
    for (unsigned char b:s) std::printf("%02x",b);
    std::putchar(' ');
}
// A stream with no directly accessible read or write area exercises the
// virtual fallback, including ungetting a peeked byte.
struct Queue {
    std::string data;
    unsigned pos=0,reads=0,writes=0,ungets=0;
    unsigned Read(char* dst,unsigned n) {
        ++reads;
        if (n>data.size()-pos) n=unsigned(data.size()-pos);
        if (n) std::memcpy(dst,data.data()+pos,n);
        pos+=n;
        return n;
    }
    void Undo(int byte) {
        ++ungets;
        Check(pos && static_cast<unsigned char>(data[pos-1])==byte);
        --pos;
    }
    bool Write(const char* src,unsigned n) {
        ++writes;
        data.append(src,n);
        return true;
    }
    void Print() { std::printf("%u/%u/%u/%u ",pos,reads,writes,ungets); }
};
static int Index(unsigned i) { return i%2 ? -1-int((i/2)%6) : int((i/2)%6)+1; }
static const char* init=R"lua(
collectgarbage('stop')
function build(i)
    local k=i%24
    local n=(i-82)*0.0625
    if k==0 then v=nil
    elseif k==1 then v=false
    elseif k==2 then v=true
    elseif k==3 then v=n
    elseif k==4 then v='x\000y'..i
    elseif k==5 then v='0019'
    elseif k==6 then v=''
    elseif k==7 then v={}
    elseif k==8 then v={n,'s',true,false,{i,'tail'}}
    elseif k==9 then v={x=i,y=i*3,z=n}
    elseif k==10 then v={true,[5]=i,['3']=n,[-5]=false}
    elseif k==11 then v=string.rep('long',i%157+65)
    elseif k==12 then v=math.abs
    elseif k==13 then v=coroutine.create(function() end)
    elseif k==14 then v=function() return i end
    elseif k==15 then v={n,math.floor,'next'}
    elseif k==16 then local a={i}; v={a,a}
    elseif k==17 then v=setmetatable({i,n},{flag=true})
    elseif k==18 then v={}; for j=1,64 do v[j]=n+j end
    elseif k==19 then v={[false]=i,[true]=n}
    elseif k==20 then v={{x=string.rep('abc',121)},{[4]=i}}
    elseif k==21 then v={}; for j=1,10 do v={v} end
    elseif k==22 then v={['test\000z']=n,['A']=i}
    else v=nil end
end
)lua";
template<class VM>
static int Run(int argc,char** argv) {
    VM vm;
    vm.Run(init);
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])) : 1024;
    for (unsigned i=0;i<n;++i) {
        std::printf("[%u] ",i);
        vm.Run("build("+std::to_string(i)+")");
        vm.Test(i);
        std::puts("");
    }
    return 0;
}
} // namespace transfer
