#include <gtest/gtest.h>
#include "custom_vector/vector.hpp"

namespace {
struct TrackedItem {
    int id;
    inline static int live_instances = 0;

    explicit TrackedItem(int val) : id(val) { 
        ++live_instances; 
    }
    TrackedItem(const TrackedItem& other) : id(other.id) {
        ++live_instances; 
    }
    ~TrackedItem() {
        --live_instances;
    }
};

} // namespace

TEST(VectorBasics, StartsEmptyWithZeroCapacity) {
    cv::Vector<int> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_EQ(v.capacity(), 0u);
}

TEST(VectorBasics, PushPopAndElementLifeTimes) {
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