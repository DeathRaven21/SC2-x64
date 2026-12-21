#include "StatReflect.h"
#include "gpg/Archive.h"
#include "StatsRType.h"
#include "../gpg/FloatMath.h"
#include <cstring>
#include <new>

namespace Moho {

// Both enum type infos inherit the 0x41f430 base and expose themselves
// through slot 8 (0x41f190). Only the suffixes enter the name list.
struct EStatTypeTypeInfo final : gpg::REnumType {
    EStatTypeTypeInfo() { gpg::RTYPE_Register(&typeid(EStatType),this, ".?AW4EStatType@Moho@@"); } // 0x41bfa0
    const char* GetName() const override { return "EStatType"; } // 0x41c020
    const void* IsEnumType() const override { return this; }
    void Init() override { // 0x41c000, 0x41c060
        mSize = sizeof(EStatType);
        mPrefix = "STAT_TYPE_";
        AddEnum(StripPrefix("STAT_TYPE_NONE"),STAT_TYPE_NONE);
        AddEnum(StripPrefix("STAT_TYPE_FLOAT"),STAT_TYPE_FLOAT);
        AddEnum(StripPrefix("STAT_TYPE_INT"),STAT_TYPE_INT);
        AddEnum(StripPrefix("STAT_TYPE_STRING"),STAT_TYPE_STRING);
        Finish();
    }
};

struct EPulseModeTypeInfo final : gpg::REnumType {
    EPulseModeTypeInfo() { gpg::RTYPE_Register(&typeid(EPulseMode),this, ".?AW4EPulseMode@Moho@@"); } // 0x41c270
    const char* GetName() const override { return "EPulseMode"; } // 0x41c2f0
    const void* IsEnumType() const override { return this; }
    void Init() override { // 0x41c2d0, 0x41c330
        mSize = sizeof(EPulseMode);
        mPrefix = "STAT_PULSE_";
        AddEnum(StripPrefix("STAT_PULSE_NONE"),STAT_PULSE_NONE);
        AddEnum(StripPrefix("STAT_PULSE_TICK"),STAT_PULSE_TICK);
        AddEnum(StripPrefix("STAT_PULSE_FRAME"),STAT_PULSE_FRAME);
        Finish();
    }
};

template<class T> struct StatEnumSerializer final : gpg::SerSaveLoadHelper<T> {
    static_assert(sizeof(T)==sizeof(int));
    StatEnumSerializer() : gpg::SerSaveLoadHelper<T>(Load,Save) {} // Init 0x41d3b0, 0x41d410
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) { // 0x41daa0, 0x41db10
        int value = 0;
        a->ReadInt(&value);
        std::memcpy(p,&value,sizeof(value));
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) { // 0x41dac0, 0x41db30
        int value;
        std::memcpy(&value,p,sizeof(value));
        a->WriteInt(value);
    }
};

struct StatItemTypeInfo final : gpg::RType {
    StatItemTypeInfo() { gpg::RTYPE_Register(&typeid(StatItem),this, ".?AVStatItem@Moho@@"); } // 0x41c4e0
    const char* GetName() const override { return "StatItem"; } // 0x41c570
    void Init() override { // 0x41c540
        mSize = sizeof(StatItem);
        mFuncs[0] = reinterpret_cast<void*>(&New);
        mFuncs[3] = reinterpret_cast<void*>(&Construct);
        mFuncs[2] = reinterpret_cast<void*>(&Delete);
        mFuncs[5] = reinterpret_cast<void*>(&Destroy);
        Finish();
    }
    static gpg::RRef* New(gpg::RRef* out) { // 0x41de80
        *out = gpg::REF_MakeDynamic(new StatItem("Root"));
        return out;
    }
    static void Delete(void* p) { delete static_cast<StatItem*>(p); } // 0x41df10
    static gpg::RRef* Construct(gpg::RRef* out,void* place) { // 0x41df30, 0x41e2b0
        *out = gpg::REF_MakeDynamic(place ? new (place) StatItem("Root") : nullptr);
        return out;
    }
    static void Destroy(void* p) { static_cast<StatItem*>(p)->~StatItem(); } // 0x41dfa0
};

static void ReadChildren(gpg::ReadArchive* a,StatItem& parent) { // 0x41d170
    for (;;) {
        gpg::RRef owner;
        StatItem* child = ReadItem<StatItem>(a,&owner);
        if (!child) return;
        child->SetParent(&parent);
    }
}
static void WriteChildren(gpg::WriteArchive* a,StatItem& parent) { // 0x41d0f0
    for (auto* child = parent.FirstChild(); child;) {
        auto* next = child->NextSibling();
        gpg::RRef owner;
        WriteItem(a,child,&owner);
        child = next;
    }
    gpg::RRef owner;
    WriteItem<StatItem>(a,nullptr,&owner);
}

struct StatItemSerializer final : gpg::SerSaveLoadHelper<StatItem> {
    StatItemSerializer() : SerSaveLoadHelper(Load,Save) {} // Init 0x41d490

    // Access the raw bits through temporaries. The enum and numeric
    // fields are atomic in memory and plain signed words on disk.
    static void ReadFloat(gpg::ReadArchive* a,std::atomic<int>& field) {
        float value = 0;
        a->ReadFloat(&value);
        int bits;
        std::memcpy(&bits,&value,sizeof(bits));
        field.store(bits);
    }
    static float Float(int bits) {
        float value;
        std::memcpy(&value,&bits,sizeof(value));
        return gpg::LoadX87(value);
    }
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) { // 0x41d030, 0x41e920
        auto& item = *static_cast<StatItem*>(p);
        std::lock_guard<std::recursive_mutex> lock(item.mMutex);
        gpg::RRef owner;
        int type = item.mType.load();
        a->Read(gpg::RTYPE_Of<EStatType>(),&type,&owner);
        item.mType.store(type);
        switch (type) {
        case STAT_TYPE_FLOAT:
            ReadFloat(a,item.mValue);
            ReadFloat(a,item.mPrevValue);
            break;
        case STAT_TYPE_INT: {
            int value = 0;
            a->ReadInt(&value);
            item.mValue.store(value);
            a->ReadInt(&value);
            item.mPrevValue.store(value);
            break;
        }
        case STAT_TYPE_STRING:
            a->ReadString(&item.mString);
            a->ReadString(&item.mPrevString);
            break;
        }
        a->ReadString(&item.mName);
        int mode = item.mMode.load();
        owner = {};
        a->Read(gpg::RTYPE_Of<EPulseMode>(),&mode,&owner);
        item.mMode.store(mode);
        ReadChildren(a,item);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) { // 0x41d040, 0x41ea60
        auto& item = *static_cast<StatItem*>(p);
        std::lock_guard<std::recursive_mutex> lock(item.mMutex);
        gpg::RRef owner;
        int type = item.mType.load();
        a->Write(gpg::RTYPE_Of<EStatType>(),&type,&owner);
        switch (item.mType.load()) {
        case STAT_TYPE_FLOAT:
            a->WriteFloat(Float(item.mValue.load()));
            a->WriteFloat(Float(item.mPrevValue.load()));
            break;
        case STAT_TYPE_INT:
            a->WriteInt(item.mValue.load());
            a->WriteInt(item.mPrevValue.load());
            break;
        case STAT_TYPE_STRING:
            a->WriteString(item.mString);
            a->WriteString(item.mPrevString);
            break;
        }
        a->WriteString(item.mName);
        int mode = item.mMode.load();
        owner = {};
        a->Write(gpg::RTYPE_Of<EPulseMode>(),&mode,&owner);
        WriteChildren(a,item);
    }
};

void STATS_RegisterReflection() {
    static EStatTypeTypeInfo stat;
    static StatEnumSerializer<EStatType> statSerializer;
    static EPulseModeTypeInfo pulse;
    static StatEnumSerializer<EPulseMode> pulseSerializer;
    static StatItemTypeInfo item;
    static StatItemSerializer itemSerializer;
    static StatsRType<StatItem> tree(".?AV?$Stats@VStatItem@Moho@@@Moho@@");
}

} // namespace Moho
