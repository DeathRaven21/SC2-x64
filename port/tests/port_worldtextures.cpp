#include "WldTerrainTexture.h"
#include "D3DResources.h"
#include <map>
#include <iterator>
#include "worldtextures_fixture.h"

namespace worldtextures {
using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U n):id(n) {}
    ~Sheet() override { --live; }
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Native final : ID3DDeviceResources {
    CWldTerrainRes world;
    CWldTerrainRes::EnvironmentNames names;
    std::shared_ptr<ID3DTextureSheet> pin;
    static void Prepare() {
        CWldTerrainRes empty;
        Check(!empty.Environment("missing"));
        std::map<std::string,std::string> table;
        for (U i=0;i<31;++i) {
            auto [it,inserted]=table.try_emplace(Name(i%17),Path(i));
            Check(inserted==(i<17) && it->second==Path(i%17));
        }
        auto last=std::prev(table.end());
        auto after=table.erase(std::next(table.begin(),8),last);
        Check(after==last && table.size()==9);
        table.clear();
        Check(table.empty());
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && fallback);
        U id=Request(path);
        return id?std::make_shared<Sheet>(id):nullptr;
    }
    void Set(const std::string& key,const std::string& path) { world.SetEnvironment(*this,key,path); }
    void Remove(const std::string& key) { world.RemoveEnvironment(key); }
    void Get(const std::string& key,bool keep) {
        auto result=world.Environment(key);
        Result(result?static_cast<Sheet*>(result.get())->id:0,U(result.use_count()));
        if (keep) pin=std::move(result);
    }
    void Trace() {
        world.ListEnvironments(names);
        Result(U(names.size()),U(names.capacity()));
        for (auto& [key,value]:names) { Text(key);Text(value); }
    }
    void Clear() { world.ClearEnvironments(); }
    static void Limit() {
        detail::CheckEnvironmentCount(0x03fffffd);
        try { detail::CheckEnvironmentCount(0x03fffffe); Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"map/set<T> too long")); }
        try { SimVectorAppendCapacity<56>(0x4924924); Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace worldtextures
int main(int argc,char** argv) { return worldtextures::Run<worldtextures::Native>(argc,argv); }
