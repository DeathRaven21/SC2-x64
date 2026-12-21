// Normalize only the address after checking it denotes the complete object.
void CheckLexical(const std::string& text,uintptr_t object) {
    if (text=="NULL") {
        if (object) std::abort();
        std::printf("NULL ");
        return;
    }
    const std::string prefix="[INetNATTraversalProvider at 0x";
    if (!object || text.compare(0,prefix.size(),prefix)!=0) std::abort();
    char* tail=nullptr;
    auto value=std::strtoull(text.c_str()+prefix.size(),&tail,16);
    if (value!=object || std::strcmp(tail,"]")) std::abort();
    std::printf("live ");
}

void Setup();
void Exercise(unsigned mode,bool dropEarly,bool releaseHeapFirst);
void RunNAT(unsigned count) {
    Setup();
    for (unsigned i=0;i<count;++i) Exercise(i%4,(i&4)!=0,(i&8)!=0);
}
