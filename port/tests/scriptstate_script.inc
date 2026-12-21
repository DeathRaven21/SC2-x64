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
    return 0;
}
