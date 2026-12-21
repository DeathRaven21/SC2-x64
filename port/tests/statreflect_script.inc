// Exercise the same metadata, trees, binary bytes and resulting links on
// the original x86 serializers and native x64 reflection implementation.
namespace {
void Trace(Node* n,Node* parent = nullptr) {
    if (!n) { std::putchar('-'); return; }
    if (n->Parent()!=parent) std::abort();
    std::printf("(%s %d %d %08x %08x %s %s %u",n->mName.c_str(),int(n->mType),int(n->mMode),
                unsigned(n->mValue),unsigned(n->mPrevValue),n->mString.c_str(),n->mPrevString.c_str(),History(*n));
    for (auto* child=n->FirstChild();child;child=child->NextSibling()) Trace(child,n);
    std::putchar(')');
}
void Populate(Node& n,unsigned selector,floats::Random& rng) {
    static constexpr int types[]{0,1,2,3,1,2,3,41};
    static constexpr int modes[]{0,1,0x7fffffff,-9};
    static const char* const strings[]{"","x","1.43","some long text somewhere","012345678901234","0123456789012345"};
    n.mType=types[selector%8];
    n.mMode=modes[(selector/8)%4];
    n.mPrevValue=int(rng.Next());
    n.mValue=int(rng.Next());
    if (selector%11==1) n.mValue=0x7f800045; // signaling NaN
    if (selector%13==4) n.mPrevValue=int(0x80000000u);
    const auto* current=strings[rng.Next()%6];
    Text(n,current,strings[rng.Next()%6]);
}

int Run(unsigned count,const char* path) {
    Setup();
    FILE* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random rng{0x41ea60};
    for (unsigned i=0;i<count;++i) {
        std::printf("%u ",i);
        const unsigned mode=(i+i/47)%6;
        Tree src,dst;
        Node* root=src.data.Root();
        Populate(*root,i,rng);
        static const char* const paths[]{"A_B_C","A_a","One","Alpha_Alpha_Beta_Gamma",
            "Long name of outer node_More than sixteen bytes","Eight","A_b","a","A_A","A_B"};
        const unsigned size=rng.Next()%13;
        for (unsigned j=0;j<size;++j)
            Populate(*Lookup(src.data,paths[(rng.Next()+j)%10]),i+j+1,rng);
        Sample(*root);
        if (mode==4) RemoveRoot(src.data);
        Populate(*dst.data.Root(),i+5,rng);
        Lookup(dst.data,"Original_Child");
        Sample(*dst.data.Root());

        std::rewind(file);
        Save(file,src.data,mode);
        const long length=std::ftell(file);
        if (length<=0) return 3;
        std::rewind(file);
        static const char hex[]="0123456789abcdef";
        for (long j=0;j<length;++j) {
            const int c=std::fgetc(file);
            if (c==EOF) return 4;
            std::putchar(hex[c>>4]);
            std::putchar(hex[c&15]);
        }
        std::putchar(' ');
        std::rewind(file);
        Load(file,dst.data,mode);
        if (std::ftell(file)!=length) return 5;
        Trace(dst.data.Root());
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    return 0;
}
} // namespace
