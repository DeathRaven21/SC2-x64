#include "D3DShaderLibrary.h"
#include "Disk.h"
#include <cstring>

namespace Moho {

bool CD3DShaderLibrary::Compile(Variant& v,bool /*fromCache*/) {
    auto* device=Device();
    auto* files=DISK_GetFileSystem();
    if (!device || !files) return false;

    std::vector<D3DXMACRO> macros;
    macros.reserve(v.defines.size()+1);
    for (const auto& [name,value]:v.defines)
        macros.push_back({name.c_str(),value.c_str()});
    macros.push_back({nullptr,nullptr});

    auto shared=DISK_CopyFile(mGlobalFile.c_str());
    auto source=DISK_CopyFile(files->Resolve(v.path.c_str()).c_str());
    v.digest=Hash(source);
    // The two files are contiguous, with no line break or NUL inserted.
    if (shared.Size()+source.Size()>UINT32_MAX) return false;
    auto size=unsigned(shared.Size()+source.Size());
    auto input=gpg::AllocMemBuffer(size);
    if (shared.Size()) std::memcpy(input.mBegin,shared.mBegin,shared.Size());
    if (source.Size()) std::memcpy(input.mBegin+shared.Size(),source.mBegin,source.Size());

    auto compile=[&](bool pixel,Com<ID3DXBuffer>& output) {
        auto entry=v.technique+(pixel ? "PS" : "VS");
        auto* profile=pixel ? D3DXGetPixelShaderProfile(device) : D3DXGetVertexShaderProfile(device);
        if (!profile || !size) return false;
        ID3DXBuffer *code=nullptr,*errors=nullptr;
        ID3DXConstantTable* table=nullptr;
        HRESULT result=D3DXCompileShader(input.mBegin,size,macros.data(),nullptr,
            entry.c_str(),profile,D3DXSHADER_OPTIMIZATION_LEVEL3,&code,&errors,&table);
        output.reset(code);
        Com<ID3DXBuffer> diagnostics(errors);
        Com<ID3DXConstantTable> constants(table);
        return result==D3D_OK && code && Collect(v,table,pixel);
    };
    // Attempt both stages. Newly discovered constants survive a failed pair.
    bool vertex=compile(false,v.vertexCode);
    bool pixel=compile(true,v.pixelCode);
    if (!vertex || !pixel) {
        v.vertex.reset();
        v.vertexCode.reset();
        v.pixel.reset();
        v.pixelCode.reset();
        v.layout={};
        return false;
    }
    CreateStage(device,v,false,false);
    CreateStage(device,v,true,false);
    // Resolve appends only on success. ReadCache always retains the record.
    return true;
}

void CD3DShaderLibrary::CreateStage(IDirect3DDevice9* device,Variant& v,bool pixel,bool readTable) {
    auto* buffer=pixel ? v.pixelCode.get() : v.vertexCode.get();
    if (!buffer) return;
    auto* bytes=static_cast<const DWORD*>(buffer->GetBufferPointer());
    if (pixel) {
        IDirect3DPixelShader9* shader=nullptr;
        device->CreatePixelShader(bytes,&shader);
        v.pixel.reset(shader);
    } else {
        IDirect3DVertexShader9* shader=nullptr;
        device->CreateVertexShader(bytes,&shader);
        v.vertex.reset(shader);
    }
    if (readTable) {
        ID3DXConstantTable* raw=nullptr;
        D3DXGetShaderConstantTable(bytes,&raw);
        Com<ID3DXConstantTable> table(raw);
        if (raw) Collect(v,raw,pixel);
    }
}

void CD3DShaderLibrary::Activate(Variant& v) {
    if (auto* device=Device()) {
        CreateStage(device,v,false,true);
        CreateStage(device,v,true,true);
    }
}

bool CD3DShaderLibrary::Collect(Variant& v,ID3DXConstantTable* table,bool pixel) {
    D3DXCONSTANTTABLE_DESC desc{};
    if (!table || FAILED(table->GetDesc(&desc))) return false;
    auto& samplers=pixel ? v.layout.pixelSamplers : v.layout.vertexSamplers;
    auto& names=pixel ? mConstants.pixel : mConstants.vertex;
    bool ok=true;
    for (UINT i=0;i<desc.Constants;++i) {
        auto handle=table->GetConstant(nullptr,i);
        D3DXCONSTANT_DESC values[4]{};
        UINT count=4;
        if (FAILED(table->GetConstantDesc(handle,values,&count)) || count>4) {
            ok=false;
            continue;
        }
        for (UINT j=0;j<count;++j) {
            auto& d=values[j];
            if (d.Type==D3DXPT_PIXELSHADER || d.Type==D3DXPT_VERTEXSHADER ||
                d.Type==D3DXPT_PIXELFRAGMENT || d.Type==D3DXPT_VERTEXFRAGMENT) continue;
            if (d.Class==D3DXPC_OBJECT && d.Type!=D3DXPT_STRING) {
                samplers[d.Name].push_back(d.RegisterIndex);
                continue;
            }

            auto found=names.find(d.Name);
            ShaderConstant* entry;
            if (found!=names.end()) {
                entry=found->second;
                const auto& old=entry->desc;
                if (d.RegisterSet!=old.RegisterSet || d.RegisterIndex!=old.RegisterIndex ||
                    d.Class!=old.Class || d.Type!=old.Type || d.Bytes!=old.Bytes) {
                    ok=false;
                    continue;
                }
                if (d.RegisterCount<=old.RegisterCount && entry->table) continue;
                if (entry->table) entry->table->Release();
            } else {
                auto next=std::make_unique<ShaderConstant>();
                entry=next.get();
                entry->index=int(mConstants.entries.size());
                mConstants.entries.push_back(std::move(next));
            }
            entry->desc=d;
            entry->table=table;
            entry->handle=handle;
            table->AddRef();
            if (found==names.end()) {
                names.emplace(d.Name,entry);
                mConstants.Bind(d.Name);
            }
        }
    }
    return ok;
}

} // namespace Moho
