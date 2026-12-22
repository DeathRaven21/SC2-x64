#include "mauitexture_fixture.h"
#include "../src/moho/MauiTexture.h"
#include "../src/moho/BatchTexture.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/SimVectorCount.h"

namespace mauitest {
using namespace Moho;
struct Batch : CD3DBatchTexture {
    U id;
    explicit Batch(U i):CD3DBatchTexture(mauitest::width[i],mauitest::height[i],0),id(i) {}
    void CopyTo(void*,U) const override { std::abort(); }
    std::uint8_t AlphaAt(U,U) const override { std::abort(); }
};
struct Sheet : ID3DTextureSheet {
    U id;
    explicit Sheet(U i):id(i) {}
    gpg::Vector3 GetSize() const override { return {X(id),Y(id),1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};

struct Native {
    MauiTextures values;
    MauiTexture sources[8];
    Native() {
        for (U i=0;i<8;++i) sources[i]={std::make_shared<Batch>(i),std::make_shared<Sheet>(i),bool(i&1)};
    }
    U Size() const { return U(values.size()); }
    void Add(U i) { AppendMauiTexture(values,sources[i]); }
    void Insert(U at,U i) { InsertMauiTexture(values,at,sources[i]); }
    void Copy(U at,U i) { InsertMauiTexture(values,at,values[i]); }
    void Erase(U first,U last) { EraseMauiTextures(values,first,last); }
    void Range(U at,U n) {
        MauiTextures source(sources,sources+n);
        InsertMauiTextures(values,at,source);
    }
    void Trace() {
        U h=0;
        for (const auto& item:values) {
            auto a=static_cast<Batch&>(*item.batch).id;
            auto b=static_cast<Sheet&>(*item.sheet).id;
            h=Hash(Hash(Hash(h,a|(b<<8)|(U(item.direct)<<16)),Bits(item.Width())),Bits(item.Height()));
        }
        for (auto& source:sources)
            h=Hash(Hash(h,U(source.batch.use_count())),U(source.sheet.use_count()));
        std::printf(" %u/%u/%08x",Size(),U(values.capacity()),h);
    }
    void Finish() { MauiTextures{}.swap(values); }
};
} // namespace mauitest

int main(int argc,char** argv) {
    using namespace Moho;
    try { SimVectorCount<20>(0xccccccd);std::abort(); }
    catch (const std::length_error& e) { mauitest::Check(std::string(e.what())=="vector<T> too long"); }
    return mauitest::Cases<mauitest::Native>(argc,argv);
}
