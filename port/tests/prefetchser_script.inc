namespace prefetchtest {
static unsigned Count(unsigned i) { return i%6>=4 ? 1 : (i*7)%13; }
static std::string Path(unsigned i,unsigned j) {
    std::string text=i%3 ? "Textures/Icon" : "/Maps/ARENA/Shared/texture_";
    return text+std::to_string(i%9)+std::string(j*9,char('a'+j))+".dds";
}
static void Run(unsigned count,const char* file) {
    Setup();
    Wire wire(file);
    {
        Writer out(wire.file);
        for (unsigned i=0;i<count;++i) {
            Value v;
            auto n=Count(i);
            v.Resize(n);
            for (unsigned j=0;j<n;++j) v.Fill(j,(i+j)%2,Path(i,j).c_str());
            v.Describe();
            out.Save(v,(i%6)/2,i&1);
            if (n) v.Resize(n/2);
            v.Resize(n+3);
        }
    }
    Check(made==released);
    wire.Rewind();
    {
        Reader in(wire.file);
        Value v;
        for (unsigned i=0;i<count;++i) {
            v.Resize(2);
            v.Fill(0,1,"prior");
            v.Fill(1,0,"previous");
            if (i%6>=4) v.Resize(1);
            in.Load(v,(i%6)/2,i&1);
            v.Describe();
            Check(v.Size()==Count(i));
            for (unsigned j=0;j<v.Size();++j) v.Verify(j,(i+j)%2,Path(i,j).c_str());
        }
    }
    Check(made==released);
    Finish();
    std::printf("\n%u\n",made);
}
} // namespace prefetchtest
