#include "orig32.h"
#include "../graphics_fixture.h"

struct Object {
    uint32_t vf = 0, words[8]{};
    void Check(unsigned vt, unsigned n, unsigned countFn = 0) {
        if (vf != vt) std::abort();
        for (unsigned i=0; i<n; ++i) floats::Print(words[i]);
        if (countFn) floats::Print(Call(countFn,{P(this)}));
        std::puts("");
    }
    void Drop(unsigned fn) {
        uint32_t vt = vf;
        vf = 0;
        Call(fn,{0,P(this)});
        if (vt != vf) std::abort();
    }
};
struct Buffer {
    const char* ptr;
    uint32_t* control;
    const char* begin;
    const char* end;
    unsigned Owners() const { return control ? control[1] : 0; }
};
struct Texture {
    uint32_t vf, source, proxy;
    union { char buf[16]; char* ptr; };
    uint32_t length, capacity;
    Buffer data;
    unsigned options[8];
    void Dump() const {
        if (vf != 0x13a6cf0) std::abort();
        floats::Print(source);
        for (auto v : options) floats::Print(v);
        std::puts("");
        StringData(capacity<16 ? buf : ptr, data.begin, data.end, data.Owners());
    }
};
static_assert(sizeof(Texture) == 0x54);
static void Defaults() {
    Object cube, draw, indexed, depth, index, vertex, target, cursor;
    Texture texture{};
    Call(0xb95810,{P(&cube)});
    cube.Check(0x13a6ca4,2);
    Call(0xb97b80,{P(&draw)});
    draw.Check(0x13a6cbc,3,0xb97bf0);
    Call(0xb97c00,{P(&indexed)});
    indexed.Check(0x13a6cc4,6,0xb97cb0);
    Call(0xb959c0,{P(&depth)});
    depth.Check(0x13a6cb4,8);
    Call(0xb99260,{P(&index)});
    index.Check(0x13a6ce8,4);
    Call(0xb9a000,{P(&vertex)});
    vertex.Check(0x13a6cf8,5);
    Call(0xb99ae0,{P(&target)});
    target.Check(0x1340200,7);
    Call(0xb99cf0,{P(&texture)});
    texture.Dump();
    Call(0xb95890,{P(&cursor)});
    cursor.Check(0x13a6cac,3);
    for (Object* o : {&cube,&draw,&indexed,&depth,&index,&vertex,&cursor})
        Call(*reinterpret_cast<uint32_t*>(o->vf),{0,P(o)},{0});
    target.Drop(0xb99b60);
    Call(0xb99cb0,{0,P(&texture)},{0});
}
static void Draws(const Parameters& p) {
    Object draw, indexed, full, index, vertex;
    Call(0xb97bc0,{P(&draw),p.topology},{p.count,p.x});
    draw.Check(0x13a6cbc,3,0xb97bf0);
    Call(0xb97c40,{P(&indexed),p.topology},{p.y,p.count,p.x,unsigned(p.base)});
    indexed.Check(0x13a6cc4,6,0xb97cb0);
    Call(0xb97c70,{P(&full),p.topology},{p.z,p.y,p.count,p.x,unsigned(p.base)});
    full.Check(0x13a6cc4,6,0xb97cb0);
    Call(0xb992a0,{P(&index),0,p.count});
    index.Check(0x13a6ce8,4);
    Call(0xb9a040,{P(&vertex),p.topology},{p.count,p.x,p.y});
    vertex.Check(0x13a6cf8,5);
    vertex.Drop(0xb9a070);
    index.Drop(0xb992c0);
    full.Drop(0xb97ca0);
    indexed.Drop(0xb97ca0);
    draw.Drop(0xb97be0);
}
static void Targets(const Parameters& p) {
    Object cube, depth, alt, target, surface, result;
    Texture texture{};
    Call(0xb95840,{P(&cube),p.x},{p.format});
    cube.Check(0x13a6ca4,2);
    Call(0xb95a10,{P(&depth),p.x},{p.y,p.format});
    depth.Check(0x13a6cb4,8);
    Call(0xb95a40,{P(&alt),p.x},{p.y});
    alt.Check(0x13a6cb4,8);
    Call(0xb99b00,{P(&target),p.x},{p.y,p.format});
    target.Check(0x1340200,7);
    Call(0xb99b30,{P(&surface),p.x},{p.y,p.format,p.z});
    surface.Check(0x1340200,7);
    Call(0xb99b70,{P(&texture),0,P(&surface)});
    texture.Dump();
    texture.options[2] = p.format;
    Call(0xb99ef0,{P(&result),P(&texture)});
    result.Check(0x1340200,7);
    Call(0xb99e50,{0,P(&texture)});
    result.Drop(0xb99b60);
    surface.Drop(0xb99b60);
    target.Drop(0xb99b60);
    alt.Drop(0xb95a70);
    depth.Drop(0xb95a70);
    cube.Drop(0xb95860);
}
static void Shared(const Parameters& p, const char* name, const char* bytes, unsigned length, int change) {
    Texture file{}, t{}, copy{};
    Call(0xb99d30,{0,0,0,0,P(&file)},{P(name)});
    file.Dump();
    Call(0xb99e50,{0,P(&file)});
    Buffer data{};
    Call(0xb5abb0,{0,length},{P(&data),P(bytes)});
    if (length) { ++data.begin; --data.end; }
    Object cursor;
    unsigned point[]{p.x,p.y};
    if (data.control) ++data.control[1]; // caller passes a shared pointer by value
    Call(0xb95910,{P(point),0,0,0,P(&cursor)},{P(data.ptr),P(data.control)});
    if (cursor.words[2] != P(data.ptr) || cursor.words[3] != P(data.control)) std::abort();
    Words({cursor.words[0],cursor.words[1],bool(cursor.words[2]),data.Owners()});
    cursor.Drop(0xb95980);
    Call(0xb99db0,{0,0,0,0,P(&t),P(&data)},{P(name),p.format,p.x,p.y});
    t.Dump();
    t.options[0] = p.x; t.options[4] = p.y; t.options[3] = p.count; t.options[7] = p.z;
    Call(0xb99c20,{0,0,0,0,P(&copy),P(&t)});
    if (copy.data.ptr != data.ptr) std::abort();
    copy.Dump();
    if (!change) copy.source ^= 1;
    else if (change < 9) copy.options[change-1] ^= 1;
    if (change == 9) (copy.capacity<16 ? copy.buf : copy.ptr)[0] ^= 1;
    if (change == 10) {
        Call(0xb5b170,{P(&copy.data)});
        copy.data = {};
    }
    Words({Call(0xb99f80,{P(&t),P(&copy)}) & 255, Call(0xb99f80,{P(&copy),P(&t)}) & 255});
    Call(0xb99e50,{0,P(&copy)});
    Call(0xb99cb0,{0,P(&t)},{0});
    Words({data.Owners()});
    Call(0xb5b170,{P(&data)});
}
#include "../graphics_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 6000);
}
