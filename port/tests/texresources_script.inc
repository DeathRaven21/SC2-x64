static int Exercise(unsigned n) {
    Setup();
    for (unsigned i=0;i<n;++i) {
        Begin(i);
        const char* path=i%2?"ui/icons/fixture.dds":"a.dds";
        Invalid(nullptr);
        Invalid("");
        missing=true;
        Invalid(path);
        missing=false;
        Construct(path);
        Deferred(path);
        Operate(i);
        Destruct();
        std::putchar('\n');
    }
    Teardown();
    return 0;
}
