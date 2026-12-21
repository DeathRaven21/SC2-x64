#pragma once
#include "GraphicsDevice.h"

struct IDirect3DDevice9;
struct IDirect3DQuery9;

namespace gpg::gal {

class Query {
public:
    virtual ~Query() = default; // 0xbaaba0
    virtual void Begin() = 0;
    virtual void End() = 0;
    virtual bool GetData(void* data, uint32_t bytes, bool flush) = 0;
};

class QueryD3D9 final : public Query {
    friend std::shared_ptr<Query> CreateQuery9(IDirect3DDevice9*, const QueryContext&);
    QueryContext context_;
    IDirect3DQuery9* query_ = nullptr;
public:
    QueryD3D9() : context_{1,0} {} // 0xbaabc0
    // The driver transfers its reference. Keep a copy of the caller's options.
    QueryD3D9(const QueryContext& context, IDirect3DQuery9* q)
        : context_(context), query_(q) {} // 0xbaac00
    QueryD3D9(const QueryD3D9&) = delete;
    QueryD3D9& operator=(const QueryD3D9&) = delete;
    ~QueryD3D9() override;
    void Reset();
    void Begin() override;
    void End() override;
    bool GetData(void* data, uint32_t bytes, bool flush) override;
    IDirect3DQuery9* Handle() const { return query_; } // 0xbaad20
};

std::shared_ptr<Query> CreateQuery9(IDirect3DDevice9*, const QueryContext&);
inline std::shared_ptr<Query> CreateQuery10(const QueryContext&) { return {}; } // 0xbb1540

} // namespace gpg::gal
