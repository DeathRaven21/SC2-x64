// Review the history via a target, never via the port's private storage.
#include <cstdio>
static unsigned seed = 0xb7e700;
static unsigned Pick(unsigned n) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 9) % n;
}
static bool inject;
static int replayed;
static bool ScriptLine(int, int cat, const std::string& text, const std::vector<std::string>& scopes, int previous) {
    printf("%d/%d/%d", ++replayed, cat, previous);
    for (auto& s : scopes) printf("|%s", s.c_str());
    printf(":%s\n", text.c_str());
    if (inject) {
        inject = false;
        L_write(1, "from replay");
        L_start();
    }
    return false;
}
static void Check(bool nested = false) {
    inject = nested;
    replayed = 0;
    bool active = L_replay();
    printf("end %d %d\n", active, replayed);
    const std::string text = L_text();
    printf("text %u\n", static_cast<unsigned>(text.size()));
    fwrite(text.data(), 1, text.size(), stdout);
}
static int RunScript(int n) {
    Check();
    L_start();
    Check();
    bool open[6]{};
    L_open(0, "root");
    L_open(1, "very long scope that crosses the SSO boundary");
    for (int i = 0; i < 101; ++i) {
        L_write(i % 4, std::to_string(i).c_str());
        if (i >= 98) Check(i == 99);
    }
    L_close(0);
    L_write(2, "outer scope closed early");
    L_close(1);
    Check();
    for (int i = 0; i < n; ++i) {
        const int index = Pick(6);
        const auto name = std::to_string(i) + std::string(Pick(32), 'x');
        if (Pick(4) == 0) {
            if (open[index]) L_close(index);
            else L_open(index, name.c_str());
            open[index] = !open[index];
        } else {
            L_write(Pick(4), name.c_str());
        }
        if (i % 79 == 0) L_start();
        if (i % 29 == 0) Check(Pick(3) == 0);
    }
    for (int i = 0; i < 6; ++i) if (open[i]) L_close(i);
    Check();
    return 0;
}
