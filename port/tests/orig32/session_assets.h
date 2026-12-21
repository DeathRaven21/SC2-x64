#pragma once
namespace simsession {
using bvser32::Word;
static U pending[5]{},record[12]{},device[15]{},sheet[14]{},interfacePtr=P(sheet);

struct Assets {
    U unit[0x464/4]{},mesh[0x70/4]{},raw[2][0x80/4]{},pack[0x70/4]{},entries[3][9]{};
    U lods[3][14]{},set[0x34/4]{},material[0x238/4]{};
    static inline Assets* current=nullptr;
    static U __thiscall Unit(U,const stats32::Text* id) {
        Require(!std::strcmp(id->c_str(),"sessionunit"));return P(current->unit);
    }
    static U __thiscall Mesh(U,const stats32::Text* id) {
        Require(!std::strcmp(id->c_str(),"model"));return P(current->mesh);
    }
    static U __thiscall Raw(U,const stats32::Text* id) {
        return !std::strcmp(id->c_str(),"run")?P(current->raw[0]):0;
    }
    static U __thiscall Pack(U,const stats32::Text* id) {
        return !std::strcmp(id->c_str(),"combo")?P(current->pack):0;
    }
    static void Assign(U p,const char* text) {
        Require(std::strlen(text)<16);
        stats32::Init(*reinterpret_cast<stats32::Text*>(p),text);
    }
    explicit Assets(Rules& rules) {
        current=this;
        rules.methods[0x3c/4]=P(reinterpret_cast<void*>(Unit));
        rules.methods[0x44/4]=P(reinterpret_cast<void*>(Mesh));
        rules.methods[0xa4/4]=P(reinterpret_cast<void*>(Raw));
        rules.methods[0xa8/4]=P(reinterpret_cast<void*>(Pack));
        unit[0x5c/4]=18;Assign(P(unit)+0x444,"model");
        mesh[0x64/4]=P(lods);mesh[0x68/4]=P(lods+3);
        Assign(P(lods[0]),"unit-mesh-full");Assign(P(lods[1]),"cheap");
        lods[0][0x2c/4]=P(set);lods[0][0x30/4]=P(set)+sizeof(set);
        set[0x24/4]=P(material);set[0x28/4]=P(material)+sizeof(material);
        for (U i=0;i<8;++i) {
            char key[]{char('a'+i),0};
            Assign(P(material)+4+0x38*i,key);
        }
        Assign(P(raw[0])+0x60,"run.sca");Assign(P(raw[1])+0x60,"turn.sca");
        pack[0x64/4]=P(entries);pack[0x68/4]=P(entries+3);
        entries[0][8]=P(raw[0]);entries[2][8]=P(raw[1]);
    }
    ~Assets() { current=nullptr; }
};
extern "C" __attribute__((used)) U __cdecl SessionRequest(U out,const char* path,U type) {
    Require(type>=1 && type<=4);
    Show(type);Name(path);
    pending[0]=P(record);pending[3]=0;
    Word(out)=P(pending);Word(out+4)=0;
    return out;
}
extern "C" __attribute__((used)) U __cdecl SessionGet(U out,const char* path,U watch,U type) {
    Require(!watch && type==1);
    Show(11);Name(path);
    Word(out)=!std::strcmp(path,"missing")?0:P(record);Word(out+4)=0;
    return out;
}
static __attribute__((naked)) void Request() {
    asm volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %esi\n\t"
                 "call _SessionRequest\n\taddl $12,%esp\n\tret");
}
static __attribute__((naked)) void Get() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _SessionGet\n\taddl $16,%esp\n\tret");
}
static U __thiscall Device(U self) {
    Require(self==0x18f9760);
    return P(&interfacePtr);
}
static U __thiscall Texture(U self,U out,const char* path) {
    Require(self==P(&interfacePtr));return SessionRequest(out,path,4);
}
static void __stdcall Wait(U ms) {
    Require(!pending[3] && ms==33);Show(ms);pending[3]=1;
}
inline void RegisterAssets() {
    Word(0x18f8668)=1;Word(0x18f8670)=2;Word(0x18f7980)=3;
    Word(0x1937314)|=1;Word(0x18f9760)=P(device);
    device[14]=P(reinterpret_cast<void*>(Device));
    sheet[13]=P(reinterpret_cast<void*>(Texture));
    HookJump(0x4d8710,reinterpret_cast<void*>(Request));
    HookJump(0x4d86c0,reinterpret_cast<void*>(Get));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Wait));
}
} // namespace simsession
