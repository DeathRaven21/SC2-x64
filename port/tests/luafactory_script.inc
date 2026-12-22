namespace factorytest {
static void Check(bool ok) { if (!ok) std::abort(); }
static unsigned made,released,sum;
static unsigned Construct() { return ++made*7919u; }
static void Destruct(unsigned* p) { ++released; sum+=*p; }
static const char verify[]=
    "local a,b,c,d=__factory_objects[1],__factory_objects[2],__factory_objects[3],__factory_objects[4] "
    "assert(a~=b and a.__index==a and b.__index==b and a.__gc==b.__gc) "
    "assert(c~=a and c~=b and d~=a and d~=b and d~=c) "
    "assert(c.__index==c and d.__index==d and c.__gc==a.__gc and d.__gc==a.__gc) "
    "local e=__factory_objects[5] assert(e~=d and e.__index==e and e.__gc==a.__gc) "
    "a.test='kept' b.test='projectile' c.test='prop' d.test='platoon' e.test='other' ";
static const char again[]=
    "local a,b,c,d=__factory_objects[1],__factory_objects[2],__factory_objects[3],__factory_objects[4] "
    "assert(a.test=='kept' and b.test=='projectile' and c.test=='prop' and d.test=='platoon' and __factory_objects[5].test=='other') ";
static unsigned Count(unsigned n) { return (n*13)%9+1; }
static void Emit(unsigned n) {
    Check(made==released);
    std::printf("%u %u %u %u\n",n,made,released,sum);
}
} // namespace factorytest
