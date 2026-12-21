#include "WeaponVector.h"

namespace Moho {
void WEAPON_RegisterPointerVector() {
    WEAPON_RegisterReflection();
    gpg::RPointerType<RWeaponBlueprint>::Get();                                // 0x59b620
    gpg::RTYPE_RegisterVector<RWeaponBlueprint*>(                              // 0x5a1b20
        ".?AV?$vector@PAVRWeaponBlueprint@Moho@@V?$allocator@PAVRWeaponBlueprint@Moho@@@std@@@std@@");
}

gpg::ReadArchive& ReadWeaponPointer(gpg::ReadArchive& in,RWeaponBlueprint*& weapon,gpg::RRef* owner) {
    auto* tracked=in.ReadPointer(owner);                                       // 0x5a54e0
    if (!tracked->mObj) weapon=nullptr;
    else {
        auto ref=gpg::REF_UpcastStatic({tracked->mObj,tracked->mType},gpg::RTYPE_Of<RWeaponBlueprint>());
        weapon=static_cast<RWeaponBlueprint*>(ref.mObj);
    }
    return in;
}

gpg::WriteArchive& WriteWeaponPointer(gpg::WriteArchive& out,RWeaponBlueprint* weapon,gpg::RRef* owner) {
    out.WritePointer(gpg::REF_MakeDynamic(weapon),gpg::kTrackUnowned,owner);     // 0x5a5540
    return out;
}
} // namespace Moho

namespace gpg {
template<> void RVectorType<Moho::RWeaponBlueprint*>::Load(ReadArchive* in,void* p,int,RRef*) {
    Vector data;                                                               // 0x59b3b0
    unsigned n=0;
    in->ReadUInt(&n);
    data.reserve(n);
    for (unsigned i=0;i<n;++i) {
        RRef owner{};
        Moho::RWeaponBlueprint* item=nullptr;
        Moho::ReadWeaponPointer(*in,item,&owner);
        data.push_back(item);
    }
    data.swap(*static_cast<Vector*>(p));
}

template<> void RVectorType<Moho::RWeaponBlueprint*>::Save(WriteArchive* out,void* p,int,RRef* owner) {
    auto& data=*static_cast<Vector*>(p);                                        // 0x59b500
    out->WriteUInt(static_cast<unsigned>(data.size()));
    for (auto* item:data) Moho::WriteWeaponPointer(*out,item,owner);
}
} // namespace gpg
