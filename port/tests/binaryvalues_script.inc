static int Run(U count,const char* path) {
    FILE* stream=std::fopen(path,"w+b");
    Check(stream);
    floats::Random rng{0xb5b330};
    std::vector<Record> records(count);
    std::vector<unsigned char> expected,actual;
    {
        Writer writer(stream);
        for (U i=0; i<count; ++i) {
            auto& r=records[i];
            r.Fill(rng,i);
            r.Pack(expected);
            writer.Write(r);
            Construct(i,rng.Next());
            std::putchar('\n');
        }
    }
    Check(std::ftell(stream)==long(expected.size()));
    std::rewind(stream);
    actual.resize(expected.size());
    Check(std::fread(actual.data(),1,actual.size(),stream)==actual.size() && expected==actual);
    std::rewind(stream);
    actual.clear();
    {
        Reader reader(stream);
        for (auto& r:records) {
            Record q{};
            q.used=r.used;
            reader.Read(q);
            q.Pack(actual);
        }
        Check(expected==actual);
        // Partial and empty reads must leave the rest of the destination
        // untouched, including both halves of a 64-bit destination.
        for (int left=7;left>=0;--left) {
            Check(!std::fseek(stream,-left,SEEK_END));
            unsigned long long word=0xfefefefefefefefeull;
            reader.Short(word);
            Check(std::feof(stream) && !std::ferror(stream));
            floats::Print(word);
        }
    }
    std::fclose(stream);
    std::remove(path);
    std::putchar('\n');
    static const char hex[]="0123456789abcdef";
    for (unsigned char x:actual) { std::putchar(hex[x>>4]); std::putchar(hex[x&15]); }
    std::putchar('\n');
    return 0;
}
