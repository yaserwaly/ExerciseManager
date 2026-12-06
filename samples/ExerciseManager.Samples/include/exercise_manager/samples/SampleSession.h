#pragma once

#include "exercise_manager/CourseService.h"
#include "exercise_manager/DefaultsStore.h"
#include "exercise_manager/ExerciseService.h"
#include "exercise_manager/IBuildRunner.h"
#include "exercise_manager/ICourseRepository.h"
#include "exercise_manager/Workspace.h"

#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace exercise_manager::samples
{

/// @brief The (courseId, exerciseNumber) pairs that a RecordingRunner was asked to run.
using Calls = std::vector<std::pair<int, int>>;

/// @brief A build runner that builds nothing and only records which exercise was run.
///
/// The samples that run the CLI use it, so they need no compiler. The real build is shown
/// by the `build` sample.
class RecordingRunner : public IBuildRunner
{
  public:
    /// @brief Records the call and returns exit code 0.
    /// @param courseId The course number.
    /// @param exerciseNumber The exercise number.
    /// @return A result with exit code 0.
    BuildResult buildAndRun(int courseId, int exerciseNumber) override;

    /// @brief Every call, in order.
    Calls calls;
};

/// @brief What happened in one console session of the CLI.
struct SessionResult
{
    /// @brief Everything the CLI printed, including the typed lines (echo).
    std::string text;

    /// @brief The exit code of `CliApp::run`.
    int exitCode = -1;

    /// @brief True if every ready-made line was read.
    bool allInputUsed = false;
};

/// @brief Runs the real CLI on a scripted console and prints the whole session.
///
/// The session is captured in a string, printed between two marker lines, and returned, so
/// the sample can also look at its text.
/// @param lines The lines the "user" types, in order.
/// @param repository The course storage the CLI uses.
/// @param courses The course service the CLI uses.
/// @param exercises The exercise service the CLI uses.
/// @param defaults The store of the default course and the default exercises.
/// @param runner The runner that builds and runs an exercise (usually a RecordingRunner).
/// @param workspace The workspace the CLI shows paths of.
/// @param out Where the session is printed.
/// @return The text of the session, the exit code of the CLI, and whether every line was read.
SessionResult runSession(std::vector<std::string> lines, ICourseRepository& repository,
                         CourseService& courses, ExerciseService& exercises,
                         DefaultsStore& defaults, IBuildRunner& runner, const Workspace& workspace,
                         std::ostream& out);

/// @brief True if `part` appears in `text`.
bool contains(std::string_view text, std::string_view part);

/// @brief How many times `part` appears in `text`, without overlaps (0 if `part` is empty).
std::size_t countOccurrences(std::string_view text, std::string_view part);

/// @brief True if `first` appears in `text` and `second` appears after its first match.
bool appearsBefore(std::string_view text, std::string_view first, std::string_view second);

} // namespace exercise_manager::samples
