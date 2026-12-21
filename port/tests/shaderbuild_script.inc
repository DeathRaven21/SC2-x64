namespace shaderbuild {
// Split "float" across the source boundary to check byte-exact concatenation.
static const char constants[]=R"(
float4x4 ViewProj : register(c0);
float Time : register(c4);
#ifdef CHANGED
float4 TeamColor1 : register(c6);
#else
float4 TeamColor1 : register(c5);
#endif
flo)";
static const char source[]=R"(at4 WindDirection : register(c7);
sampler2D Height : register(s0);
sampler2D Diffuse : register(s3);
sampler2D Detail : register(s7);
#ifndef NO_VERTEX
float4 MainVS(float4 pos : POSITION) : POSITION {
#ifdef DEPTH
    pos.z += tex2Dlod(Height,pos).x;
#endif
    return mul(ViewProj,pos)+Time*TeamColor1+EXTRA;
}
#endif
#ifndef NO_PIXEL
float4 MainPS(float2 uv : TEXCOORD0) : COLOR {
    float4 c=tex2D(Diffuse,uv)*TeamColor1;
#ifdef ADDITIONAL
    c *= tex2D(Detail,uv);
#endif
    return c+WindDirection*Time;
}
#endif
)";
static const char presets[]=R"(Presets={
SamplerStates={Wrap={MinFilter="LINEAR",MagFilter="LINEAR",MaxMipLevel=2}},
RenderStates={Normal={AlphaBlendEnable=false},Alpha={AlphaBlendEnable=true}}
})";

static int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    slots[7]=Fn(Caps);
    slots[91]=Fn(Create<false>);
    slots[106]=Fn(Create<true>);
    shader[2]=Fn(Release);
    // check_shaderbuild.py supplies a private bundle with inspected table
    // bytecode and HLSL. No user startup files or search paths are mounted.
    archives=argc>1 && !std::strncmp(argv[1],"--archives=",11);
    if (archives) {
        Exercise(argv[1]+11);
        Expect(created==released && created==attempts);
        std::fprintf(stderr,"shaders=%u vertexSlots=%u pixelSlots=%u\n",created,vsSlots,psSlots);
        return 0;
    }
    U count=argc>1 ? U(std::atoi(argv[1])) : 64;
    std::string root="shaderbuild_"+std::to_string(GetCurrentProcessId()),dir=root+"/effects";
    Expect(!_mkdir(root.c_str()) && !_mkdir(dir.c_str()));
    auto write=[&](const char* file,const char* text) {
        Save((dir+file).c_str(),{text,text+std::strlen(text)});
    };
    write("/global_constants.hlsl",constants);
    write("/primary.hlsl",source);
    write("/state_presets.lua",presets);
    for (n=0;n<count;++n) {
        created=released=attempts=vsSlots=psSlots=0;
        Exercise(root.c_str());
        Expect(created==released);
        std::putchar('\n');
    }
    for (const char* file:{"/state_presets.lua","/primary.hlsl","/global_constants.hlsl"})
        Expect(!std::remove((dir+file).c_str()));
    Expect(!_rmdir(dir.c_str()) && !_rmdir(root.c_str()));
    return 0;
}
} // namespace shaderbuild
