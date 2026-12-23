#include <string>

static int RunCases(unsigned n) {
    for (unsigned i=0;i<n;++i) {
        std::string value=std::to_string(i*17+1);
        std::string script="local n="+value+"\n"
            "LOG('n=', n, true, false, nil)\n"
            "_ALERT('msg-', string.upper('a'), '-', math.floor(n/10))\n"
            "local t={'a','c'} table.insert(t,2,'b') LOG(table.concat(t,':'))\n"
            "local f=tostring tostring=function(x) return '['..f(x)..']' end\n"
            "LOG('x',n,'=',n+3) tostring=f\n"
            "test={item={word='v"+value+"'}}\n"
            "setmetatable(test.item,{__index={absent='fallback'}})";
        Test(script.c_str());
    }
    // The game can end Shift command mode twice. The second modeData
    // is false, so assigning isCancel exercises LuaPlus scalar writes.
    if (n) Test(R"lua(
        local function probe(v,peer)
            local initial=getmetatable(v)
            local nextCall=0
            local ok=pcall(function()
                v.isCancel=true
                v[2]=false
                if v.isCancel then nextCall=-1 else nextCall=nextCall+1 end
            end)
            local mt=getmetatable(peer)
            local invalid=pcall(function() v[nil]=9 end)
            local raw=pcall(rawset,v,'field',8)
            LOG(type(v),' ',ok,' ',v.isCancel,' ',nextCall,' ',mt and rawget(mt,'isCancel'),
                ' ',mt and rawget(mt,2),' ',invalid,' ',raw,' ',type(initial),' ',initial==mt,
                ' ',getmetatable(initial)==getmetatable(getmetatable({})))
        end
        probe(false,true)
        probe(nil,nil)
        probe(0,-1.5)
        probe('a','b')
        probe(function() end,function() end)
        probe(coroutine.create(function() end),coroutine.create(function() end))
        probe(newproxy(false),newproxy(false))
        local own=newproxy(true)
        probe(own,own)
        local sink,called={},0
        local t=setmetatable({held=false},{__index=sink,__newindex=function(_,k,v)
            called=called+1 sink[k]=v
        end})
        t.held,t.value=true,13
        local forwarded=setmetatable({},{__newindex=t})
        forwarded.other=false
        local bad=setmetatable({},{__newindex=false,__index=1})
        local rejected=pcall(function() bad.index=1 end)
        local read=pcall(function() return bad.index end)
        LOG('table ',called,' ',t.held,' ',t.value,' ',t.other,' ',rawget(forwarded,'other'),' ',rejected,' ',read)

        local a,b,c={},{},{}
        setmetatable(a,{__index=b,__newindex=b})
        setmetatable(b,{__index=c,__newindex=c})
        setmetatable(c,{__index=function(self) return self==a end,
            __newindex=function(self,k,v) LOG('set ',self==a,' ',k,' ',v) end})
        LOG('get ',a.missing,' ',b.missing)
        LOG('deferred ',pcall(function() a[nil]=12 end))
        local handler=newproxy(true)
        getmetatable(handler).__call=function(_,self,k,v)
            LOG('call ',self==a,' ',k,' ',v)
            return 17
        end
        setmetatable(c,{__index=handler,__newindex=handler})
        LOG('get ',a.foo)
        a.bar=8
        test={item={word='field assignment'}}
    )lua");
    return 0;
}
