#include "exercise_manager/samples/SampleResult.h"

#include <gtest/gtest.h>

#include <string>

using exercise_manager::samples::SampleResult;
using exercise_manager::samples::SampleStatus;

TEST(SamplesTests, SampleResultFailsByDefault)
{
    const SampleResult result;

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_TRUE(result.message.empty());
    EXPECT_FALSE(result.isSuccess());
}

TEST(SamplesTests, PassedResultIsASuccessWithoutMessage)
{
    const SampleResult result = SampleResult::passed();

    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_TRUE(result.message.empty());
    EXPECT_TRUE(result.isSuccess());
}

TEST(SamplesTests, FailedResultKeepsItsMessageAndIsNotASuccess)
{
    const SampleResult result = SampleResult::failed("a check was false");

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_EQ(result.message, "a check was false");
    EXPECT_FALSE(result.isSuccess());
}

TEST(SamplesTests, SkippedResultKeepsItsMessageAndIsNotAFailure)
{
    const SampleResult result = SampleResult::skipped("Visual Studio was not found");

    EXPECT_EQ(result.status, SampleStatus::Skipped);
    EXPECT_EQ(result.message, "Visual Studio was not found");
    EXPECT_TRUE(result.isSuccess());
}
