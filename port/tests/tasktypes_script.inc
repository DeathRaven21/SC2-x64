static void CheckSlot(Type* type, void* slot, Type* targetType, void* target, int index = 0) {
    auto* iface = Interface(type);
    Check(iface);
    auto ref = Subscript(iface, slot, index);
    Check(ref.mType == targetType && ref.mObj == target);
    if (!index) {
        Check(Count(iface, slot) == (target != nullptr));
        VerifyText(Text(type, slot), Name(targetType), target);
    }
}

// Rebind individual links in a chain, then delete targets while other
// weak pointers are still alive. A target should clear only its own chain.
template<class Target>
static void Chains(Type* weakType, Type* type, Ref a, Ref b, floats::Random& rng) {
    Weak<Target> slots[5]{};
    Target* choices[]{nullptr, static_cast<Target*>(a.mObj), static_cast<Target*>(b.mObj)};
    unsigned owners[5]{};
    for (unsigned j = 0; j < 13; ++j) {
        unsigned index = rng.Next() % 5;
        owners[index] = rng.Next() % 3;
        slots[index].Set(choices[owners[index]]);
    }
    unsigned pattern = 0;
    for (unsigned j = 0; j < 5; ++j) {
        CheckSlot(weakType, slots + j, type, choices[owners[j]]);
        pattern = pattern * 3 + owners[j];
    }
    Delete(a);
    unsigned survivors = 0;
    for (unsigned j = 0; j < 5; ++j) {
        auto* expected = owners[j] == 2 ? choices[2] : nullptr;
        CheckSlot(weakType, slots + j, type, expected);
        survivors += unsigned(Count(Interface(weakType), slots + j));
    }
    Delete(b);
    for (auto& slot : slots) CheckSlot(weakType, &slot, type, nullptr);
    std::printf("%u %u ", pattern, survivors);
}

static int Run(unsigned n) {
    Setup();
    Check(stageType && threadType && linkType && weakThreadType && weakLinkType);
    alignas(Stage) unsigned char stageStorage[sizeof(Stage)];
    auto stage = Construct(stageType, stageStorage);
    Check(stage.mType == stageType && stage.mObj == stageStorage);
    CheckStage(static_cast<Stage*>(stage.mObj));
    Check(!Construct(stageType, nullptr).mObj);
    Check(!Construct(linkType, nullptr).mObj);
    Archive(stage);
    Destroy(stage);
    Check(pointerType);
    for (auto* type : {stageType, threadType, linkType, weakThreadType, weakLinkType, pointerType})
        std::printf("%s %u\n", Name(type), FunctionMask(type));

    floats::Random rng{0x31415927u};
    for (unsigned i = 0; i < n; ++i) {
        Chains<Thread>(weakThreadType, threadType, NewThread(), NewThread(), rng);
        Chains<Link>(weakLinkType, linkType, New(linkType), New(linkType), rng);
        auto stageRef = New(stageType);
        Check(stageRef.mType == stageType && stageRef.mObj);
        CheckStage(static_cast<Stage*>(stageRef.mObj));
        Delete(stageRef);
        auto t = NewThread();
        Check(t.mObj && t.mType == threadType && ThreadCount() == 1);
        auto* thread = static_cast<Thread*>(t.mObj);

        alignas(Link) unsigned char storage[sizeof(Link)];
        auto l = i & 1 ? New(linkType) : Construct(linkType, storage);
        Check(l.mObj && l.mType == linkType);
        auto* link = static_cast<Link*>(l.mObj);
        CheckLink(link);
        Weak<Thread> tw{};
        Weak<Link> lw{}, second{};
        CheckSlot(weakLinkType, &lw, linkType, nullptr);
        CheckSlot(weakThreadType, &tw, threadType, nullptr);
        tw.Set(thread);
        lw.Set(link);
        second.Set(link);
        lw.Set(nullptr);
        lw.Set(link);
        lw.Set(link);
        CheckSlot(weakThreadType, &tw, threadType, thread);
        CheckSlot(weakLinkType, &lw, linkType, link);
        CheckSlot(weakLinkType, &second, linkType, link, 17);

        Thread* raw = nullptr;
        auto constructed = Construct(pointerType, &raw);
        Check(constructed.mObj == &raw && constructed.mType == pointerType && !raw);
        Check(!Construct(pointerType, nullptr).mObj);
        CheckSlot(pointerType, &raw, threadType, nullptr);
        Assign(&raw, t);
        Check(raw == thread);
        CheckSlot(pointerType, &raw, threadType, thread);
        auto heap = New(pointerType);
        Check(heap.mObj && heap.mType == pointerType);
        Assign(heap.mObj, t);
        auto copied = CopyNew(heap);
        Check(copied.mObj && copied.mObj != heap.mObj && copied.mType == pointerType);
        CheckSlot(pointerType, copied.mObj, threadType, thread);
        Assign(&raw, l);
        Check(!raw);
        auto copy = CopyConstruct(&raw, copied);
        Check(copy.mObj == &raw && copy.mType == pointerType && raw == thread);
        auto empty = CopyConstruct(nullptr, copied);
        Check(!empty.mObj && empty.mType == pointerType);
        Assign(heap.mObj, {});
        CheckSlot(pointerType, heap.mObj, threadType, nullptr);
        Delete(heap);
        Delete(copied);
        if (i & 1) Delete(l); else Destroy(l);
        CheckSlot(weakLinkType, &lw, linkType, nullptr);
        CheckSlot(weakLinkType, &second, linkType, nullptr);

        auto* task = MakeTask(thread);
        Check(TaskCount() == 1);
        if (i & 2) DeleteTask(task);
        Delete(t);
        Check(!TaskCount() && !ThreadCount());
        CheckSlot(weakThreadType, &tw, threadType, nullptr);
        if (!(i & 15)) {
            Thread array[] = {Thread(Thread::Blank{}), Thread(Thread::Blank{}),
                              Thread(Thread::Blank{}), Thread(Thread::Blank{})};
            int index = int(rng.Next() & 3);
            raw = array;
            CheckSlot(pointerType, &raw, threadType, &array[index], index);
            std::printf("element %d %d\n", index, ThreadCount());
        }
        Check(!ThreadCount());
        std::printf("%u %d %d\n", i, Count(Interface(weakThreadType), &tw),
                    Count(Interface(weakLinkType), &lw));
    }
    return 0;
}
