#include <gtest/gtest.h>
#include <test_utility/spy.hpp>

#include <emu/managed_object.hpp>

#include <string_view>

using namespace emu_test;

class ManagedSpy : public emu::managed_object<std::string, ManagedSpy>
{

    using base_t = emu::managed_object<std::string, ManagedSpy>;
    friend base_t;

    Spy spy;
protected:
    ManagedSpy(spy_flag *flag) : spy(flag) {}

public:

    static std::shared_ptr<ManagedSpy> create(std::string name, spy_flag *flag) {
        return try_emplace(std::move(name), flag).first;
    }

    static pair_t create_pair(std::string name, spy_flag *flag) {
        return try_emplace(std::move(name), flag);
    }

    static std::shared_ptr<ManagedSpy> open(std::string_view name) {
        return get(name);
    }

    static auto create_exclusive(std::string name, spy_flag *flag) {
        return emplace_or_error(std::move(name), flag);
    }

    static std::shared_ptr<ManagedSpy> create_or_throw(std::string name, spy_flag *flag) {
        return emplace_or_throw(std::move(name), flag);
    }

};

struct managed_base : protected emu::managed_object<std::string, managed_base>
{
    using base_t = emu::managed_object<std::string, managed_base>;
    using base_t::s_value_type;

    static auto create_1() -> s_value_type;

    static auto create_2() -> s_value_type;

    virtual ~managed_base() = default;

    virtual int value() const = 0;
};

struct managed_derived_1 : public managed_base
{
    int value() const override { return 1; }
};

struct managed_derived_2 : public managed_base
{
    int value() const override { return 2; }
};

auto managed_base::create_1() -> s_value_type{
    return base_t::try_emplace_invoke("derived_1", []() -> managed_base* {
        return new managed_derived_1();
    }).first;
}

auto managed_base::create_2() -> s_value_type{
    return base_t::try_emplace_invoke("derived_2", []() -> managed_base* {
        return new managed_derived_2();
    }).first;
}


namespace
{
    TEST(ManagedObject, Lifetime)
    {
        spy_flag flag;

        auto sp1 = ManagedSpy::create("sp1", &flag);
        auto sp2 = ManagedSpy::open("sp1");

        EXPECT_EQ(sp1, sp2);

        EXPECT_FALSE(flag.copied) << "Should never be copied";
        EXPECT_FALSE(flag.moved) << "Should never be moved";
        EXPECT_FALSE(flag.destroyed) << "Shoule not be destroyed yet";

        sp1.reset();

        EXPECT_FALSE(flag.destroyed);

        sp2.reset();

        EXPECT_TRUE(flag.destroyed);

        auto sp3 = ManagedSpy::open("sp3");

        EXPECT_FALSE(sp3);
    }

    TEST(ManagedObject, SharedFromThis)
    {
        spy_flag flag;

        std::shared_ptr<ManagedSpy> sp1;
        {
            auto sp2 = ManagedSpy::create("sp1", &flag);

            sp1 = sp2->getptr();

            EXPECT_EQ(sp1, sp2);
        }

        EXPECT_FALSE(flag.copied) << "Should never be copied";
        EXPECT_FALSE(flag.moved) << "Should never be moved";
        EXPECT_FALSE(flag.destroyed) << "Shoule not be destroyed yet";

        sp1.reset();

        EXPECT_TRUE(flag.destroyed);
    }

    TEST(ManagedObject, Polymorphic)
    {
        auto mb1 = managed_base::create_1();
        auto mb2 = managed_base::create_2();

        EXPECT_EQ(mb1->value(), 1);
        EXPECT_EQ(mb2->value(), 2);
    }

    TEST(ManagedObject, TryEmplaceReturnsFalseForDuplicate)
    {
        spy_flag flag;
        auto [ptr1, inserted1] = ManagedSpy::create_pair("dup_key", &flag);
        ASSERT_TRUE(ptr1);
        EXPECT_TRUE(inserted1);

        auto [ptr2, inserted2] = ManagedSpy::create_pair("dup_key", &flag);
        EXPECT_FALSE(inserted2);
        EXPECT_EQ(ptr1, ptr2) << "Should return the same shared_ptr";
    }

    TEST(ManagedObject, RecreateAfterDestruction)
    {
        spy_flag flag;
        {
            auto sp = ManagedSpy::create("reuse_key", &flag);
            ASSERT_TRUE(sp);
        }
        EXPECT_TRUE(flag.destroyed);

        spy_flag flag2;
        auto sp2 = ManagedSpy::create("reuse_key", &flag2);
        EXPECT_TRUE(sp2);
    }

    TEST(ManagedObject, EmplaceOrErrorSucceeds)
    {
        spy_flag flag;
        auto res = ManagedSpy::create_exclusive("exclusive_key", &flag);
        ASSERT_TRUE(res.has_value());
        EXPECT_TRUE(*res);
    }

    TEST(ManagedObject, EmplaceOrErrorFailsOnDuplicate)
    {
        spy_flag flag;
        auto res1 = ManagedSpy::create_exclusive("exclusive_dup", &flag);
        ASSERT_TRUE(res1.has_value());

        spy_flag flag2;
        auto res2 = ManagedSpy::create_exclusive("exclusive_dup", &flag2);
        EXPECT_FALSE(res2.has_value());
        EXPECT_EQ(res2.error(), emu::errc::managed_object_already_exists);
    }

    TEST(ManagedObject, EmplaceOrThrowSucceeds)
    {
        spy_flag flag;
        auto sp = ManagedSpy::create_or_throw("throw_key", &flag);
        EXPECT_TRUE(sp);
    }

    TEST(ManagedObject, EmplaceOrThrowThrowsOnDuplicate)
    {
        spy_flag flag;
        auto sp = ManagedSpy::create_or_throw("throw_dup", &flag);
        ASSERT_TRUE(sp);

        spy_flag flag2;
        EXPECT_THROW(ManagedSpy::create_or_throw("throw_dup", &flag2), std::exception);
    }

} // namespace
