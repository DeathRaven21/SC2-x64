namespace cachetest {
static int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    real=argc>1 && !std::strcmp(argv[1],"--archives");
    if (real) {
        Exercise("../../../SC2 Game Copy");
        return 0;
    }
    U count=argc>1 ? U(std::atoi(argv[1])) : 64;
    for (U n=0;n<count;++n) {
        std::string root="cache_"+std::to_string(GetCurrentProcessId())+"_"+std::to_string(n);
        auto dir=root+"/effects",file=dir+"/shader_cache.win.scr";
        auto constants=dir+"/global_constants.hlsl",shader=dir+"/primary.hlsl";
        Expect(!_mkdir(root.c_str()) && !_mkdir(dir.c_str()));
        Save(constants.c_str(),{'a','b','c'});
        Save(shader.c_str(),{'a','b','c'});
        bool present=n%11!=6;
        if (present) Save(file.c_str(),Make(n));
        loaded=0;
        Exercise(root.c_str());
        if (present) Expect(!std::remove(file.c_str()));
        Expect(!std::remove(shader.c_str()) && !std::remove(constants.c_str()));
        Expect(!_rmdir(dir.c_str()) && !_rmdir(root.c_str()));
        U records=present && n%7!=4 ? n%23 : 0;
        Expect(loaded==records-(records+2)/6);
        std::putchar('\n');
    }
    return 0;
}
} // namespace cachetest
