static int Run(unsigned count) {
    CheckRecursive();
    floats::Random random{0x311f720eu};
    Node roots[]{Node(1), Node(2)};
    std::unique_ptr<Node> nodes[16];
    for (unsigned i = 0; i < count; ++i) {
        const U index = random.Next() % 16;
        auto& node = nodes[index];
        if (node && random.Next() % 3 == 0) {
            node.reset();
        } else {
            if (!node) node = std::make_unique<Node>(index + 1);
            U which = random.Next() % 3;
            Node* parent = which < 2 ? &roots[which] : nullptr;
            node->SetParent(parent);
            Check(node->Parent() == parent);
        }
        for (auto& root : roots) {
            unsigned children = 0;
            std::putchar('|');
            for (auto* child = root.FirstChild(); child; child = child->NextSibling()) {
                Check(child->Parent() == &root && ++children <= 16);
                std::putchar('a' + int(child->index - 1));
            }
        }

        // Include the short-string boundary, embedded NULs, high bytes,
        // comparisons of prefixes, and clamping of an oversized count.
        std::string first(i % 75, '\0');
        for (char& byte : first) byte = char(random.Next());
        auto second = first;
        switch (random.Next() % 4) {
        case 1: if (!second.empty()) second.resize(random.Next() % second.size()); break;
        case 2: second += '\0'; break;
        case 3: if (!second.empty()) second[random.Next() % second.size()] ^= char(0x80); break;
        }
        U start = U(random.Next() % (first.size() + 1));
        Compare(first, second, start, (i & 1) ? ~0u : random.Next() % 75);
        std::putchar('\n');
    }
    return 0;
}
