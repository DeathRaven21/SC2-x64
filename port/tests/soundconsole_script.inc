namespace soundconsole {
static const char* names[]={
    "snd_LogEvents","snd_LogOverride","snd_EnforceVOLimit","snd_Disable","snd_VerboseLog",
    "snd_DuckFadeTime","snd_EnableEventDelay","snd_SetCompressorThreshold",
    "snd_SetCompressorAttack","snd_SetCompressorRelease","snd_SetCompressorGain",
    "snd_PerfReport","snd_FreeEventData","snd_FreeVOData"
};
static void Run(int count) {
    static const char* values[]={""," 1"," 3.5"," off"," +123456789.0000001"," 1.6e-4"," 1 2",
                                 " show"," -7"," tog"," = 4"," 1.234567890123456789e-31"," 9"};
    floats::Random rng{0x2053u};
    for (int k=0;k<count;++k) {
        std::string command=names[k%14];
        command+=values[rng.Next()%13];
        Execute(command.c_str());
        Status();
    }
}
} // namespace soundconsole
