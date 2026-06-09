#include <gtest/gtest.h>

#include <emu/capsule.hpp>
#include <emu/scoped.hpp>

#include <test_utility/spy.hpp>

#include <functional>
#include <vector>

using namespace emu;

// A minimal owning range that opts in to relocatable_owning_range via the trait specialization.
struct RelocatableRange {
    std::vector<int> data;
    explicit RelocatableRange(std::initializer_list<int> il) : data(il) {}
    int* begin() { return data.data(); }
    int* end()   { return data.data() + data.size(); }
    std::size_t size() const { return data.size(); }
};

template<>
constexpr bool emu::spe::enable_relocatable_owning_range<RelocatableRange> = true;

// NOLINTBEGIN(performance-*)

namespace
{

    template<typename T>
    concept construct_capsule_from = std::is_constructible_v<capsule, T>;

    // These tests are not relevent anymore since capsule accept type with value semantics like shared_ptr.
    TEST(Capsule, StaticTest)
    {
        static_assert(construct_capsule_from<int>);

        // Cannot build capsule from lvalue
        static_assert(not construct_capsule_from<int&>);
        static_assert(not construct_capsule_from<const int&>);

        // Can build capsule from rvalue (move)
        static_assert(construct_capsule_from<int&&>);
        static_assert(construct_capsule_from<const int&&>);

        // Can build capsule from explicit copy
        static_assert(construct_capsule_from<copy<int>>);
        static_assert(construct_capsule_from<copy<const int>>);
    }

    TEST(Capsule, EmptyCapsule)
    {
        {
            const capsule cap;

            EXPECT_EQ(cap.use_count(), 0);

            const capsule cap2 = cap;

            EXPECT_EQ(cap.use_count(), 0);
            EXPECT_EQ(cap2.use_count(), 0);
        }

        {
            const capsule cap;
            const auto& c_ref = cap;
            const capsule cap2 = c_ref;

            EXPECT_EQ(cap2.use_count(), 0);
        }

        {
            auto capsule_factory = [] { return capsule(); };
            const capsule cap(capsule_factory());

            EXPECT_EQ(cap.use_count(), 0);
        }

    }

    TEST(Capsule, SimpleValue)
    {
        // put a random value into capsule
        const capsule cap(0);

        EXPECT_EQ(cap.use_count(), 1);
    }

    TEST(Capsule, CopyValue)
    {
        // put a random value into capsule
        const capsule cap(0);

        EXPECT_EQ(cap.use_count(), 1);

        // copy the capsule
        const capsule cap2 = cap;

        EXPECT_EQ(cap.use_count(), 2);
        EXPECT_EQ(cap2.use_count(), 2);
    }

    TEST(Capsule, CopySpy)
    {
        emu_test::spy_flag flag;
        // put a random value into capsule
        capsule cap;

        cap.emplace<emu_test::Spy>(&flag);

        EXPECT_EQ(cap.use_count(), 1);

        EXPECT_FALSE(flag.copied);
        EXPECT_FALSE(flag.moved);
        EXPECT_FALSE(flag.destroyed);

        // copy the capsule
        const capsule cap2 = cap;

        EXPECT_EQ(cap.use_count(), 2);
        EXPECT_EQ(cap2.use_count(), 2);

        EXPECT_FALSE(flag.copied);
        EXPECT_FALSE(flag.moved);
        EXPECT_FALSE(flag.destroyed);
    }

    TEST(Capsule, ManualCopyValue)
    {
        // put a random value into capsule
        const capsule cap(0);

        EXPECT_EQ(cap.use_count(), 1);

        // copy the capsule, do not borrow the holder
        const capsule cap2(cap.holder, false);

        EXPECT_EQ(cap.use_count(), 2);
        EXPECT_EQ(cap2.use_count(), 2);
    }

    TEST(Capsule, ManualMoveValue)
    {
        // put a random value into capsule
        capsule cap(0);

        EXPECT_EQ(cap.use_count(), 1);

        capsule::interface* holder = cap.release();

        // copy the capsule, do not borrow the holder
        const capsule cap2(holder, true);

        EXPECT_EQ(cap.use_count(), 0);
        EXPECT_EQ(cap2.use_count(), 1);
    }

    TEST(Capsule, BorrowNullptr)
    {
        // Borrow nullptr should not crash.
        const capsule cap(nullptr, true);

        EXPECT_EQ(cap.use_count(), 0);
    }

    TEST(Capsule, NotBorrowNullptr)
    {
        // Not borrowing nullptr should not crash.
        const capsule cap(nullptr, false);

        EXPECT_EQ(cap.use_count(), 0);
    }

    TEST(Capsule, ManagedValue)
    {
        auto managed_value = std::make_shared<int>(0);
        EXPECT_EQ(managed_value.use_count(), 1);

        // capsule does not copy lvalue by default.
        // object copy needs to be explicitly requested.
        capsule cap{ copy(managed_value) };
        EXPECT_EQ(cap.use_count(), 1);
        EXPECT_EQ(managed_value.use_count(), 2);

        capsule cap2 = cap;
        EXPECT_EQ(cap.use_count(), 2);
        EXPECT_EQ(cap2.use_count(), 2);
        // New capsule does not copy the object.
        EXPECT_EQ(managed_value.use_count(), 2);

        cap.reset();
        EXPECT_EQ(cap.use_count(), 0);

        cap2.reset();
        EXPECT_EQ(cap2.use_count(), 0);

        EXPECT_EQ(managed_value.use_count(), 1);
    }

    struct CapsuleHolder
    {
        emu::capsule cap;

        emu::capsule& capsule() { return cap; }
    };

    TEST(Capsule, CapsuleHolder)
    {
        // Create a CapsuleHolder with a capsule that holder a single int.
        CapsuleHolder data{ emu::capsule(0) };
        EXPECT_EQ(data.capsule().use_count(), 1);

        // Create a new capsule from the CapsuleHolder. Capsule detect that CapsuleHolder hold a capsule and use it.
        const emu::capsule cap2( data );
        EXPECT_EQ(data.capsule().use_count(), 2);
        EXPECT_EQ(cap2.use_count(), 2);
        EXPECT_EQ(data.capsule().holder, cap2.holder);
    }

    struct CapsuleDerived : std::span<int>, capsule
    {
        using base = std::span<int>;

        CapsuleDerived(std::vector<int> v)
            : base(v)
            , capsule(std::move(v))
        {}
    };

    TEST(Capsule, CapsuleDerived)
    {
        CapsuleDerived cap1(std::vector<int>{1, 2, 3});
        EXPECT_EQ(cap1.use_count(), 1);
        EXPECT_EQ(cap1.size(), 3);

        // cap2 shares the same object
        // NOLINTNEXTLINE(cppcoreguidelines-slicing) - I know what I'm doing
        const capsule cap2(cap1);
        EXPECT_EQ(cap1.use_count(), 2);

        // cap3 stole the object from cap1
        const capsule cap3 = std::move(cap1);
        EXPECT_EQ(cap3.use_count(), 2);
    }

    TEST(Capsule, Scoped)
    {
        int called_nb = 0;
        scoped incr_at_destruction([&]{ called_nb++; });

        capsule cap{ std::move(incr_at_destruction) };

        EXPECT_EQ(called_nb, 0);

        cap.reset();

        EXPECT_EQ(called_nb, 1);
    }

    TEST(Capsule, MakeCapsule)
    {
        emu::capsule cap;

        auto& array = cap.emplace<std::array<int, 3>>();

        EXPECT_EQ(cap.use_count(), 1);
        EXPECT_EQ(array.size(), 3);
    }

    TEST(Capsule, MakeCapsuleNoCopy)
    {
        emu_test::SpyAddress *snitch = nullptr;

        {
            emu::capsule cap;

            auto& sa = cap.emplace<emu_test::SpyAddress>(&snitch);

            EXPECT_EQ(cap.use_count(), 1);
            EXPECT_EQ(snitch, &sa) << "The returned ref should have same address than the one snitched by SpyAddress constructor";
        }

        EXPECT_EQ(snitch, nullptr) << "The SpyAddress instance is no more, it sould have snitched one last time and set snitch to nullptr";

    }

    // -------------------------------------------------------------------------
    // Move constructor / move assignment
    // -------------------------------------------------------------------------

    TEST(Capsule, MoveConstructorLeavesSourceEmpty)
    {
        capsule src(42);
        EXPECT_EQ(src.use_count(), 1);

        capsule dst(std::move(src));

        EXPECT_EQ(dst.use_count(), 1);
        EXPECT_EQ(src.use_count(), 0);
        EXPECT_FALSE(src);
    }

    TEST(Capsule, MoveAssignment)
    {
        capsule src(42);
        capsule dst;

        dst = std::move(src);

        EXPECT_EQ(dst.use_count(), 1);
        EXPECT_EQ(src.use_count(), 0);
        EXPECT_FALSE(src);
    }

    TEST(Capsule, MoveAssignmentDestroysExistingObject)
    {
        emu_test::spy_flag flag;
        capsule dst;
        dst.emplace<emu_test::Spy>(&flag);

        capsule src(42);
        dst = std::move(src);

        EXPECT_TRUE(flag.destroyed);
        EXPECT_EQ(dst.use_count(), 1);
        EXPECT_EQ(src.use_count(), 0);
    }

    // -------------------------------------------------------------------------
    // Copy assignment
    // -------------------------------------------------------------------------

    TEST(Capsule, CopyAssignment)
    {
        capsule src(42);
        capsule dst;

        dst = src;

        EXPECT_EQ(src.use_count(), 2);
        EXPECT_EQ(dst.use_count(), 2);
    }

    TEST(Capsule, CopyAssignmentDestroysExistingObject)
    {
        emu_test::spy_flag flag;
        capsule dst;
        dst.emplace<emu_test::Spy>(&flag);

        capsule src(42);
        dst = src;

        EXPECT_TRUE(flag.destroyed);
        EXPECT_EQ(src.use_count(), 2);
        EXPECT_EQ(dst.use_count(), 2);
    }

    // -------------------------------------------------------------------------
    // operator bool
    // -------------------------------------------------------------------------

    TEST(Capsule, OperatorBool)
    {
        capsule empty;
        EXPECT_FALSE(empty);

        capsule non_empty(42);
        EXPECT_TRUE(non_empty);

        non_empty.reset();
        EXPECT_FALSE(non_empty);
    }

    // -------------------------------------------------------------------------
    // std::hash
    // -------------------------------------------------------------------------

    TEST(Capsule, Hash)
    {
        std::hash<capsule> hasher;

        // Two empty capsules hash identically (both hold nullptr).
        capsule e1, e2;
        EXPECT_EQ(hasher(e1), hasher(e2));

        // Two capsules sharing the same holder hash identically.
        capsule c1(42);
        capsule c2 = c1;
        EXPECT_EQ(hasher(c1), hasher(c2));

        // Non-empty and empty capsules hash differently.
        EXPECT_NE(hasher(e1), hasher(c1));
    }

    // -------------------------------------------------------------------------
    // swap
    // -------------------------------------------------------------------------

    TEST(Capsule, Swap)
    {
        capsule c1(1);
        capsule c2(2);

        auto* holder1 = c1.holder;
        auto* holder2 = c2.holder;

        swap(c1, c2);

        EXPECT_EQ(c1.holder, holder2);
        EXPECT_EQ(c2.holder, holder1);
        // Reference counts must be unchanged by the swap.
        EXPECT_EQ(c1.use_count(), 1);
        EXPECT_EQ(c2.use_count(), 1);
    }

    // -------------------------------------------------------------------------
    // operator<=> / equality
    // -------------------------------------------------------------------------

    TEST(Capsule, EqualityAndOrdering)
    {
        capsule c1(42);
        capsule c2 = c1;   // shares the same holder
        capsule c3(42);    // independent allocation

        EXPECT_EQ(c1, c2);
        EXPECT_NE(c1, c3);

        capsule empty1, empty2;
        EXPECT_EQ(empty1, empty2);
    }

    // -------------------------------------------------------------------------
    // emplace on non-empty capsule
    // -------------------------------------------------------------------------

    TEST(Capsule, EmplaceOnNonEmptyCapsule)
    {
        emu_test::spy_flag flag;
        capsule cap;
        cap.emplace<emu_test::Spy>(&flag);

        EXPECT_FALSE(flag.destroyed);

        // emplace must destroy the existing object before constructing the new one.
        cap.emplace<int>(0);

        EXPECT_TRUE(flag.destroyed);
        EXPECT_EQ(cap.use_count(), 1);
    }

    // -------------------------------------------------------------------------
    // make_capsule_and_keep_addr
    // -------------------------------------------------------------------------

    TEST(Capsule, MakeCapsuleAndKeepAddr)
    {
        emu_test::SpyAddress* snitch = nullptr;

        {
            auto [cap, ptr] = emu::make_capsule_and_keep_addr<emu_test::SpyAddress>(&snitch);

            EXPECT_NE(ptr, nullptr);
            EXPECT_EQ(snitch, ptr);       // SpyAddress ctor writes this → *snitch
            EXPECT_EQ(cap.use_count(), 1);
        }

        // Capsule destroyed → SpyAddress dtor wrote nullptr → *snitch
        EXPECT_EQ(snitch, nullptr);
    }

    // -------------------------------------------------------------------------
    // manual_hold static method
    // -------------------------------------------------------------------------

    TEST(Capsule, ManualHold)
    {
        capsule cap(42);
        EXPECT_EQ(cap.use_count(), 1);

        capsule::manual_hold(cap.holder);
        EXPECT_EQ(cap.use_count(), 2);

        // Restore balance so the capsule destructor doesn't leak.
        capsule::manual_release(cap.holder);
        EXPECT_EQ(cap.use_count(), 1);
    }

    // -------------------------------------------------------------------------
    // capsule_from_range
    // -------------------------------------------------------------------------

    TEST(Capsule, CapsuleFromRange_Rvalue)
    {
        // An rvalue relocatable_owning_range is moved into the capsule.
        capsule cap = emu::capsule_from_range(RelocatableRange{1, 2, 3});

        EXPECT_TRUE(cap);
        EXPECT_EQ(cap.use_count(), 1);
    }

    TEST(Capsule, CapsuleFromRange_Lvalue)
    {
        // An lvalue relocatable_owning_range is copied; the original must be intact.
        RelocatableRange r{1, 2, 3};
        capsule cap = emu::capsule_from_range(r);

        EXPECT_TRUE(cap);
        EXPECT_EQ(cap.use_count(), 1);
        EXPECT_EQ(r.size(), 3);
    }

    TEST(Capsule, CapsuleFromRange_NonRelocatable)
    {
        // std::array has enable_relocatable_owning_range = false → empty capsule.
        std::array<int, 3> arr{1, 2, 3};
        capsule cap = emu::capsule_from_range(arr);

        EXPECT_FALSE(cap);
    }

} // namespace

// NOLINTEND(performance-*)
