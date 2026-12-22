namespace usersoundcon {
static const char* names[]{
    "snd_HeadRelative2D","snd_HeadRelativeDepth","snd_LogDiscardedEvents","snd_UseScreenPos",
    "snd_AllowedUpdateTime","snd_ListenerYPosMult","snd_SetReverb"
};
static void Run(unsigned count) {
    static const char* values[]{""," 1"," off"," 0.25"," 1.25e-7"," 1 2"," show"," -19"," tog"," = 4"," dry"," cave"," cave inside"};
    floats::Random rng{0x108da60};
    Status();
    for (unsigned i=0;i<count;++i) {
        std::string cmd=names[i%7];
        cmd+=values[rng.Next()%13];
        Execute(cmd.c_str());
        Status();
    }
}
} // namespace usersoundcon
