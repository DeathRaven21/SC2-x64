#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace scrwatch {
using U=std::uint32_t;
using Values=std::vector<std::string>;
static void Check(bool ok) { if (!ok) std::abort(); }
static std::string Resolve(const char* path) { return std::string("virtual/")+path; }
static void ShowFrame(const std::string& path,const std::string& name,int line) {
    std::printf(" [%s:%s:%d]",path.c_str(),name.c_str(),line);
}
static void Show(Values& values,bool globals,int delta) {
    if (globals) std::sort(values.begin(),values.end());
    std::printf(" %c%u+%d",globals?'g':'l',unsigned(values.size()),delta);
    for (auto& item:values) std::printf(" (%s)",item.c_str());
}
static bool Keep(const std::string& name,bool globals) {
    return !globals || name.compare(0,9,"TestWatch")==0;
}
static int calls;
static void Start();
static void Execute(const char*,const char*);
static void Finish();
static int Run(unsigned count) {
    Start();
    for (unsigned i=0;i<count;++i) {
        std::printf("%u",i);
        const auto identifier=std::to_string(i);
        std::string script=
            "TestWatchName='token"+identifier+"'\n"
            "TestWatchValue="+identifier+"\n"
            "TestWatchFlag="+(i%2?std::string("true"):std::string("false"))+"\n"
            "TestWatchTable={TestWatchName}\n";
        script+="local outerValue='shared"+identifier+"'\n"
                "local anotherValue=TestWatchFlag\n"
                "local function leaf(number, text)\n"
                "  local computed=number+1\n"
                "  local copy=outerValue\n"
                "  local truth=anotherValue\n"
                "  local empty=nil\n"
                "  Trace()\n"
                "  return computed\n"
                "end\n";
        std::string source=i%3?("@C:/test/path/script"+identifier+".lua"):"=generated";
        if (i%4) script+="leaf(TestWatchValue,TestWatchName)\n";
        else script+="local function relay(value)\n  local result=leaf(value,'abc')\n  return result\nend\nrelay(TestWatchValue)\n";
        Execute(script.c_str(),source.c_str());
        Check(calls==int(i+1));
        std::putchar('\n');
    }
    Finish();
    return 0;
}
} // namespace scrwatch
