#include "gpg/NamedRegistry.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static gpg::NamedRegistry registry;
static void Visit(void*,float);
static void Reset() { registry.Reset(); }
static void Add(void* item,const char* name) { registry.Add(item,name); }
static void Remove(void* item) { registry.Remove(item); }
static void RunVisit(float v) { registry.Visit(v,Visit); }
static void* At(unsigned i) { return registry.At(i); }
static const char* Name(unsigned i) { return registry.Name(i); }
static int Format(char* dst, unsigned n, const char* text, unsigned value) {
    return gpg::FormatBounded(dst,n,"%s-%u",text,value);
}
#include "registry_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? atoi(argv[1]) : 2000); }
