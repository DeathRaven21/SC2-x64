namespace factorytest {
static void Check(bool ok) { if (!ok) std::abort(); }
static unsigned made,released,sum;
static unsigned Construct() { return ++made*7919u; }
static void Destruct(unsigned* p) { ++released; sum+=*p; }
static const char verify[]=
    "local a,b=__factory_objects[1],__factory_objects[2] "
    "assert(a~=b and a.__index==a and b.__index==b and a.__gc==b.__gc) "
    "a.test='kept' b.test='other' ";
static const char again[]=
    "local a,b=__factory_objects[1],__factory_objects[2] "
    "assert(a.test=='kept' and b.test=='other') ";
static unsigned Count(unsigned n) { return (n*13)%9+1; }
static void Emit(unsigned n) {
    Check(made==released);
    std::printf("%u %u %u %u\n",n,made,released,sum);
}
} // namespace factorytest
