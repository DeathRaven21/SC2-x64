#pragma once
#include "D3DDeviceHost.h"
#include "ShaderConstants.h"
#include "ShaderPresets.h"

namespace Moho {

// The program is the drawable instance. Programs with different render
// state names can share a compiled vertex/pixel pair.
class ShaderPrograms : public D3DShaderLibrary {
protected:
    using Stages=std::vector<uint32_t>;
    using Slots=std::map<std::string,Stages,ShaderNameLess>;
    struct Layout {
        Slots vertexSamplers,pixelSamplers;
        void Clear();                                                          // 0x463eb0
        void Update(const Layout&);                                            // 0x463550
    };
    struct Source {
        std::string path,technique;
        ShaderDefines defines;
        uint32_t flags=0;
        bool option=false;
        bool Matches(const std::string&,const std::string&,const ShaderDefines&) const;
    };
    struct Program : Source {
        bool useGlobals=false;
        int variant=-1;
        std::string state;
        const ShaderStates* render=nullptr;
        Layout layout;
    };
    struct Release {
        void operator()(IUnknown* p) const { p->Release(); }
    };
    template<class T> using Com=std::unique_ptr<T,Release>;
    struct Variant : Source {
        std::array<uint8_t,16> digest{};
        Com<ID3DXBuffer> vertexCode;
        Com<IDirect3DVertexShader9> vertex;
        Com<ID3DXBuffer> pixelCode;
        Com<IDirect3DPixelShader9> pixel;
        Layout layout;
    };
    struct GlobalDefine {
        std::string value;
        std::vector<std::string> techniques;
    };

    std::vector<Program> mPrograms;                                           // +0x38
    std::vector<Variant> mVariants;                                           // +0x48
    ShaderConstants mConstants;                                               // +0x58
    ShaderPresets mPresets;                                                   // +0x80
    std::map<std::string,GlobalDefine,ShaderNameLess> mGlobals;               // +0x98
    const ShaderStates* mOverride=nullptr;                                    // +0xa4

    virtual IDirect3DDevice9* Device() const { return ShaderConstants::Device(); }
    virtual ID3DXEffectStateManager* Manager() const;
    virtual bool Compile(Variant&,bool fromCache)=0;                          // 0x462d80
    virtual void Activate(Variant&)=0;                                        // 0x463460

    bool Resolve(Program&);                                                   // 0x462870
    const ShaderStates* RenderStates(const std::string&) const;
public:
    ~ShaderPrograms() override;                                               // 0x460510
    int GetProgram(const std::string& path,const std::string& technique,
                   const ShaderDefines&,const std::string& state,
                   unsigned flags,bool option,bool useGlobals) override;       // 0x460900
    ShaderBinding GetBinding(int,const std::string&,const std::string&) override; // 0x460f20
    void Recompile() override;                                                // 0x4611b0
    void SetProgram(int) override;                                            // 0x4612a0
    void SetSampler(uint32_t,const ShaderStates*) override;                   // 0x4613e0
    void SetMipLevels(uint32_t stage,uint32_t maxLevel,float bias);           // 0x461490
    void ApplyRenderStates(const ShaderStates&);                              // 0x461550
    void SetOverride(const ShaderStates* states) { mOverride=states; }
    bool AlphaBlend(int) const;                                               // 0x4615f0
    bool AlphaBlend(const std::string& state) const;                          // 0x461650
    bool AlphaTest(int) const;                                                // 0x4616a0
    bool AlphaTest(const ShaderDefines&,const std::string& state) const;      // 0x461740
    bool SetGlobalDefine(const std::string& key,const std::string& value,
                         const std::vector<std::string>& techniques);          // 0x461820
    bool RemoveGlobalDefine(const std::string& key) { return mGlobals.erase(key)!=0; }
    void ForcePointFilter(const std::string& name) { mPresets.ForcePointFilter(name); }
    void SetAnisotropicFiltering(unsigned level) override;                     // 0x461c20
    void SetViewProjection(const gpg::Matrix4& matrix) override {
        mConstants.SetViewProjection(Device(),matrix);
    }
    void SetTime(float time) override { mConstants.SetTime(Device(),time); }
    void SetTextureScroll(float u,float v) {
        mConstants.SetVector2(Device(),mConstants[ShaderSemantic::TextureScroll],u,v);
    }
    void SetLight(const gpg::Vector4& position,const gpg::Vector4& direction) {
        mConstants.SetVector(Device(),mConstants[ShaderSemantic::LightPosDist],position);
        mConstants.SetVectorArray(Device(),mConstants[ShaderSemantic::LightDirRamp],&direction,1);
    }
    ShaderConstants& Constants() { return mConstants; }
    const ShaderPresets& Presets() const { return mPresets; }
};
} // namespace Moho
