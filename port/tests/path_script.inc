#include "float_fixture.h"
#include <string>

static void Text(const std::string& value) {
    std::printf("%zu|", value.size());
    std::fwrite(value.data(), 1, value.size(), stdout);
    std::putchar(' ');
}

static std::string Input(floats::Random& r) {
    static const char* roots[] = {"", "/", "\\", "C:", "z:/", "G:\\", "//server/", "\\\\host\\",
                                  "/\\mixed/", "folder:", "..", "Y:here/", "q:\\\\", "0:/", "R:..\\"};
    static const char* pieces[] = {"a", "B", "", ".", "..", "archive.zip", "three..", ".hidden",
                                   "...", " D I R ", "my.map.SC2", "abcdefghijklmnop", "ui:", "x\303\251"};
    static const char* slash[] = {"/", "\\", "//", "\\\\", "/\\", "\\/"};
    std::string path = roots[r.Next() % 15];
    const unsigned n = 1 + r.Next() % 8;
    for (unsigned i = 0; i < n; ++i) {
        path += pieces[r.Next() % 14];
        if (i + 1 < n || (r.Next() & 3) == 0) path += slash[r.Next() % 6];
    }
    return path;
}

static int Run(unsigned count) {
    const char* paths[] = {nullptr, "", "/", "G:/", "//server/f.fx", "\\\\server\\share", "/dir/file",
        "/dir/file.fx", "x", "x.y", ".ext", "name.", "a.b/c", "../..", "../../..", "a/../..", "/../a",
        "C:../a", "y:/../a", "Z:", "\\.\\..\\", "q:/file.ext", "s:\\test.ext", "x.y/z/", ".",
        "/a.trace", "D:folder.ext", "./abc.txt", "d:/x.h/c", "a\\b.c", "folder:leaf", "//server/../..",
        "\\dir\\file.txt", "x:dir\\read.me", "d:/.hidden", "NAME", "name", "..\\folder//", "Ab.C"};
    const char* bases[] = {nullptr, "", "/", "/maps", "\\", "C:", "D:/", "d:/dir/subdir/",
                           "//share", "\\\\host\\dir\\", "relative", "r:relative", "a/b", "/maps//"};
    const char* extensions[] = {nullptr, "", "ext", ".EXT", ".", "SC2", "a.b", "fx", "s.dds"};
    const char* masks[] = {nullptr, "", "*", "*.*", "*.SC2;*.fx;*.dds", "?", "???", "***", "A?*",
        "a.b", "a*", "*;", ";*", "foo;*sC2;*.", ".ext", "?.", "?*/?*", "*.??", "*..*", "*name*",
        "name", "name.", "*.ext;*.*.fx", "?b.?;a?.C", "ABC;xyz", "*.??;.*"};
    floats::Random r{0x413470};
    constexpr unsigned fixed = sizeof(paths)/sizeof(*paths);
    for (unsigned i = 0; i < count; ++i) {
        const auto a = Input(r);
        const auto b = Input(r);
        const char* path = i < fixed * 14 ? paths[i % fixed] : a.c_str();
        const char* base = i < fixed * 14 ? bases[i / fixed] : b.c_str();
        // A two-slash base becomes one slash after chopping. Taking its
        // substring at offset 2 would throw in the original CRT.
        if (base && (std::string(base) == "//" || std::string(base) == "\\\\"
            || std::string(base) == "/\\" || std::string(base) == "\\/")) base = "//host";
        const char* ext = extensions[r.Next() % 9];
        const char* mask = masks[r.Next() % (sizeof(masks)/sizeof(*masks))];
        std::printf("%u ", i);
        Inspect(path, base, ext, mask, int(i % 34) - 3);
        std::putchar('\n');
    }
    return 0;
}
