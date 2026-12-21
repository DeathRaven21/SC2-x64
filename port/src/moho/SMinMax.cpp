#include "SMinMax.h"
#include "gpg/RType.h"
#include <cstddef>
#include <type_traits>

namespace Moho {
namespace {

// 0x410ae0 (float), 0x410b40 (unsigned). ESI holds the type and the
// stack holds the field name and offset. Finish sorts by the names.
template<class T> gpg::RField* AddField(gpg::RType& type, const char* name, int offset) {
    type.mFields.push_back({name, gpg::RTYPE_Of<T>(), offset, 0, nullptr});
    return &type.mFields.back();
}

template<class T> struct MinMaxTypeInfo final : gpg::RType {
    const char* name;

    explicit MinMaxTypeInfo(const char* n) : name(n) { // 0x410810, 0x410970
        gpg::RTYPE_Register(&typeid(SMinMax<T>), this,
            std::is_same_v<T,float> ? ".?AU?$SMinMax@M@Moho@@" : ".?AU?$SMinMax@I@Moho@@");
    }
    const char* GetName() const override { return name; } // 0x4108a0, 0x410a00
    void Init() override { // 0x410870, 0x4109d0
        mSize = sizeof(SMinMax<T>);
        AddField<T>(*this, "Min", offsetof(SMinMax<T>, mMin));
        AddField<T>(*this, "Max", offsetof(SMinMax<T>, mMax));
        Finish();
    }
};

} // namespace

void MINMAX_RegisterReflection() {
    static MinMaxTypeInfo<float> floats("SMinMax<float>");
    static MinMaxTypeInfo<unsigned> uints("SMinMax<uint32>");
}

} // namespace Moho
