static int Run(unsigned count) {
    Setup();
    HandlerGroup group;
    auto* first = group.first();
    std::printf("%s %s\n", Name(type), Name(pointer));
    for (unsigned i = 0; i < count; ++i) {
        Handler* slot = (i % 4) == 3 ? nullptr : first + (i % 4);
        auto ref = PointerRef(&slot, i % 2);
        Check(ref.mObj == &slot && ref.mType == pointer && From(ref) == &slot);
        auto object = ObjectRef(slot);
        Check(object.mType == type && object.mObj == slot);
        if (slot) {
            auto complete = Derived(slot);
            Check(complete.mObj == slot && complete.mType == type);
        }
        auto indexed = Index(&slot, slot ? -int(i % 4) : 0);
        Check(indexed.mObj == (slot ? first : nullptr) && indexed.mType == type);
        std::printf("%u %d ", i, Count(&slot));
        auto text = Text(ref);
        if (slot) {
            const std::string prefix = "[CLuaConOutputHandler at 0x";
            Check(text.find(prefix) == 0 && text.back() == ']');
            auto address = std::strtoull(text.c_str() + prefix.size(), nullptr, 16);
            Check(address == reinterpret_cast<uintptr_t>(slot));
            std::printf("[address] ");
        } else std::printf("%s ", text.c_str());
        Handler* copy = nullptr;
        Assign(&copy, object);
        Check(copy == slot);
        auto created = NewSlot();
        Check(created.mObj && created.mType == pointer);
        *static_cast<Handler**>(created.mObj) = first;
        auto copied = CopyNew(ref);
        Check(copied.mObj != &slot && copied.mType == pointer);
        Check(*static_cast<Handler**>(copied.mObj) == slot);
        Delete(copied);
        Delete(created);
        Handler* memory = first;
        Check(Construct(&memory).mObj == &memory && memory == first);
        auto result = CopyConstruct(&memory, ref);
        Check(result.mObj == &memory && result.mType == pointer && memory == slot);
        Check(!CopyConstruct(nullptr, ref).mObj);
        std::printf("%d %d\n", Count(&copy), Count(&memory));
    }
    return 0;
}
