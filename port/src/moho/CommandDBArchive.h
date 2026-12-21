#pragma once
#include "BlueprintType.h"
#include "SimReflect.h"
#include "gpg/RPointerType.h"
#include <type_traits>

namespace Moho::detail {

// 0x7ec270 / 0x8bc950. Each map writes its owned commands in key order
// followed by a null pointer slot. There is no count or serialized map key.
template<class Database,class Command> struct CommandDBArchive {
    static gpg::WriteArchive& WriteOwned(gpg::WriteArchive& a,Command* value,gpg::RRef* owner) {
        auto ref=value ? gpg::REF_MakeDynamic(value) : gpg::RPointerType<Command>::MakeRef(nullptr);
        a.WritePointer(ref,gpg::kTrackOwned,owner);
        return a;
    }

    static gpg::ReadArchive& ReadOwned(gpg::ReadArchive& a,Command*& value,gpg::RRef* owner) {
        auto* info=a.ReadPointer(owner);
        value=nullptr;
        if (info->mObj) {
            auto ref=gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<Command>());
            info->mState=gpg::kTrackOwned;
            value=static_cast<Command*>(ref.mObj);
        }
        return a;
    }

    static void SaveConstruct(gpg::WriteArchive* a,void* p,int,gpg::RRef*,gpg::SerSaveConstructResult* out) {
        gpg::RRef owner{};
        WriteSim(*a,static_cast<Database*>(p)->mSim,&owner);                   // 0x7ebf50, 0x8bc630
        out->mState=gpg::kTrackUnowned;
    }

    static void LoadConstruct(gpg::ReadArchive* a,int,gpg::RRef*,gpg::SerConstructResult* out) {
        gpg::RRef owner{};
        Sim* sim;
        ReadSim(*a,sim,&owner);
        out->SetUnowned(gpg::REF_MakeDynamic(new Database(sim)),0);           // 0x7ec110, 0x8bc7f0
    }

    static void Delete(void* p) { delete static_cast<Database*>(p); }          // 0x7ed700, 0x8bda20

    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {
        for (const auto& entry:static_cast<Database*>(p)->mCommands) {
            gpg::RRef owner{};
            WriteOwned(*a,entry.second,&owner);
        }
        gpg::RRef owner{};
        WriteOwned(*a,nullptr,&owner);
    }

    // 0x7ec300 / 0x8bc9e0. Even commands issued with an explicit external
    // ID receive a fresh simulation ID when the database is restored.
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {
        auto& db=*static_cast<Database*>(p);
        for (;;) {
            gpg::RRef owner{};
            Command* command;
            ReadOwned(*a,command,&owner);
            if (!command) return;
            unsigned id=db.mIds.Allocate() | 0x80000000u;
            if constexpr (std::is_integral_v<decltype(command->mConstant.mId)>)
                command->mConstant.mId=int(id);
            else command->mConstant.mId.value=id;
            db.mCommands.emplace(id,command);
        }
    }

    static void Register(const char* name,const char* descriptor) {
        SIM_RegisterReflection();
        Command::RegisterReflection();
        static BlueprintType<Database> type(name,descriptor,nullptr);
        static gpg::SerSaveConstructHelper<Database> args(SaveConstruct);
        static gpg::SerConstructHelper<Database> create(LoadConstruct,Delete);
        static gpg::SerSaveLoadHelper<Database> fields(Load,Save);
    }
};
} // namespace Moho::detail
