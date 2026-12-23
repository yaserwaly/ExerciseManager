#include "exercise_manager/FileNaming.h"

#include "exercise_manager/Errors.h"

#include <gtest/gtest.h>

using exercise_manager::FileNaming;
using exercise_manager::InvalidExerciseNameError;

TEST(FileNamingTests, BuildsBaseNameWithPaddedNumbers)
{
    EXPECT_EQ(FileNaming::baseName(1, 1), "C01Exercise001");
    EXPECT_EQ(FileNaming::baseName(2, 13), "C02Exercise013");
    EXPECT_EQ(FileNaming::baseName(10, 100), "C10Exercise100");
}

TEST(FileNamingTests, AcceptsLimits)
{
    EXPECT_EQ(FileNaming::baseName(FileNaming::kMaxCourseId, FileNaming::kMaxExerciseNumber),
              "C99Exercise999");
}

TEST(FileNamingTests, BuildsFileNames)
{
    EXPECT_EQ(FileNaming::headerFileName(2, 13), "C02Exercise013.hpp");
    EXPECT_EQ(FileNaming::sourceFileName(2, 13), "C02Exercise013.cpp");
}

TEST(FileNamingTests, BuildsCourseFolderName)
{
    EXPECT_EQ(FileNaming::courseFolderName(1), "Course01");
    EXPECT_EQ(FileNaming::courseFolderName(10), "Course10");
}

TEST(FileNamingTests, BuildsClassName)
{
    EXPECT_EQ(FileNaming::className(1, 1), "ClsC01Exercise001");
    EXPECT_EQ(FileNaming::className(10, 100), "ClsC10Exercise100");
}

TEST(FileNamingTests, BuildsExerciseFolderName)
{
    EXPECT_EQ(FileNaming::exerciseFolderName(1, 1), "C01Exercise001");
    EXPECT_EQ(FileNaming::exerciseFolderName(10, 100), "C10Exercise100");
}

TEST(FileNamingTests, ExerciseFolderNameIsTheBaseName)
{
    EXPECT_EQ(FileNaming::exerciseFolderName(2, 13), FileNaming::baseName(2, 13));
}

TEST(FileNamingTests, BuildsExerciseIncludePathWithForwardSlashes)
{
    EXPECT_EQ(FileNaming::exerciseIncludePath(1, 1), "Course01/C01Exercise001/C01Exercise001.hpp");
    EXPECT_EQ(FileNaming::exerciseIncludePath(10, 100),
              "Course10/C10Exercise100/C10Exercise100.hpp");
    EXPECT_EQ(FileNaming::exerciseIncludePath(1, 1).find('\\'), std::string::npos);
}

TEST(FileNamingTests, RejectsExerciseFolderAndIncludePathOutOfRange)
{
    EXPECT_THROW(FileNaming::exerciseFolderName(0, 1), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::exerciseFolderName(1, 0), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::exerciseFolderName(1, FileNaming::kMaxExerciseNumber + 1),
                 InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::exerciseIncludePath(0, 1), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::exerciseIncludePath(FileNaming::kMaxCourseId + 1, 1),
                 InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::exerciseIncludePath(1, 0), InvalidExerciseNameError);
}

TEST(FileNamingTests, RejectsCourseOutOfRange)
{
    EXPECT_THROW(FileNaming::courseFolderName(0), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::courseFolderName(-1), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::baseName(FileNaming::kMaxCourseId + 1, 1), InvalidExerciseNameError);
}

TEST(FileNamingTests, RejectsExerciseOutOfRange)
{
    EXPECT_THROW(FileNaming::baseName(1, 0), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::baseName(1, -5), InvalidExerciseNameError);
    EXPECT_THROW(FileNaming::baseName(1, FileNaming::kMaxExerciseNumber + 1),
                 InvalidExerciseNameError);

    EXPECT_THROW(FileNaming::className(0, 1), InvalidExerciseNameError);

    EXPECT_THROW(FileNaming::className(1, 0), InvalidExerciseNameError);

    EXPECT_THROW(FileNaming::className(1, FileNaming::kMaxExerciseNumber + 1),
                 InvalidExerciseNameError);
}

TEST(FileNamingTests, AlphabeticalOrderMatchesNumericOrder)
{
    EXPECT_LT(FileNaming::baseName(1, 9), FileNaming::baseName(1, 10));
    EXPECT_LT(FileNaming::baseName(1, 99), FileNaming::baseName(1, 100));
    EXPECT_LT(FileNaming::baseName(2, 999), FileNaming::baseName(10, 1));
}
