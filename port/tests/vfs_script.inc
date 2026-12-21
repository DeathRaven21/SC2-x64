namespace vfs_test {
static void Cases(Vfs& fs) {
    fs.Describe();
    std::putchar('\n');
    for (const char* name:{"/assets/ITEM.bin","/assets/Shared.bin","/ASSETS/ALT.bin","/assets/sub/item.BIN",
                           "/nested/Assets/item.bin","/assets/nested/small.bin","/deep/asset.bin",
                           "/assets/missing.bin","/other/path.bin","/assets/a.win.dds","/assets/Double.DDS"}) {
        Info info{88,99,77};
        auto path=fs.Resolve(name,&info);
        Expect(path==fs.Resolve(name,nullptr));
        auto back=fs.Virtual(path.c_str());
        std::printf("[%s,%s,%u,%u]",path.c_str(),back.c_str(),info.flags,info.size);
        if (!path.empty()) {
            auto bytes=fs.Read(path.c_str());
            Expect(bytes.Size()==info.size && bytes.mBegin);
            std::printf("=%02x",unsigned(static_cast<unsigned char>(bytes.mBegin[0])));
        }
        info={88,99,77};
        auto exists=fs.GetInfo(name,&info);
        Expect(exists==fs.GetInfo(name,nullptr));
        std::printf("(%u,%u,%u)\n",unsigned(exists),info.flags,info.size);
    }
    for (const char* local:{"C:\\Something\\Data\\Blueprints\\Unit.BP","c:\\data\\data\\again.bp",
                            "C:/Data/Other.BP","C:\\Data\\different.lua","Loose\\Assets\\a.win.dds",
                            "Loose\\other\\name.WIN.bp","Loose/Assets/alt.bin","Loose\\a\\file.ext"})
        std::printf("V[%s]",fs.Virtual(local).c_str());
    std::putchar('\n');
    for (const char* root:{"/","/assets","/ASSETS/","/assets/sub/","/nested","/missing","/deep"}) {
        for (auto mask:{"*","*.BIN","?.win.*","?tem.bin"}) {
            for (bool recurse:{false,true}) {
                std::printf("[%s|%s|%u]",root,mask,unsigned(recurse));
                for (auto& name:fs.List(root,mask,recurse)) std::printf("[%s]",name.c_str());
                std::putchar('\n');
            }
        }
        std::printf("D[%s]",root);
        for (auto& name:fs.List(root,nullptr,false)) std::printf("[%s]",name.c_str());
        std::putchar('\n');
    }
}

static int Real(bool catalog) {
    _setmode(_fileno(stdout),_O_BINARY);
    _setmode(_fileno(stdin),_O_BINARY);
    const char* root="../../../SC2 Game Copy";
    if (catalog) Expect(LoadToc(root));
    Vfs fs({{"gamedata/fonts.scd","/"},{"gamedata/ui.scd","/"}},root);
    auto fonts=fs.List("/fonts","*.ttf*",true);
    auto scenes=fs.List("/ui","*.bdf",true);
    Expect(fonts.size()==22 && scenes.size()==119);
    for (auto& name:scenes) {
        auto logical=name;
        if (catalog) {
            auto marker=logical.rfind(".win.");
            if (marker!=std::string::npos) logical.erase(marker,4);
        }
        auto path=fs.Resolve(logical.c_str(),nullptr);
        Expect(!path.empty());
        auto bytes=fs.Read(path.c_str());
        Expect(bytes.Size());
        Register((void*)bytes.mBegin,unsigned(bytes.Size()));
    }
    Fonts(fs);
    return 0;
}

static int Run(int argc,char** argv) {
    if (argc>1 && (!std::strcmp(argv[1],"--archives") || !std::strcmp(argv[1],"--catalog")))
        return Real(!std::strcmp(argv[1],"--catalog"));
    const int n=argc>1?std::atoi(argv[1]):8;
    Expect(!_mkdir("tmp_vfs") && !_chdir("tmp_vfs"));
    const char* dirs[]{"Loose","Loose/Assets","Loose/Assets/Sub","Loose/Assets/Nested","Packs"};
    for (auto d:dirs) Expect(!_mkdir(d));
    const char* files[]{"Loose/Assets/Shared.win.bin","Loose/Assets/Sub/Item.Bin","Loose/Assets/Nested/Small.bin",
                        "Loose/Assets/A.win.dds","Loose/Assets/Double.win.win.dds","Loose/Assets/Alt.WIN.BIN"};
    unsigned tag=0;
    for (auto path:files) { ++tag; Save(path,Bytes(20+tag,char(tag))); }
    std::vector<std::string> archives;
    for (unsigned i=0;i<39;++i) {
        auto path="Packs/T"+std::to_string((i*7)%39)+".SCD";
        auto name=i==0 ? "Assets/Item.bin" : i==1 ? "Assets/Shared.bin" :
                  i==2 ? "Assets\\Sub\\Item.bin" : i==3 ? "Assets/Item.bin" :
                  "Assets/group"+std::to_string(i%3)+"/Asset"+std::to_string(i)+".BIN";
        auto data=Archive(name,Bytes(3+i,char(50+i)));
        Save(path.c_str(),data);
        archives.push_back(path);
    }
    {
        Vfs fs({{"Loose","/"},{"Packs/*.scd","/"}}, ".");
        for (int i=0;i<n;++i) {
            if (i%4==1) fs.Reset({{"Packs/*.scd","/"},{"Loose","/"}}, ".");
            if (i%4==2) fs.Reset({{"Packs/T0.scd","/Nested"}}, ".");
            if (i%4==3) fs.Reset({}, ".");
            if (i && i%4==0) fs.Reset({{"Loose","/"},{"Packs/*.scd","/"}}, ".");
            fs.Add("Packs/T0.scd","/Nested",false,"Alias");
            fs.Add("Missing.scd","/Bad",false);
            fs.Add("Loose","/",true);
            fs.Add("Loose/Assets","/Deep",true);
            Cases(fs);
        }
        fs.Reset({}, ".");
    }
    Expect(watches>0);
    for (auto& path:archives) Expect(!std::remove(path.c_str()));
    for (auto path:files) Expect(!std::remove(path));
    for (int i=4;i>=0;--i) Expect(!_rmdir(dirs[i]));
    Expect(!_chdir("..") && !_rmdir("tmp_vfs"));
    return 0;
}
} // namespace vfs_test
#undef Expect
