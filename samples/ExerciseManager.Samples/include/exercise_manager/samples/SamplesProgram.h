#pragma once

#include "exercise_manager/samples/SampleRegistry.h"

#include <ostream>
#include <string>
#include <vector>

namespace exercise_manager::samples
{

/// @brief Exit code: every sample passed or was skipped.
constexpr int kExitSuccess = 0;

/// @brief Exit code: at least one sample failed.
constexpr int kExitSampleFailed = 1;

/// @brief Exit code: the command line arguments are wrong.
constexpr int kExitUsageError = 2;

/// @brief The logic of the samples program: reads the arguments and runs the samples.
///
/// Arguments (at most one):
/// - none: run every sample, in the order they were registered.
/// - `--list`: show the names and descriptions of the samples, and run nothing.
/// - `--only=<name>`: run one sample.
/// - `--help`: show how to use the program.
///
/// After the samples ran, a summary is printed. `main` only calls this function, so the
/// exit codes can be tested with a registry of fake samples.
/// @param arguments The command line arguments, without the program name.
/// @param registry The samples that can be run.
/// @param out Where the samples, the list, the summary and the help are printed.
/// @param err Where the errors about the arguments are printed.
/// @return kExitSuccess, kExitSampleFailed or kExitUsageError.
int runSamplesProgram(const std::vector<std::string>& arguments, const SampleRegistry& registry,
                      std::ostream& out, std::ostream& err);

} // namespace exercise_manager::samples
