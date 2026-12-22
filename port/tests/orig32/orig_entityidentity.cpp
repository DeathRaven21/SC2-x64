#include "transfer_lua.h"
#include "../entityidentity_fixture.h"

namespace identity {
struct Catalog {
    U* vt;
    U methods[51]{},empty[10]{},parent=0,child=0;
    static U __thiscall Lookup(Catalog* self,const char*) { return P(self->empty); }
    static U __thiscall Find(Catalog* self,stats32::Text* id) {
        return !std::strcmp(id->c_str(),"parent")?self->parent:
               !std::strcmp(id->c_str(),"child")?self->child:0;
    }
    Catalog():vt(methods) {
        methods[14]=P(reinterpret_cast<void*>(Find));
        methods[50]=P(reinterpret_cast<void*>(Lookup));
    }
};
struct World : transferlua::Original {
    Catalog catalog;
    U prop[0x300/4]{},projectile[0x500/4]{};
    U blip[0x780/4]{},contact=P(blip),children[3]{},db[12]{},head=P(db)+24,carrier=0;
    explicit World(const Trial& q):transferlua::Original(q) {
        Check(!vm.Run(tables));
        for (U p:{P(prop),P(projectile)}) {
            Call(0x4fb060,{},{p});unit32::SetupEntity(p);
            Word(p)=p==P(prop)?0x137bf74:0x13747f4;
            scripttask32::Attach(vm,p,p==P(prop)?"prop":"projectile");
        }
        catalog.parent=P(bp[0]);catalog.child=P(bp[1]);
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&catalog);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x9cc)=P(db);Word(head)=Word(head+4)=head;
        Word(b+0x198)=q.Id(0);Word(t+0x198)=q.Id(1);Word(t+0x19c)=P(bp[1]);
        Call(0x4fb060,{},{contact});blip[0]=0x136715c;
        scripttask32::Attach(vm,contact,"blip");
        Word(contact+0x1a8)=P(&army);Word(contact+0x190)=0xaffeaffeu;
        Word(contact+0x194)=P(bp[1]);Word(contact+0x1a4)=s;
        auto position=[](U p,float x,float y,float z) {
            Word(p+0xa8)=Bits(x);Word(p+0xac)=Bits(y);Word(p+0xb0)=Bits(z);
        };
        position(b+8,4.f,-800.f,3.f);
        position(t+8,q.X(),700.f,q.Z());
        position(contact,1.f,900.f,-1.f);
        Call(0x630860,{contact+0x2cc,0,0,0,q.Missing()?0:t});
        U count=0;
        for (U i=0;i<3;++i) {
            U u=guards[i].Obj();
            Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
            scripttask32::Attach(vm,u+8,names[i]);
            Word(u+0x1b0)=i==1?dest:P(&army);
            Word(u+0x198)=q.Id(i+2);
            if (q.Cargo(i)) children[count++]=u+8;
        }
        Word(b+0x1e8)=P(children);Word(b+0x1ec)=P(children+count);Word(b+0x1f0)=P(children+3);
        Word(b+0x864)=carrier=Call(0x6a7240,{},{b});
        if (q.Ownerless()) Word(b+0x1b0)=0;
    }
    ~World() {
        Word(b+0x1b0)=P(&army);
        Call(0x6a6cd0,{0,carrier},{1});
        Check(Word(head)==head && Word(head+4)==head);
        for (auto& u:guards) Call(0x4fb400,{},{u.Entity()});
        Call(0x630860,{contact+0x2cc});
        Call(0x4fb400,{},{contact});
        for (U p:{P(prop),P(projectile)}) Call(0x4fb400,{},{p});
        Word(0x18ca52c)=0;
    }
    void Run(const Trial& q) {
        Category("selection",q.Mask());
        // LuaPlus gives each game thread its own state wrapper. A plain
        // coroutine.create in the offline base library leaves it unset.
        U thread=Call(0xefe00e,{},{32});
        Call(0x500960,{0,P(vm.wrapper)},{thread});
        Check(!script32::Load(Word(thread+28),"checkIdentity()","@identity-thread"));
        blueprint32::Set(vm.Get(),reinterpret_cast<U*>(thread),"identityThread");
        blueprint32::Run(vm,identity::script);
        Check(!Call(0x41f670,{},{Word(thread+28)}) && !vm.Top());
        Call(0x4fefb0,{P(&thread)});
    }
};
} // namespace identity
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    transferlua::Register();
    Call(0x107d6f0);Call(0x1079620);Call(0xb661b0);
    int rc=identity::Run<identity::World>(argc,argv);
    weaponvm::Finish();
    return rc;
}
