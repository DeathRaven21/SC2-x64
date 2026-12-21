#include "vformatobj_fixture.h"
#include "gpg/VertexFormat.h"
#include <type_traits>
using namespace gpg::gal;

static void Tables() {
    static_assert(count==VertexFormat::Count);
    for (U i=0; i<count; ++i) {
        decl[i]=VertexFormatD3D9::Declaration(i);
        elements[i]=VertexFormatD3D10::Elements(i);
        lengths[i]=VertexFormatD3D10::ElementCount(i);
    }
    for (U i=0; i<260; ++i) {
        U f=i>=256 ? ~U(i-256) : i;
        floats::Print(VertexFormatD3D9::ElementSize(f));
        floats::Print(VertexFormatD3D10::ElementSize(f));
    }
    std::putchar('\n');
}
template<class Format>
static void Dump(const Format& f,U refs=0) {
    const auto& strides=f.Strides();
    Print(refs,f.Type(),f.Native(),std::is_same_v<Format,VertexFormatD3D10>,strides.data(),U(strides.size()));
}
template<class Format,class T>
static void Direct(T* names,U next) {
    Format empty;
    Dump(empty);
    Format object(type,names+type);
    Dump(object);
    object.Reset(next,flags&16 ? nullptr : names+next);
    Dump(object);
    object.Release();
    Dump(object);
    object.Reset(type,nullptr);
    Dump(object);
}
static void Exercise(U next,U hold) {
    VertexFormatD3D9 raw(type,flags&128 ? handles9+type : nullptr);
    raw.Release();
    Check(!raw.Native());
    Direct<VertexFormatD3D9>(handles9,next);
    Direct<VertexFormatD3D10>(handles10,next);
    std::shared_ptr<VertexFormat> held;
    {
        VertexFormats9 cache;
        cache.Initialize(&dev9);
        held=cache.GetVertexFormat(hold);
        for (U i=0; i<count; ++i) {
            auto result=cache.GetVertexFormat(i);
            Check((result==held)==(i==hold));
            Check(!std::get_deleter<std::default_delete<VertexFormatD3D9>>(result));
            Dump(dynamic_cast<VertexFormatD3D9&>(*result),U(result.use_count()));
        }
    }
    Dump(dynamic_cast<VertexFormatD3D9&>(*held),U(held.use_count()));
    held.reset();
    auto first=GetVertexFormat10(&dev10,&effect,type);
    auto second=GetVertexFormat10(&dev10,&effect,type);
    Check(first!=second);
    Check(!std::get_deleter<std::default_delete<VertexFormatD3D10>>(first));
    Dump(dynamic_cast<VertexFormatD3D10&>(*first),U(first.use_count()));
    Dump(dynamic_cast<VertexFormatD3D10&>(*second),U(second.use_count()));
}
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 100); }
