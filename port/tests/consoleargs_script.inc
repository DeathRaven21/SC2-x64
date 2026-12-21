static int Exercise(unsigned count) {
    Setup();
    static const char* const examples[]{
        "", " ", ";",";rest","#;", "a\t b  c", ";one;two", "a#b", "a//b;ignored", "mid\"quote",
        "\"\"unterminated\"", "\"a\"b", "\"a#//b\"; c", "\"a\\\"b\";next", "leading\\\"text",
        "\\\"b\" c", "\"\\\\\\\"foo//bar\"", "\\", "\"", "\"a\\", "a\r\nb", "one \"\" two",
        "this is a test; #comment", "\"first\"\"second\" ;3", "a/;x", "echo \"a\\\\b\";another"
    };
    for (auto* text:examples) Test(text);
    floats::Random rng{0x420180};
    static const char alphabet[]="aBCd/;###/ \t\"\t\"\\\\\"$%+34 _-.  /";
    for (unsigned i=0;i<count;++i) {
        const auto length=rng.Next()%(i%41==0 ? 500 : 88);
        std::string text;
        for (unsigned j=0;j<length;++j) text+=alphabet[rng.Next()%(sizeof(alphabet)-1)];
        Test(text.c_str());
    }
    return 0;
}
