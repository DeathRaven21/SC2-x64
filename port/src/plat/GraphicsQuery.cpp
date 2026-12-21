#include "gpg/GraphicsQuery.h"
#include <windows.h>
#include <d3d9.h>

namespace gpg::gal {

// 0xb9c920. Even an unsupported query gets a wrapper with a null handle.
// Allocate the wrapper first so a failed allocation cannot leak the COM ref.
std::shared_ptr<Query> CreateQuery9(IDirect3DDevice9* device, const QueryContext& c) {
    auto result = std::make_shared<QueryD3D9>(c,nullptr);
    device->CreateQuery(D3DQUERYTYPE_OCCLUSION,&result->query_);
    return result;
}

QueryD3D9::~QueryD3D9() { Reset(); } // 0xbaabe0, 0xbaac20
void QueryD3D9::Reset() { // 0xbaac80
    if (query_) query_->Release();
    query_ = nullptr;
}
void QueryD3D9::Begin() { // 0xbaaca0
    if (query_) query_->Issue(D3DISSUE_BEGIN);
}
void QueryD3D9::End() { // 0xbaacc0
    if (query_) query_->Issue(D3DISSUE_END);
}
bool QueryD3D9::GetData(void* data, uint32_t bytes, bool flush) { // 0xbaace0
    return query_ && query_->GetData(data,bytes,flush ? D3DGETDATA_FLUSH : 0) == S_OK;
}

} // namespace gpg::gal
