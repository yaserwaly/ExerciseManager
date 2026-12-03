#pragma once

#include "exercise_manager/samples/SampleRegistry.h"
#include "exercise_manager/samples/SampleResult.h"

#include <ostream>

namespace exercise_manager::samples
{

/// @brief Sample `courses`: add, update, move and delete courses with CourseService.
/// @param output Where the steps and the checks are printed.
/// @return Passed if every check was true.
SampleResult runCourseExample(std::ostream& output);

/// @brief Sample `exercises`: add (with the generated files), update, move and delete
///        exercises with ExerciseService.
/// @param output Where the steps and the checks are printed.
/// @return Passed if every check was true.
SampleResult runExerciseExample(std::ostream& output);

/// @brief Sample `defaults`: the default course and the default exercise, with DefaultsStore
///        and with the real CLI on a scripted console.
/// @param output Where the steps, the console sessions and the checks are printed.
/// @return Passed if every check was true.
SampleResult runDefaultsExample(std::ostream& output);

/// @brief Sample `cancel`: cancelling every operation with `/c` in the real CLI, and a
///        snapshot of the workspace that proves nothing changed.
/// @param output Where the steps, the console sessions and the checks are printed.
/// @return Passed if every check was true.
SampleResult runCancelExample(std::ostream& output);

/// @brief Sample `build`: builds and runs one exercise with the real MsvcBuildRunner, with
///        a shared library, a failed build and a fix.
///
/// Needs Visual Studio with the C++ tools. If it is not installed, the result is Skipped.
/// @param output Where the steps and the checks are printed.
/// @return Passed if every check was true, or Skipped if Visual Studio was not found.
SampleResult runBuildExample(std::ostream& output);

/// @brief Adds every sample to a registry, in the order they should run.
/// @param registry The registry to fill.
/// @throws std::invalid_argument if a sample name is already registered.
void registerAllSamples(SampleRegistry& registry);

} // namespace exercise_manager::samples
