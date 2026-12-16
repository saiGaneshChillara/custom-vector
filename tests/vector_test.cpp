#include <gtest/gtest.h>
#include "custom_vector/vector.hpp"

#include <algorithm>
#include <numeric>


namespace {

struct TrackedItem {
    int id;
    inline static int live_instances = 0;

    explicit TrackedItem(int val) : id(val) { ++live_instances; }
    TrackedItem(const TrackedItem& other) : id(other.id) { ++live_instances; }
    ~TrackedItem() { --live_instances; }
};

struct MoveOnly {
    int value;
    inline static int live_instances = 0;

    explicit MoveOnly(int v) : value(v) {
        ++live_instances;
    }

    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;

    MoveOnly(MoveOnly&& other) noexcept : value(std::exchange(other.value, -1)) {
        ++live_instances;
    }

    MoveOnly& operator=(MoveOnly&&) = delete;

    ~MoveOnly() {
        --live_instances;
    }
};

struct MultiArgItem {
    int a;
    double b;
    MultiArgItem(int x, double y) : a(x), b(y) {}
};

} // namespace

TEST(VectorBasics, StartsEmptyWithZeroCapacity) {
    cv::Vector<int> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_EQ(v.capacity(), 0u);
}

TEST(VectorBasics, PushPopAndElementLifetimes) {
    TrackedItem::live_instances = 0;
    {
        cv::Vector<TrackedItem> v;
        v.push_back(TrackedItem{10});
        v.push_back(TrackedItem{20});

        EXPECT_EQ(v.size(), 2u);
        EXPECT_EQ(v[0].id, 10);
        EXPECT_EQ(v[1].id, 20);
        EXPECT_EQ(TrackedItem::live_instances, 2);

        v.pop_back();
        EXPECT_EQ(v.size(), 1u);
        EXPECT_EQ(TrackedItem::live_instances, 1);
    }
    EXPECT_EQ(TrackedItem::live_instances, 0);
}

TEST(VectorBasics, GrowsGeometricallyAcrossReallocations) {
    TrackedItem::live_instances = 0;
    {
        cv::Vector<TrackedItem> v;

        v.push_back(TrackedItem{1});
        EXPECT_EQ(v.size(), 1u);
        EXPECT_EQ(v.capacity(), 1u);

        v.push_back(TrackedItem{2});
        EXPECT_EQ(v.size(), 2u);
        EXPECT_EQ(v.capacity(), 2u);

        v.push_back(TrackedItem{3});
        EXPECT_EQ(v.size(), 3u);
        EXPECT_EQ(v.capacity(), 4u);

        v.push_back(TrackedItem{4});
        v.push_back(TrackedItem{5});
        EXPECT_EQ(v.size(), 5u);
        EXPECT_EQ(v.capacity(), 8u);

        EXPECT_EQ(TrackedItem::live_instances, 5);
        for (int i = 0; i < 5; ++i) {
            EXPECT_EQ(v[static_cast<std::size_t>(i)].id, i + 1);
        }
    }
    EXPECT_EQ(TrackedItem::live_instances, 0);
}

TEST(VectorRuleOfFive, CopyConstructorCreatesIndependentDeepCopy) {
    TrackedItem::live_instances = 0;
    {
        cv::Vector<TrackedItem> original;
        original.push_back(TrackedItem{10});
        original.push_back(TrackedItem{20});
        EXPECT_EQ(TrackedItem::live_instances, 2);

        cv::Vector<TrackedItem> copy{original};
        EXPECT_EQ(copy.size(), 2u);
        EXPECT_EQ(copy.capacity(), 2u);
        EXPECT_EQ(TrackedItem::live_instances, 4);

        copy[0].id = 999;
        EXPECT_EQ(original[0].id, 10);
        EXPECT_EQ(copy[0].id, 999);
    }
    EXPECT_EQ(TrackedItem::live_instances, 0);
}

TEST(VectorRuleOfFive, MoveConstructorTransfersOwnershipWithoutCopying) {
    TrackedItem::live_instances = 0;
    {
        cv::Vector<TrackedItem> source;
        source.push_back(TrackedItem{10});
        source.push_back(TrackedItem{20});
        EXPECT_EQ(TrackedItem::live_instances, 2);

        cv::Vector<TrackedItem> moved{std::move(source)};

        EXPECT_EQ(moved.size(), 2u);
        EXPECT_EQ(moved[0].id, 10);
        EXPECT_EQ(moved[1].id, 20);

        // Moved-from object is left in a valid empty state
        EXPECT_TRUE(source.empty());
        EXPECT_EQ(source.size(), 0u);
        EXPECT_EQ(source.capacity(), 0u);

        // Zero extra copies were constructed
        EXPECT_EQ(TrackedItem::live_instances, 2);
    }
    EXPECT_EQ(TrackedItem::live_instances, 0);
}

TEST(VectorRuleOfFive, CopyAndMoveAssignmentReplaceExistingElementsCleanly) {
    TrackedItem::live_instances = 0;
    {
        cv::Vector<TrackedItem> a;
        a.push_back(TrackedItem{1});
        a.push_back(TrackedItem{2});

        cv::Vector<TrackedItem> b;
        b.push_back(TrackedItem{99});
        EXPECT_EQ(TrackedItem::live_instances, 3);

        // Copy assignment: b's old element (99) must be destroyed, a's copied
        b = a;
        EXPECT_EQ(b.size(), 2u);
        EXPECT_EQ(b[0].id, 1);
        EXPECT_EQ(b[1].id, 2);
        EXPECT_EQ(TrackedItem::live_instances, 4);

        // Move assignment: b's old elements destroyed, a's buffer stolen
        cv::Vector<TrackedItem> c;
        c.push_back(TrackedItem{777});
        c = std::move(a);
        EXPECT_EQ(c.size(), 2u);
        EXPECT_EQ(c[0].id, 1);
        EXPECT_TRUE(a.empty());
        EXPECT_EQ(TrackedItem::live_instances, 4);
    }
    EXPECT_EQ(TrackedItem::live_instances, 0);
}

TEST(VectorRuleOfFive, SupportsMoveOnlyTypesAcrossReallocations) {
    MoveOnly::live_instances = 0;
    {
        cv::Vector<MoveOnly> v;
        v.push_back(MoveOnly{10});
        v.push_back(MoveOnly{20});
        v.push_back(MoveOnly{30}); // Triggers grow() using move constructor

        EXPECT_EQ(v.size(), 3u);
        EXPECT_EQ(v[0].value, 10);
        EXPECT_EQ(v[1].value, 20);
        EXPECT_EQ(v[2].value, 30);
        EXPECT_EQ(MoveOnly::live_instances, 3);
    }
    EXPECT_EQ(MoveOnly::live_instances, 0);
}

TEST(VectorModifiers, EmplaceBackConstructsInPlaceAndReturnsReference) {
    cv::Vector<MultiArgItem> v;
    MultiArgItem& ref = v.emplace_back(42, 3.14);

    EXPECT_EQ(v.size(), 1u);
    EXPECT_EQ(ref.a, 42);
    EXPECT_DOUBLE_EQ(ref.b, 3.14);

    ref.a = 100;
    EXPECT_EQ(v[0].a, 100);
}

TEST(VectorModifiers, ReserveClearAndShrinkToFitManageCapacityCleanly) {
    TrackedItem::live_instances = 0;
    {
        cv::Vector<TrackedItem> v;
        v.reserve(10);
        EXPECT_EQ(v.size(), 0u);
        EXPECT_EQ(v.capacity(), 10u);

        v.emplace_back(1);
        v.emplace_back(2);
        v.emplace_back(3);
        EXPECT_EQ(v.size(), 3u);
        EXPECT_EQ(v.capacity(), 10u);
        EXPECT_EQ(TrackedItem::live_instances, 3);

        v.shrink_to_fit();
        EXPECT_EQ(v.size(), 3u);
        EXPECT_EQ(v.capacity(), 3u);
        EXPECT_EQ(v[0].id, 1);
        EXPECT_EQ(v[2].id, 3);
        EXPECT_EQ(TrackedItem::live_instances, 3);

        v.clear();
        EXPECT_TRUE(v.empty());
        EXPECT_EQ(v.capacity(), 3u);
        EXPECT_EQ(TrackedItem::live_instances, 0);

        v.shrink_to_fit();
        EXPECT_EQ(v.capacity(), 0u);
    }
    EXPECT_EQ(TrackedItem::live_instances, 0);
}
TEST(VectorAccess, BoundsCheckedAtFrontBackAndData) {
    cv::Vector<int> v;
    EXPECT_EQ(v.data(), nullptr);
    EXPECT_THROW((void)v.at(0), std::out_of_range);

    v.push_back(10);
    v.push_back(20);
    v.push_back(30);

    EXPECT_EQ(v.front(), 10);
    EXPECT_EQ(v.back(), 30);
    EXPECT_EQ(v.at(1), 20);
    EXPECT_EQ(v.data()[2], 30);

    v.front() = 11;
    v.back() = 33;
    EXPECT_EQ(v[0], 11);
    EXPECT_EQ(v[2], 33);

    EXPECT_THROW((void)v.at(3), std::out_of_range);

    const cv::Vector<int>& cv_ref = v;
    EXPECT_EQ(cv_ref.front(), 11);
    EXPECT_EQ(cv_ref.back(), 33);
    EXPECT_EQ(cv_ref.at(1), 20);
    EXPECT_EQ(cv_ref.data(), v.data());
    EXPECT_THROW((void)cv_ref.at(5), std::out_of_range);
}

TEST(VectorIterators, SupportsRangeForAndStandardAlgorithms) {
    cv::Vector<int> v;
    v.push_back(30);
    v.push_back(10);
    v.push_back(20);

    // Range-based for loop mutation
    for (int& x : v) {
        x += 5;
    }

    // Standard library algorithms (std::sort, std::accumulate)
    std::sort(v.begin(), v.end());
    EXPECT_EQ(v[0], 15);
    EXPECT_EQ(v[1], 25);
    EXPECT_EQ(v[2], 35);

    const cv::Vector<int>& cv_ref = v;
    const int sum = std::accumulate(cv_ref.cbegin(), cv_ref.cend(), 0);
    EXPECT_EQ(sum, 75);
}

TEST(VectorErgonomics, InitializerListAndEqualityOperators) {
    cv::Vector<int> a{10, 20, 30};
    cv::Vector<int> b{10, 20, 30};
    cv::Vector<int> c{10, 20, 99};
    cv::Vector<int> empty_vec{};

    EXPECT_EQ(a.size(), 3u);
    EXPECT_EQ(a.capacity(), 3u);
    EXPECT_TRUE(empty_vec.empty());

    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
    EXPECT_NE(a, empty_vec);
}