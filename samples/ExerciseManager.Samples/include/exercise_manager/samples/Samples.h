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

/// @brief Adds every sample to a registry, in the order they should run.
/// @param registry The registry to fill.
/// @throws std::invalid_argument if a sample name is already registered.
void registerAllSamples(SampleRegistry& registry);

} // namespace exercise_manager::samples
