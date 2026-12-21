#pragma once
#include "rule_items.h"
#include "entitybp.h"
#include "../src/moho/Disk.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/ResourceManager.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"

namespace bindtest {
struct VirtualFiles : CVirtualFileSystem {
    std::string Resolve(const char* name,DiskFileInfo* info) override {
        Check(!info);
        return name;
    }
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Entities final : ResourceFactory<SBatchTextureData> {
    Entities() : ResourceFactory(&ResourceManager::Get()) {
        entitytest::Register();
        DISK_SetFileSystem(std::make_unique<VirtualFiles>());
        ResourceManager::Get().Initialize();
    }
    ~Entities() override {
        ResourceManager::Get().Shutdown();
        DISK_SetFileSystem({});
        entitytest::Shutdown();
    }
    std::shared_ptr<SBatchTextureData> Load(const char* name) override {
        auto data=entitytest::host.Get(name,nullptr,mType);
        return std::static_pointer_cast<SBatchTextureData>(data);
    }
};
struct EntitiesSession : Items {
    using Items::Items;
    std::string Category(const EntityCategory& category) const {
        Check(!category.mHelper.mRules || category.mHelper.mRules==rules.get());
        const auto& values=category.mSet.mWords;
        auto result=bpdata::U32(category.mSet.mFirstWord)+bpdata::U32(unsigned(values.size()));
        for (auto word:values) result+=bpdata::U32(word);
        return result;
    }
    std::string Lookup(const char* name) const { return Category(rules->LookupCategory(name)); }
    std::string Build(const RUnitBlueprint& unit) const {
        return Category(unit.mEconomy.mBuildable)+Category(unit.mBuild.mExcludedBuildModifiers);
    }
    void Publish() { rules->FinishCategories(); }
};
} // namespace bindtest
