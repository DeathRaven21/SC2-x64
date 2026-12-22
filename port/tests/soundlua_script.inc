namespace soundtest {
static void Listener(const void* p,const void* v,const void* f,const void* u) {
    for (auto* point:{p,v,f,u}) std::printf(" %08x",point ? Hash(point,12) : 0);
}
static std::string Chunk(unsigned n) {
    const char* levels[]={"1","0","2.5","'-2extra'","false","'3'","1e-6","nil"};
    std::string script="SetAudioLOD("+std::string(levels[n%8])+")\n";
    script+=R"lua(
assert(type(moho.SoundHandle)=="table")
assert(type(GetAudioLOD())=="number")
assert(select("#",PauseSound("VO",true))==0 and select("#",PauseVoice("VO",false))==0)
assert(select("#",DisableWorldSounds())==0 and select("#",EnableWorldSounds())==0)
assert(select("#",AudioSetLanguage("en"))==0 and HasLocalizedVO("en")==false)
assert(SoundIsPrepared()==SoundIsPrepared and SoundIsPrepared("path",123)==123)
assert(select("#",PlayVoice(false))==0 and select("#",PlayTutorialVO(nil))==0)
assert(select("#",SetVolume("VO","0.625"))==0 and type(GetVolume("VO"))=="number")
SetVolume("long unknown category",false)
SetVolume("SoundFX")
assert(type(GetVolume("SoundFX"))=="number")
assert(select("#",LockSoundProcess())==0 and select("#",UnlockSoundProcess())==0)
LockSoundProcess()
assert(Sound({Bank="test",Cue=7})=="SC2/test/7")
local raw=Sound(setmetatable({},{__index={Cue="cue",Bank="bank"}}))
assert(raw=="SC2/(null)/(null)",raw)
assert(SetLocalizedFEV("localized sound project.fev")=="localized sound project.fev")
assert(StopAllSounds()==StopAllSounds)
assert(PlaySound(nil)==nil and PlaySound("")==nil)
assert(EnableReverb(false)==false)
assert(SetAmbientReverb("stone")=="stone")
assert(EnableReverb(true)==true)
assert(ActivateMusicCue("theme")=="theme")
assert(SetCategoryMute("VO",false)==false)
assert(SetAudioParameter("global",0.75)==0.75)
assert(StopAllSounds("token")=="token")
SndEnableMemProfile()
local s=PlaySound(Sound({Cue="long sample cue",Bank="bank"}))
if s then
    assert(getmetatable(s)==moho.SoundHandle)
    local wrapped={_c_object=s}
    SetSoundEventParameter(s,"long parameter name",0.25)
    SetSoundEventParameter(wrapped,"two","-3.125")
    SetSoundEventVolume(s,0.75)
    SetSoundEventVolume(wrapped,"0.125")
    StopSound(s)
    StopSound(wrapped,true)
end
SetSoundEventParameter(nil,"ignored",1)
SetSoundEventVolume(nil,1)
StopSound(nil)
local q=PlaySound(45)
if q then StopSound(q,false) end
for _,handle in pairs({PlayVoice("",true),PlayTutorialVO("long tutorial cue name"),PlayVoice(42,false)}) do
    assert(getmetatable(handle)==moho.SoundHandle)
    StopSound(handle)
end
)lua";
    return script;
}
} // namespace soundtest
