static void Dump(Node* item, Node* parent, unsigned depth) {
    Check(item && item->Parent() == parent && depth < 16);
    std::printf("%u %s %d %d %d %d\n", depth, item->mName.c_str(), int(item->mValue),
                int(item->mPrevValue), int(item->mType), int(item->mMode));
    unsigned count = 0;
    for (Node* child = item->FirstChild(); child; child = child->NextSibling()) {
        Check(++count < 100);
        Dump(child, item, depth + 1);
    }
}

static int Run(unsigned count) {
    Prepare();
    auto& stats = GetStats();
    Check(&stats == &GetStats() && stats.Root() && !stats.Root()->Parent());
    Check(!stats.Root()->FirstChild() && stats.Root()->NextSibling() == stats.Root());
    std::printf("defaults '%s' '%s' %d %d\n", stats.mLogName.c_str(), stats.mLogPath.c_str(),
                int(stats.mFrame), int(stats.mLogging));
    Check(!Lookup("", true, 0) && !Lookup("____", false, 0));
    Check(!Lookup("Instance Counts_class Moho::CTask", false, 1));
    for (int thread = 0; thread < 2; ++thread) {
        Check(!TaskCount(thread));
        const char* key = thread ? "Instance Counts_class Moho::CTaskThread" : "Instance Counts_class Moho::CTask";
        auto* leaf = Lookup(key, false, 1);
        Check(leaf && !int(leaf->mValue));
        Check(leaf->mType == 2 && leaf->Parent()->mType == 0);
        Add(leaf, 37);
        Check(TaskCount(thread) == 37);
        Add(leaf, -37);
    }
    auto* leaf = Lookup("__A__B___C_", true, 0);
    Check(leaf && leaf->mType == 2);
    auto* branch = Lookup("A_B", true, 1);
    Check(branch == leaf->Parent() && !branch->mType);
    ChangeType(leaf, 1);
    Check(Lookup("A_B_C", true, 1) == leaf && leaf->mType == 1);
    Check(Lookup("A_b_C", true, 1) != leaf);
    Dump(stats.Root(), nullptr, 0);
    Remove("A_B");
    Check(!Lookup("A_B_C", false, 0) && Lookup("A_b_C", false, 0));
    Remove("A");
    Remove("A");
    floats::Random rng{0x4d02c237};
    for (unsigned i = 0; i < count; ++i) {
        std::string path = Path(rng);
        auto* old = Lookup(path.c_str(), false, i & 1);
        if (i % 7 == 0) {
            Remove(path.c_str());
            Check(!Lookup(path.c_str(), false, i & 1));
        } else {
            auto* item = Lookup(path.c_str(), true, i & 1);
            Check(item && item == Lookup(path.c_str(), false, !(i & 1)));
            if (old) Check(old == item);
            else Check(item->mType == 2 && !int(item->mValue) && !item->FirstChild());
            if (i % 3 == 0) ChangeType(item, int(rng.Next() & 3));
            Add(item, int(rng.Next()));
            std::printf("%u %d '%s' %d %d\n", i, int(old != nullptr), item->mName.c_str(),
                        int(item->mType), int(item->mValue));
        }
        if (i % 503 == 0) Dump(stats.Root(), nullptr, 0);
    }
    Dump(stats.Root(), nullptr, 0);
    Finish();
    return 0;
}
