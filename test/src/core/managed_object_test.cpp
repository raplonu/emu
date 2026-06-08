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

    static std::shared_ptr<ManagedSpy> open(std::string_view name) {
        return get(name);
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

} // namespace
