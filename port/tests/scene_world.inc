// Included in the native head fixture. Record resource and draw boundaries.
void ViewProjection(const gpg::Matrix4&) { Step('v'); }
void SetTime(float f) { Step('T',Bits(f)); }
float EyeRange() const { return sample->Eye(); }
post::Focus Focus() const {
    auto* p=sample->focus[0];
    return {p[0],p[1],p[2],p[3],p[4],p[5],p[6],sample->Enabled(11)};
}
void DepthOfField(float a,float b) {
    float v[]{a,b};scenehead::Set(U(ShaderSemantic::DepthOfFieldValues),v,2);
}
void Sharpen(gpg::Vector4 v) { Set(ShaderSemantic::SharpenValues,v); }
void Mask(U a,U b) { Step('m',a+b*256); }
void Lights(const Camera&) { Step('l'); }
void Models(const Camera&) { Step('M'); }
bool PrepareShadows(gpg::Vector3,float span) {
    Check(span==7);Step('S');return sample->Enabled(0);
}
void WaterPlane(float z,bool shadow) { Check(z==sample->Plane());Step('W',shadow); }
void Shadows(bool clip) { Step('s',clip); }
bool Cull(const Camera&,gpg::Vector3 center,bool& reflect) {
    for (U i=0;i<3;++i) Check(center[i]==(sample->environment[6][i]+sample->environment[6][i+3])*.5f);
    reflect=sample->Enabled(1);
    Step('C');
    return sample->Enabled(2);
}
void Reflect(const Camera&) { Step('R'); }
bool Session() const { return sample->Session(); }
int LocalArmy() const { return sample->Enabled(12)?1:-1; }
void Visibility() { Step('V'); }
bool Depth(const Camera&,bool water,bool fog,bool depth) {
    Step('D',U(water)+2*U(fog)+4*U(depth));return sample->Enabled(6);
}
float Distance() const { return sample->Distance(); }
float MaxDistance() const { return sample->Maximum(); }
void Ranges() { Step('B'); }
bool IsHeadDepth(U) const { return sample->Enabled(13); }
bool Decals(const Camera&,U) { Step('J');return sample->Enabled(7); }
void Output(U) { Step('o'); }
void ClearScene(bool depth,U rgba) { Check(rgba==sample->color);Step('K',depth); }
void TerrainZ(const Camera&) { Step('Z'); }
U Target(bool ranges) const {
    auto n=sample->Passes();
    return (ranges && n)?1+(n-1)%2:0;
}
void Terrain(const Camera&,bool decals,bool ranges) { Step('G',Target(ranges)+100*decals); }
void Sky(const SceneView&) { Step('Y'); }
void Units(const SceneView&,bool water,bool blended) { Step('U',U(water)+2*U(blended)); }
void Effects(const Camera&,bool below) { Step('E',below); }
void BlendedTerrain(const Camera&) { Step('A'); }
void Capture() { Step('X'); }
void WaterSurface(const Camera&,bool reflect,bool ranges) { Step('H',Target(ranges)+100*reflect); }
void Selection(const Camera&) { Step('I'); }
void Feedback() { Step('F'); }
void Postprocess(bool fog,bool dof) { Step('k');Step('P',U(fog)+2*U(dof)); }
bool HasRefraction() { Step('Q');return sample->Enabled(8); }
void Refract(const Camera&) { Step('N'); }
void DiscardRefraction() { Step('L'); }
void Indicators(int tick,float part,float seconds) {
    Check(tick==sample->Tick() && part==sample->Fraction() && seconds==sample->Seconds());
    Step('i');
}
void Restore(const SceneView&) { Step('x'); }
void CurrentDebug(const SceneView&) { if (sample->Enabled(9)) Step('j',1); }
void PendingDebug(const SceneView&) { if (sample->Enabled(10)) Step('j',2); }
void LocalDebug(const SceneView& view) {
    Check(view.region.width==U(sample->Width()) && view.region.height==U(sample->Height()));
    Step('j',0);
}
void ClearDebug() { Step('y'); }
void WorldCase(const Sample& t) {
    using S=SceneRenderSettings;
    S::water=t.Flag(9);
    S::fogOfWar=t.Flag(14);
    S::fogOverride=t.Flag(15);
    S::fogEnabled=t.Flag(16);
    S::depthOfField=t.Flag(17);
    S::depthOfFieldOverride=t.Flag(18);
    S::terrain=t.Flag(19);
    S::skyDome=t.Flag(20);
    S::fx=t.Flag(21);
    S::clearColor=t.color;
    std::memcpy(S::depthValues,t.focus[1],28);
    SceneFrameTime::tick=t.Tick();
    SceneFrameTime::fraction=t.Fraction();
    SceneFrameTime::seconds=t.Seconds();
    for (auto& view:views) {
        auto& c=view.projection;
        c.size={t.Width(),t.Height()};
        c.inverseProjection={{{1,0,0,0},{0,1,0,0},{0,0,-8,0},{0,0,0,1}}};
        c.inverseView.row[2][0]=.3f;
        c.inverseView.row[2][1]=-.6f;
        c.inverseView.row[2][2]=.75f;
        c.inverseView.row[3][0]=t.Distance();
        c.inverseView.row[3][1]=t.Maximum();
        c.inverseView.row[3][2]=t.Eye();
    }
}
