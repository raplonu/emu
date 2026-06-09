#include <gtest/gtest.h>

#include <emu/scoped.hpp>

#include <sstream>

namespace
{
    struct resource_t {
        bool open;
    };

    resource_t open_resource() {
        return {true};
    }

    void close_resource(resource_t& x) {
        x.open = false;
    }

    struct Closer{
        void operator()(resource_t& x) const {
            close_resource(x);
        }
    };

    /// This is the canonical example of scoped_t as a RAII resource owner.
    TEST(scoped_test, free_resource) {
        using namespace emu;
        resource_t r = open_resource();
        {
            auto s = scoped(std::ref(r), close_resource);
            EXPECT_TRUE(r.open);
        }
        EXPECT_FALSE(r.open);
    }

    /// This is the canonical example of scoped_t as a RAII resource owner.
    TEST(scoped_test, dont_free_resource) {
        using namespace emu;
        resource_t r = open_resource();
        {
            auto s = scoped(std::ref(r), close_resource, false);
            EXPECT_TRUE(r.open);
        }
        EXPECT_TRUE(r.open);
    }

    /// Here, scoped_t is used not to free a resource, but to restore an initial state.
    /// We want to restore the io flags on scope exit.
    TEST(scoped_test, restore_state) {
        using namespace emu;
        using namespace std;
        ostringstream ss;
        ss.setf(ios::dec);
        {
            // setf() returns the old flags and we store them in the scoped_t object.
            // The lambda will set them again.
            auto s = scoped(ss.setf(ios::hex, ios::basefield), [&](ios::fmtflags previous) {
            ss.setf(previous, ios::basefield);
            });
            ss << 255;
            EXPECT_EQ("ff", ss.str());
        }
        ss.str("");
        ss << 255;
        EXPECT_EQ("255", ss.str());
    }

    /// Sometimes, we don't have a value and just want something to be done on
    /// scope exit.
    TEST(scoped_test, scoped_void) {
        using namespace emu;
        using namespace std;
        ostringstream ss;
        {
            auto s = scoped([&]{ss << "out of scope";});
            ss << "in scope - ";
            EXPECT_EQ("in scope - ", ss.str());
        }
        EXPECT_EQ("in scope - out of scope", ss.str());
    }

    TEST(scoped_test, scoped_assign)
    {
        bool b = true;
        int i = 0;

        {
            EMU_ASSIGN_FOR_CURRENT_SCOPE(b, false);
            EMU_ASSIGN_FOR_CURRENT_SCOPE(i, 42);

            EXPECT_FALSE(b);
            EXPECT_EQ(i, 42);
        }

        EXPECT_TRUE(b);
        EXPECT_EQ(i, 0);
    }

    TEST(scoped_test, scoped_exit)
    {
        bool b = false;
        int i = 42;

        {
            EMU_INVOKE_AT_SCOPE_EXIT([&b]{ b = true; });
            EMU_INVOKE_AT_SCOPE_EXIT([&i]{ i = 0; });

            EXPECT_FALSE(b);
            EXPECT_EQ(i, 42);
        }

        EXPECT_TRUE(b);
        EXPECT_EQ(i, 0);
    }

    TEST(scoped_test, move_constructor_transfers_ownership)
    {
        using namespace emu;
        resource_t r = open_resource();
        {
            auto s1 = scoped(std::ref(r), close_resource);
            EXPECT_TRUE(s1.owning());

            auto s2 = std::move(s1);
            EXPECT_FALSE(s1.owning());
            EXPECT_TRUE(s2.owning());
            EXPECT_TRUE(r.open);
        }
        EXPECT_FALSE(r.open);
    }

    TEST(scoped_test, move_assignment_transfers_ownership)
    {
        using namespace emu;
        resource_t r1 = open_resource();
        resource_t r2 = open_resource();

        auto s1 = scoped(std::ref(r1), close_resource);
        auto s2 = scoped(std::ref(r2), close_resource);

        s1 = std::move(s2);

        // s1 taking ownership of r2 must have invoked its old cleanup on r1
        EXPECT_FALSE(r1.open);
        EXPECT_TRUE(r2.open);
        EXPECT_TRUE(s1.owning());
        EXPECT_FALSE(s2.owning());
    }

    TEST(scoped_test, release_prevents_cleanup)
    {
        using namespace emu;
        resource_t r = open_resource();
        {
            auto s = scoped(std::ref(r), close_resource);
            EXPECT_TRUE(s.owning());
            s.release();
            EXPECT_FALSE(s.owning());
        }
        EXPECT_TRUE(r.open);
    }

    TEST(scoped_test, reset_invokes_old_and_takes_new)
    {
        using namespace emu;
        resource_t r1 = open_resource();
        resource_t r2 = open_resource();

        auto s = scoped(std::ref(r1), close_resource);
        s.reset(std::ref(r2));

        EXPECT_FALSE(r1.open);
        EXPECT_TRUE(r2.open);
        EXPECT_TRUE(s.owning());
    }

    TEST(scoped_test, owning_flag)
    {
        using namespace emu;
        resource_t r = open_resource();
        auto s_owned    = scoped(std::ref(r), close_resource, true);
        auto s_nonowned = scoped(std::ref(r), close_resource, false);
        EXPECT_TRUE(s_owned.owning());
        EXPECT_FALSE(s_nonowned.owning());
        s_nonowned.release(); // no-op, already false
    }

    TEST(scoped_test, value_accessor)
    {
        using namespace emu;
        resource_t r = open_resource();
        auto s = scoped(std::ref(r), close_resource);
        EXPECT_TRUE(s.value().get().open);
        EXPECT_TRUE((*s).get().open);
    }

    TEST(scoped_test, scoped_ptr_deletes_on_exit)
    {
        using namespace emu;
        bool destroyed = false;
        struct Tracked {
            bool* flag;
            ~Tracked() { *flag = true; }
        };
        {
            scoped_ptr<Tracked> sp(new Tracked{&destroyed});
            EXPECT_FALSE(destroyed);
        }
        EXPECT_TRUE(destroyed);
    }

    TEST(scoped_test, scoped_void_release)
    {
        using namespace emu;
        bool called = false;
        {
            auto s = scoped([&]{ called = true; });
            s.release();
        }
        EXPECT_FALSE(called);
    }

    TEST(scoped_test, scoped_void_reset)
    {
        using namespace emu;
        int count = 0;
        {
            auto s = scoped([&]{ ++count; });
            s.reset();   // invokes immediately and re-arms
            EXPECT_EQ(count, 1);
        }
        EXPECT_EQ(count, 2);
    }

    TEST(scoped_test, assign_at_scope_exit)
    {
        int x = 0;
        {
            EMU_ASSIGN_AT_SCOPE_EXIT(x, 99);
            EXPECT_EQ(x, 0);
        }
        EXPECT_EQ(x, 99);
    }

} // namespace
