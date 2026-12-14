#pragma once

#include <string>
#include <string_view>

namespace exercise_manager
{

/// @brief Builds file and code names for exercises from their numbers.
///
/// Names come from numbers only, never from the user's text, so a name can
/// never break a path or an `#include`. Example: course 1, exercise 1 gives
/// `C01Exercise001`.
class FileNaming
{
public:
    /// @brief Fixed prefix placed before the exercise number. Changed in one place only.
    static constexpr std::string_view kFilePrefix = "Exercise";

    /// @brief Fixed prefix of a course folder name, e.g. `Course01`.
    static constexpr std::string_view kCourseFolderPrefix = "Course";

    /// @brief Largest allowed course number (two digits in the file name).
    static constexpr int kMaxCourseId = 99;

    /// @brief Largest allowed exercise number (three digits in the file name).
    static constexpr int kMaxExerciseNumber = 999;

    /// @brief Base name of an exercise: `C{course:02}{Prefix}{number:03}`.
    /// @param courseId Course number (1..kMaxCourseId).
    /// @param exerciseNumber Exercise number (1..kMaxExerciseNumber).
    /// @return For example `C02Exercise013`.
    /// @throws InvalidExerciseNameError if a number is out of range.
    static std::string baseName(int courseId, int exerciseNumber);

    /// @brief Header file name, e.g. `C02Exercise013.hpp`.
    /// @param courseId Course number (1..kMaxCourseId).
    /// @param exerciseNumber Exercise number (1..kMaxExerciseNumber).
    /// @return The header file name.
    /// @throws InvalidExerciseNameError if a number is out of range.
    static std::string headerFileName(int courseId, int exerciseNumber);

    /// @brief Source file name, e.g. `C02Exercise013.cpp`.
    /// @param courseId Course number (1..kMaxCourseId).
    /// @param exerciseNumber Exercise number (1..kMaxExerciseNumber).
    /// @return The source file name.
    /// @throws InvalidExerciseNameError if a number is out of range.
    static std::string sourceFileName(int courseId, int exerciseNumber);

    /// @brief Folder name of a course, e.g. `Course02`.
    /// @param courseId Course number (1..kMaxCourseId).
    /// @return The course folder name.
    /// @throws InvalidExerciseNameError if the course number is out of range.
    static std::string courseFolderName(int courseId);

    /// @brief Class name used inside the generated code, e.g. `ClsC01Exercise001`.
    /// @param courseId Course number (1..kMaxCourseId).
    /// @param exerciseNumber Exercise number (1..kMaxExerciseNumber).
    /// @return The class name.
    /// @throws InvalidExerciseNameError if a number is out of range.
    static std::string className(int courseId, int exerciseNumber);

    /// @brief Folder name of one exercise, e.g. `C02Exercise013`. It is the same as baseName().
    /// @param courseId Course number (1..kMaxCourseId).
    /// @param exerciseNumber Exercise number (1..kMaxExerciseNumber).
    /// @return The exercise folder name.
    /// @throws InvalidExerciseNameError if a number is out of range.
    static std::string exerciseFolderName(int courseId, int exerciseNumber);

    /// @brief Path of the exercise header as written in an `#include`, e.g.
    /// `Course02/C02Exercise013/C02Exercise013.hpp`.
    ///
    /// It always uses `/`, so it works inside `#include "..."` and is relative to the
    /// `Courses` folder.
    /// @param courseId Course number (1..kMaxCourseId).
    /// @param exerciseNumber Exercise number (1..kMaxExerciseNumber).
    /// @return The include path.
    /// @throws InvalidExerciseNameError if a number is out of range.
    static std::string exerciseIncludePath(int courseId, int exerciseNumber);
};

} // namespace exercise_manager
