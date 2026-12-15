#include <gtest/gtest.h>
#include "custom_vector/vector.hpp"

TEST(VectorBasics, StartsEmptyWithZeroCapacity) {
    cv::Vector<int> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_EQ(v.capacity(), 0u);
}
