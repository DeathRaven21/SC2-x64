void RunURI(unsigned count) {
    const char* prefixes[]={"","1","!","bad_name:","NoDelimiter","z:","aZ9.-+:",
                            "local:","C:","invalid prefix:","LongSchemeName0123456789:"};
    const char* bodies[]={"","//","//host","///file","//user@name:123/path",
                          "//[name]:123","/single","\\native","a/b/c","//long.authority.invalid/long-path"};
    const char* suffixes[]={"","?","#","?#","?q=a%20b?c#fragment","#first?last","##","?abc#def#ghi"};
    for (unsigned i=0;i<count;++i) {
        std::string text=prefixes[i%11];
        text+=bodies[(i/11)%10];
        text+=suffixes[(i/110)%8];
        std::string parts[5];
        bool ok=Parse(text.c_str(),parts);
        std::printf("%d",ok);
        std::string rebuilt;
        for (const auto& part:parts) {
            std::printf(" <%s>",part.c_str());
            rebuilt+=part;
        }
        if (ok && rebuilt!=text) std::abort();
        std::putchar('\n');
    }
}
