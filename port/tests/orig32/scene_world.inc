// Included in Original. The original head routine owns the call sequence.
// Observe only the resource and draw boundaries used by a visible camera.
static inline U terrain[0x1540/4],grid[3],cameraMethods[22],camera;
static inline U output[12],refraction[1],target[3],effect[8],decals[64];
static U __thiscall TerrainData(U) { return P(terrain); }
static U __thiscall Current(U) { return P(&camera); }
static float __thiscall Distance(U) { return sample->Distance(); }
static float __thiscall Maximum(U,U,U) { return sample->Maximum(); }
static float __thiscall Eye(U) { return sample->Eye(); }
template<U I> static U __thiscall Parameters(U) { return P(sample->fog[I]); }
static float __thiscall Span(U) { return 7.f; }
template<U I> static bool __thiscall Flag(U) { return sample->Enabled(3+I); }
static U __thiscall Decals(U) { return P(decals); }
static void __stdcall ViewProjection(U p) { Check(p==viewport[0xce0/4]+0x9c);Step('v'); }
static void __stdcall SetTime(float f) { Step('T',Bits(f)); }
static void __stdcall Lights(U) { Step('l'); }
static U __cdecl Mesh() { return 53; }
static void __stdcall Models(U c,U axis,U kind,float) {
    Check(c==viewport[0xce0/4] && axis==c+0x534 && !kind);
    Step('M');
}
static bool __stdcall PrepareShadows(U self,U cam,float depth) {
    Check(self==P(viewport)+0xaf0 && cam==P(&camera) && depth==7);
    Step('S');
    return sample->Enabled(0);
}
static void __thiscall WaterPlane(U,U number,U flag,float* p,float* normal,U matrix) {
    Check(!number && !flag && normal[0]==0 && normal[1]==1 && normal[2]==0);
    Check(p[0]==0 && p[1]==sample->Plane() && p[2]==0);
    Step('W',matrix==P(viewport)+0xb58);
}
static void __stdcall Shadows(U clip) { Step('s',clip&255); }
static bool __stdcall Cull(U cam,const float* p,U layer,unsigned char* reflect) {
    Check(!layer && cam==viewport[0xce0/4]);
    for (U i=0;i<3;++i)
        Check(p[i]==(sample->environment[6][i]+sample->environment[6][i+3])*.5f);
    *reflect=sample->Enabled(1);
    Step('C');
    return sample->Enabled(2);
}
static void __stdcall Reflect(U self,U env) {
    Check(self==P(viewport) && env==P(&map));Step('R');
}
static void __stdcall Visibility(U player,U mask) {
    Check(player==P(session) && mask==P(viewport)+0xcd0+8*sample->head);
    Step('V');
}
static bool __stdcall Depth(U self,U env,U water,U fog,U dof) {
    Check(self==P(viewport) && env==P(&map));
    Step('D',(water&1)|((fog&1)<<1)|((dof&1)<<2));
    return sample->Enabled(6);
}
static void __stdcall RangesDraw(U player,U head,U cam,U first,U second) {
    Check(player==P(session) && head==sample->head && cam==P(&camera));
    Check(first==P(viewport)+0xcc0+8*head && second==first+16);
    viewport[0x1c8/4]=sample->Passes();
    Step('B');
}
static U __thiscall HeadOutput(U,U head) { Check(head==sample->head);return P(output); }
static bool __stdcall Project(U head,U z) {
    Check(head==sample->head && z==P(viewport)+0xca0+8*head);
    Step('J');
    return sample->Enabled(7);
}
static void __thiscall Bind(U,U out) { Check(out==P(output));Step('o'); }
static void __thiscall ClearScene(U,U color,U depth,U stencil,U rgba,float z,U mask) {
    Check(color && depth==stencil && rgba==sample->color && z==1 && !mask);
    Step('K',depth);
}
static void __stdcall TerrainZ(U,U,U,U,U,U,U,U,U,U,U,U,U) { Step('Z'); }
static void __fastcall Ground(U diffuse,U,U,U c,U layer,U shadow,U ranges) {
    U normal;asm volatile("":"=S"(normal));
    Check(c==viewport[0xce0/4] && !layer && shadow==P(viewport)+0xaf0);
    Check(bool(Word(diffuse))==bool(Word(normal)));
    Step('G',Word(ranges)+100*bool(Word(diffuse)));
}
static void __cdecl Sky() { Step('Y'); }
static void __stdcall Units(U water,U blended) { Step('U',(water&1)+2*blended); }
static void __stdcall Effects(U below) { Step('E',below); }
static void __stdcall Blend(U,U c,U layer) { Check(c==viewport[0xce0/4] && !layer);Step('A'); }
static void __cdecl Capture() { Step('X'); }
static U __thiscall GetTarget(U,U out) { Word(out)=57;Word(out+4)=0;return out; }
static void __fastcall Water(U reflection,U source,U,U c,U shadow,U depth,U ranges) {
    Check(c==viewport[0xce0/4] && shadow==P(viewport)+0xaf0);
    Check(Word(source)==57 && depth==P(viewport)+0xcb0+8*sample->head);
    Step('H',Word(ranges)+100*bool(Word(reflection)));
}
static void __cdecl Select(U owner,U c,U batch) {
    Check(owner==P(session) && c==viewport[0xce0/4] && batch==42);Step('I');
}
static void __cdecl Feedback() { Step('F'); }
static void __stdcall Looks(U,U,U) { Step('k'); }
static void __stdcall Post(U color,U depth,U fog,U,U,U,U,U,U,U,U,U,U,U,U,U,U,U,U,U dof) {
    Check(color==P(viewport)+0xc90+8*sample->head && depth==color+32);
    Step('P',(fog&1)+2*(dof&1));
}
static bool __thiscall Refraction(U) { Step('Q');return sample->Enabled(8); }
static void __cdecl Refract() { Step('N'); }
static void __thiscall Discard(U) { Step('L'); }
static void __thiscall Indicators(U,U batch,U tick,float part,float seconds) {
    Check(batch==42 && int(tick)==sample->Tick() && part==sample->Fraction() &&
          seconds==sample->Seconds());
    Step('i');
}
static void __cdecl Restore() { Step('x'); }
static void __stdcall Debug(U request,U batch,U c,U w,U h) {
    Check(batch==42 && c==viewport[0xce0/4] && w==U(sample->Width()) && h==U(sample->Height()));
    Step('j',request==P(viewport)+0x128?0:request);
}
static void __cdecl ClearDebug() { Step('y'); }

static void SetupScene() {
    Word(P(&map)+4)=P(terrain);
    terrain[0]=P(grid);
    camera=P(cameraMethods);
    cameraMethods[20]=Address(Distance);
    cameraMethods[21]=Address(Maximum);
    methods[0]=Address(Indicators);
    methods[4]=Address(Current);
    methods[9]=Address(Eye);
    rendererTable[54]=Address(WaterPlane);
    rendererTable[7]=Address(HeadOutput);
    rendererTable[40]=Address(Bind);
    rendererTable[42]=Address(ClearScene);
    mapTable[0x48/4]=Address(Span);
    mapTable[0x4c/4]=Address(Parameters<0>);
    mapTable[0x54/4]=Address(Parameters<1>);
    mapTable[0x7c/4]=Address(Field<10>);
    mapTable[0x80/4]=Address(Field<11>);
    mapTable[0x84/4]=Address(Field<12>);
    mapTable[0x88/4]=Address(Field<13>);
    mapTable[0x8c/4]=Address(Field<14>);
    mapTable[0x90/4]=Address(Field<15>);
    mapTable[0x94/4]=Address(Field<16>);
    mapTable[0x98/4]=Address(Field<17>);
    mapTable[0x9c/4]=Address(Field<18>);
    mapTable[0xa0/4]=Address(Field<19>);
    mapTable[0xa4/4]=Address(Field<20>);
    mapTable[0xa8/4]=Address(Field<21>);
    mapTable[0xac/4]=Address(Flag<0>);
    mapTable[0xb0/4]=Address(Flag<1>);
    mapTable[0xb4/4]=Address(Flag<2>);
    mapTable[0xe0/4]=Address(TerrainData);
    mapTable[0xe4/4]=Address(Decals);
    refraction[0]=P(target);
    target[2]=Address(GetTarget);
    for (U i=0;i<2;++i) {
        viewport[0xc90/4+i*2]=P(refraction);
        viewport[(0x3c0+0x34+i*0x398)/4]=56;
        viewport[0xca0/4+i*2]=60;
        viewport[0xcc0/4+i*2]=1;
        viewport[0xcd0/4+i*2]=2;
        decals[0xcc/4+i*2]=4;
        decals[0xdc/4+i*2]=5;
    }
    Word(0x18cd430)=P(effect);
    effect[6]=Address(Refraction);
    effect[7]=Address(Discard);
    Word(0x15a050c)=Bits(1);
    for (U m:{0x9cu,0xdcu,0x11cu}) for (U i=0;i<4;++i) snapshot[m/4+i*5]=Bits(1);
    snapshot[0xe4/4+8]=Bits(-8.f);
    SCENE_HOOK(0x457220,Debug);
    SCENE_HOOK(0x45fa00,ViewProjection);
    SCENE_HOOK(0x45f4c0,SetTime);
    SCENE_HOOK(0x9d4860,Lights);
    SCENE_HOOK(0x9e2b20,Mesh);
    SCENE_HOOK(0x9e1c40,Models);
    SCENE_HOOK(0xa0d150,PrepareShadows);
    SCENE_HOOK(0xa0f040,Shadows);
    SCENE_HOOK(0xa13560,Cull);
    SCENE_HOOK(0xa01050,Reflect);
    SCENE_HOOK(0xa1d430,Visibility);
    SCENE_HOOK(0xa008b0,Depth);
    SCENE_HOOK(0x9f1860,RangesDraw);
    SCENE_HOOK(0xa1a630,Project);
    SCENE_HOOK(0xa13970,TerrainZ);
    SCENE_HOOK(0xa137e0,Ground);
    SCENE_HOOK(0xa00d70,Sky);
    SCENE_HOOK(0xa00dd0,Units);
    SCENE_HOOK(0xa01800,Effects);
    SCENE_HOOK(0xa13860,Blend);
    SCENE_HOOK(0xa00f00,Capture);
    SCENE_HOOK(0xa138c0,Water);
    SCENE_HOOK(0xa07f90,Select);
    SCENE_HOOK(0xa59010,Feedback);
    SCENE_HOOK(0x9f9960,Looks);
    SCENE_HOOK(0x9fa0e0,Post);
    SCENE_HOOK(0xa01870,Refract);
    SCENE_HOOK(0xa00840,Restore);
    SCENE_HOOK(0x457e00,ClearDebug);
}
static void WorldCase(const Sample& t) {
    grid[1]=t.MapWidth()+1;
    grid[2]=t.MapHeight()+1;
    Byte(P(terrain)+0x1534)=t.Flag(10);
    terrain[0x1538/4]=Bits(t.Plane());
    world[0x100/4]=t.Enabled(11);
    std::memcpy(world+0x104/4,t.focus[0],28);
    std::memcpy(reinterpret_cast<void*>(0x18ca598),t.focus[1],28);
    session[0x4c4/4]=t.Enabled(12)?1:~0u;
    session[0x430/4]=t.Enabled(9)?1:0;
    session[0x438/4]=t.Enabled(10)?2:0;
    output[8]=t.Enabled(13)?60:61;
    Byte(0x15268b9)=t.Flag(9);
    Byte(0x15268bb)=t.Flag(14);
    Byte(0x18ca595)=t.Flag(15);
    Byte(0x18ca596)=t.Flag(16);
    Byte(0x15268b4)=t.Flag(17);
    Byte(0x18ca597)=t.Flag(18);
    Byte(0x15268b7)=t.Flag(19);
    Byte(0x15268ba)=t.Flag(20);
    Byte(0x1526873)=t.Flag(21);
    Word(0x18ca578)=t.color;
    Word(0x18c98b4)=t.Tick();
    Word(0x18c98b0)=Bits(t.Fraction());
    Word(0x18ca58c)=Bits(t.Seconds());
    snapshot[0x55c/4]=Bits(t.Width());
    snapshot[0x560/4]=Bits(t.Height());
    snapshot[0x11c/4+8]=Bits(.3f);
    snapshot[0x11c/4+9]=Bits(-.6f);
    snapshot[0x11c/4+10]=Bits(.75f);
    snapshot[0x11c/4+12]=Bits(t.Distance());
    snapshot[0x11c/4+13]=Bits(t.Maximum());
    snapshot[0x11c/4+14]=Bits(t.Eye());
}
