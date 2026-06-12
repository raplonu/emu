#include <gtest/gtest.h>

#include <emu/tensor_traits.hpp>

#include <span>
#include <vector>
#include <array>
#include <list>

using namespace emu;

namespace
{

    // -------------------------------------------------------------------------
    // cpts::tensor concept
    // -------------------------------------------------------------------------

    // These tests are not relevent anymore since capsule accept type with value semantics like shared_ptr.
    TEST(TensorTraits, ConceptTest)
    {
        static_assert(not cpts::tensor<int>);
        static_assert(not cpts::tensor<int*>);
        static_assert(not cpts::tensor<int&>);

        static_assert(cpts::tensor<      std::span<      int>  >);
        static_assert(cpts::tensor<      std::span<const int>  >);
        static_assert(cpts::tensor<const std::span<      int>  >);
        static_assert(cpts::tensor<const std::span<const int>  >);
        static_assert(cpts::tensor<const std::span<      int>& >);
        static_assert(cpts::tensor<const std::span<const int>& >);
        static_assert(cpts::tensor<      std::span<      int>&&>);
        static_assert(cpts::tensor<      std::span<const int>&&>);

        static_assert(cpts::tensor<      emu::mdspan_2d<      int>  >);
        static_assert(cpts::tensor<      emu::mdspan_2d<const int>  >);
        static_assert(cpts::tensor<const emu::mdspan_2d<      int>  >);
        static_assert(cpts::tensor<const emu::mdspan_2d<const int>  >);
        static_assert(cpts::tensor<const emu::mdspan_2d<      int>& >);
        static_assert(cpts::tensor<const emu::mdspan_2d<const int>& >);
        static_assert(cpts::tensor<      emu::mdspan_2d<      int>&&>);
        static_assert(cpts::tensor<      emu::mdspan_2d<const int>&&>);

        static_assert(cpts::tensor<      std::vector<int>  >);
        static_assert(cpts::tensor<const std::vector<int>  >);
        static_assert(cpts::tensor<const std::vector<int>& >);
        static_assert(cpts::tensor<      std::vector<int>&&>);

        static_assert(cpts::tensor<      std::array<int, 3>  >);
        static_assert(cpts::tensor<const std::array<int, 3>  >);
        static_assert(cpts::tensor<const std::array<int, 3>& >);
        static_assert(cpts::tensor<      std::array<int, 3>&&>);

    }

    // -------------------------------------------------------------------------
    // Rank
    // -------------------------------------------------------------------------

    TEST(TensorTraits, RankTest)
    {
        static_assert(emu::tensor_traits<std::span<int>>::rank == 1);
        static_assert(emu::tensor_traits<std::span<const int>>::rank == 1);
        static_assert(emu::tensor_traits<const std::span<int>>::rank == 1);
        static_assert(emu::tensor_traits<const std::span<const int>>::rank == 1);
        static_assert(emu::tensor_traits<const std::span<int>&>::rank == 1);
        static_assert(emu::tensor_traits<const std::span<const int>&>::rank == 1);
        static_assert(emu::tensor_traits<std::span<int>&&>::rank == 1);
        static_assert(emu::tensor_traits<std::span<const int>&&>::rank == 1);

        static_assert(emu::tensor_traits<emu::mdspan_2d<int>>::rank == 2);
        static_assert(emu::tensor_traits<emu::mdspan_2d<const int>>::rank == 2);
        static_assert(emu::tensor_traits<const emu::mdspan_2d<int>>::rank == 2);
        static_assert(emu::tensor_traits<const emu::mdspan_2d<const int>>::rank == 2);
        static_assert(emu::tensor_traits<const emu::mdspan_2d<int>&>::rank == 2);
        static_assert(emu::tensor_traits<const emu::mdspan_2d<const int>&>::rank == 2);
        static_assert(emu::tensor_traits<emu::mdspan_2d<int>&&>::rank == 2);
        static_assert(emu::tensor_traits<emu::mdspan_2d<const int>&&>::rank == 2);

        static_assert(emu::tensor_traits<std::vector<int>>::rank == 1);
        static_assert(emu::tensor_traits<const std::vector<int>>::rank == 1);
        static_assert(emu::tensor_traits<const std::vector<int>&>::rank == 1);
        static_assert(emu::tensor_traits<std::vector<int>&&>::rank == 1);

        static_assert(emu::tensor_traits<std::array<int, 3>>::rank == 1);
        static_assert(emu::tensor_traits<const std::array<int, 3>>::rank == 1);
        static_assert(emu::tensor_traits<const std::array<int, 3>&>::rank == 1);
        static_assert(emu::tensor_traits<std::array<int, 3>&&>::rank == 1);

    }

    // -------------------------------------------------------------------------
    // data_handle_type
    // -------------------------------------------------------------------------

    TEST(TensorTraits, DataHandleTypeTest)
    {
        static_assert(std::same_as<typename emu::tensor_traits<std::span<int>>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<std::span<const int>>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::span<int>>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::span<const int>>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::span<int>&>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::span<const int>&>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<std::span<int>&&>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<std::span<const int>&&>::data_handle_type, const int*>);

        static_assert(std::same_as<typename emu::tensor_traits<emu::mdspan_2d<int>>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<emu::mdspan_2d<const int>>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const emu::mdspan_2d<int>>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const emu::mdspan_2d<const int>>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const emu::mdspan_2d<int>&>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const emu::mdspan_2d<const int>&>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<emu::mdspan_2d<int>&&>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<emu::mdspan_2d<const int>&&>::data_handle_type, const int*>);

        static_assert(std::same_as<typename emu::tensor_traits<std::vector<int>>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::vector<int>>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::vector<int>&>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<std::vector<int>&&>::data_handle_type, int*>);

        static_assert(std::same_as<typename emu::tensor_traits<std::array<int, 3>>::data_handle_type, int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::array<int, 3>>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<const std::array<int, 3>&>::data_handle_type, const int*>);
        static_assert(std::same_as<typename emu::tensor_traits<std::array<int, 3>&&>::data_handle_type, int*>);

    }

    // -------------------------------------------------------------------------
    // required_span_size() free function
    // -------------------------------------------------------------------------

    TEST(TensorTraits, RequiredSpanSize)
    {
        using emu::required_span_size;

        // Rank 0 (no extents): a single scalar element.
        EXPECT_EQ(required_span_size({}), 1u);

        // Without strides: the product of the extents (fully packed layout).
        EXPECT_EQ(required_span_size(std::array<size_t, 3>{2, 3, 4}), 24u);
        EXPECT_EQ(required_span_size(std::array<size_t, 2>{0, 5}), 0u);

        // With strides: 1 + sum((extent[i] - 1) * stride[i]).
        const std::array<size_t, 2> extents{2, 3};

        // Row-major, fully packed: matches the strideless product above.
        EXPECT_EQ(required_span_size(extents, std::array<size_t, 2>{3, 1}), 6u);

        // Row-major with row padding: the last row only needs 3 of its 4 slots.
        EXPECT_EQ(required_span_size(extents, std::array<size_t, 2>{4, 1}), 7u);
    }

    // -------------------------------------------------------------------------
    // Non-contiguous ranges are not tensors
    // -------------------------------------------------------------------------

    TEST(TensorTraits, NonContiguousRangeNotTensor)
    {
        static_assert(not cpts::tensor<std::list<int>>);
        static_assert(not cpts::tensor<std::list<int>&>);
    }

    // -------------------------------------------------------------------------
    // Associated type aliases
    // -------------------------------------------------------------------------

    TEST(TensorTraits, TypeAliasesRange)
    {
        using traits = emu::tensor_traits<std::span<int>>;
        static_assert(std::same_as<typename traits::element_type,   int>);
        static_assert(std::same_as<typename traits::value_type,     int>);
        static_assert(std::same_as<typename traits::extents_type,   emu::dims<1>>);
        static_assert(std::same_as<typename traits::layout_type,    emu::layout_right>);
        static_assert(std::same_as<typename traits::accessor_type,  emu::default_accessor<int>>);
        static_assert(std::same_as<typename traits::data_handle_type, int*>);
        static_assert(std::same_as<typename traits::reference,      int&>);
        static_assert(std::same_as<typename traits::index_type,     size_t>);
        static_assert(std::same_as<typename traits::size_type,      size_t>);
        static_assert(std::same_as<typename traits::rank_type,      size_t>);

        // element_type tracks the reference type of the range, not the outer const
        using const_traits = emu::tensor_traits<std::span<const int>>;
        static_assert(std::same_as<typename const_traits::element_type,  const int>);
        static_assert(std::same_as<typename const_traits::accessor_type, emu::default_accessor<const int>>);
    }

    TEST(TensorTraits, TypeAliasesMdspan)
    {
        using traits = emu::tensor_traits<emu::mdspan_2d<float>>;
        static_assert(std::same_as<typename traits::element_type,     float>);
        static_assert(std::same_as<typename traits::value_type,       float>);
        static_assert(std::same_as<typename traits::extents_type,     emu::d2>);
        static_assert(std::same_as<typename traits::layout_type,      emu::layout_right>);
        static_assert(std::same_as<typename traits::accessor_type,    emu::default_accessor<float>>);
        static_assert(std::same_as<typename traits::data_handle_type, float*>);
        static_assert(std::same_as<typename traits::reference,        float&>);

        using const_traits = emu::tensor_traits<emu::mdspan_2d<const float>>;
        static_assert(std::same_as<typename const_traits::element_type,     const float>);
        static_assert(std::same_as<typename const_traits::data_handle_type, const float*>);
    }

    // -------------------------------------------------------------------------
    // Runtime member functions — Range specialization
    // -------------------------------------------------------------------------

    TEST(TensorTraits, MemberFunctionsRange)
    {
        std::array<int, 4> arr{10, 20, 30, 40};
        std::span<int> s{arr};
        using traits = emu::tensor_traits<std::span<int>>;

        EXPECT_EQ(traits::data_handle(s), arr.data());
        EXPECT_EQ(traits::size(s), 4u);
        EXPECT_FALSE(traits::is_empty(s));
        EXPECT_EQ(traits::extent(s, 0), 4u);
        EXPECT_EQ(traits::stride(s, 0), 1u);
        EXPECT_EQ(traits::required_span_size(s), 4u);

        EXPECT_TRUE(traits::is_unique(s));
        EXPECT_TRUE(traits::is_exhaustive(s));
        EXPECT_TRUE(traits::is_strided(s));
        EXPECT_TRUE(traits::is_always_unique(s));
        EXPECT_TRUE(traits::is_always_exhaustive(s));
        EXPECT_TRUE(traits::is_always_strided(s));

        EXPECT_EQ(traits::mapping(s).extents().extent(0), 4u);
        static_assert(std::same_as<decltype(traits::accessor(s)), emu::default_accessor<int>>);
    }

    TEST(TensorTraits, MemberFunctionsRangeEmpty)
    {
        std::span<int> empty{};
        using traits = emu::tensor_traits<std::span<int>>;

        EXPECT_EQ(traits::size(empty), 0u);
        EXPECT_TRUE(traits::is_empty(empty));
        EXPECT_EQ(traits::required_span_size(empty), 0u);
        EXPECT_EQ(traits::extent(empty, 0), 0u);
    }

    // -------------------------------------------------------------------------
    // Runtime member functions — mdspan specialization
    // -------------------------------------------------------------------------

    TEST(TensorTraits, MemberFunctionsMdspan)
    {
        std::array<int, 6> data{1, 2, 3, 4, 5, 6};
        emu::mdspan_2d<int> ms{data.data(), 2, 3};
        using traits = emu::tensor_traits<emu::mdspan_2d<int>>;

        EXPECT_EQ(traits::data_handle(ms), data.data());
        EXPECT_EQ(traits::size(ms), 6u);
        EXPECT_FALSE(traits::is_empty(ms));
        EXPECT_EQ(traits::extent(ms, 0), 2u);
        EXPECT_EQ(traits::extent(ms, 1), 3u);
        EXPECT_EQ(traits::stride(ms, 0), 3u);  // row-major: row stride == ncols
        EXPECT_EQ(traits::stride(ms, 1), 1u);
        EXPECT_EQ(traits::required_span_size(ms), 6u);

        EXPECT_TRUE(traits::is_unique(ms));
        EXPECT_TRUE(traits::is_exhaustive(ms));
        EXPECT_TRUE(traits::is_strided(ms));
        EXPECT_TRUE(traits::is_always_unique(ms));
        EXPECT_TRUE(traits::is_always_exhaustive(ms));
        EXPECT_TRUE(traits::is_always_strided(ms));

        EXPECT_EQ(traits::mapping(ms).extents().extent(0), 2u);
        static_assert(std::same_as<decltype(traits::accessor(ms)), const emu::default_accessor<int>&>);
    }

    // -------------------------------------------------------------------------
    // Strided (non-exhaustive) layout
    // -------------------------------------------------------------------------

    TEST(TensorTraits, StridedMdspan)
    {
        // 2x3 view into a 2x4 buffer (one element of padding at the end of each row)
        std::array<int, 8> data{1, 2, 3, 0, 5, 6, 7, 0};
        emu::layout_stride::mapping<emu::d2> mapping{emu::d2{2, 3}, std::array<std::size_t, 2>{4, 1}};
        emu::mdspan<int, emu::d2, emu::layout_stride> ms{data.data(), mapping};
        using traits = emu::tensor_traits<decltype(ms)>;

        EXPECT_EQ(traits::extent(ms, 0), 2u);
        EXPECT_EQ(traits::extent(ms, 1), 3u);
        EXPECT_EQ(traits::stride(ms, 0), 4u);
        EXPECT_EQ(traits::stride(ms, 1), 1u);
        EXPECT_EQ(traits::required_span_size(ms), 7u);  // 1 + 1*4 + 2*1

        EXPECT_TRUE(traits::is_unique(ms));
        EXPECT_FALSE(traits::is_exhaustive(ms));
        EXPECT_TRUE(traits::is_strided(ms));
        EXPECT_FALSE(traits::is_always_exhaustive(ms));
    }

    // -------------------------------------------------------------------------
    // as_tensor()
    // -------------------------------------------------------------------------

    TEST(TensorTraits, AsTensorRange)
    {
        std::array<int, 3> arr{1, 2, 3};
        std::span<int> s{arr};
        auto ms = emu::as_tensor(s);

        static_assert(emu::cpts::mdspan<decltype(ms)>);
        static_assert(emu::tensor_traits<decltype(ms)>::rank == 1);
        EXPECT_EQ(ms.data_handle(), arr.data());
        EXPECT_EQ(ms.extent(0), 3u);
    }

    TEST(TensorTraits, AsTensorMdspanPassthrough)
    {
        std::array<float, 6> data{1, 2, 3, 4, 5, 6};
        emu::mdspan_2d<float> ms{data.data(), 2, 3};
        auto result = emu::as_tensor(ms);

        static_assert(std::same_as<decltype(result), emu::mdspan_2d<float>>);
        EXPECT_EQ(result.data_handle(), data.data());
        EXPECT_EQ(result.extent(0), 2u);
        EXPECT_EQ(result.extent(1), 3u);
    }

    struct HasAsTensor {
        std::array<int, 3> data{7, 8, 9};
        auto as_tensor() const { return emu::mdspan<const int, emu::d1>{data.data(), 3}; }
    };

    TEST(TensorTraits, AsTensorCustomMethod)
    {
        HasAsTensor h;
        auto ms = emu::as_tensor(h);

        static_assert(emu::cpts::mdspan<decltype(ms)>);
        EXPECT_EQ(ms.extent(0), 3u);
        EXPECT_EQ(ms.data_handle()[0], 7);
        EXPECT_EQ(ms.data_handle()[1], 8);
        EXPECT_EQ(ms.data_handle()[2], 9);
    }

    // -------------------------------------------------------------------------
    // mdspan_type_t alias
    // -------------------------------------------------------------------------

    TEST(TensorTraits, MdspanTypeT)
    {
        static_assert(std::same_as<
            emu::mdspan_type_t<std::span<int>>,
            emu::mdspan<int, emu::d1, emu::layout_right, emu::default_accessor<int>>
        >);
        static_assert(std::same_as<
            emu::mdspan_type_t<emu::mdspan_2d<float>>,
            emu::mdspan_2d<float>
        >);
    }

} // namespace
