#pragma once

#include "exercise_manager/samples/SampleResult.h"

#include <functional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace exercise_manager::samples
{

/// @brief The code of one sample. It prints to the given stream and returns its result.
using SampleFunction = std::function<SampleResult(std::ostream&)>;

/// @brief One registered sample.
struct SampleEntry
{
    /// @brief Short name used on the command line (for example `courses`).
    std::string name;

    /// @brief One line that says what the sample shows.
    std::string description;

    /// @brief The code of the sample.
    SampleFunction run;
};

/// @brief The result of one sample, with its name.
struct NamedSampleResult
{
    /// @brief The name of the sample that was run.
    std::string name;

    /// @brief How that sample ended.
    SampleResult result;
};

/// @brief The list of samples that can be run, in the order they were added.
///
/// Running a sample never throws: an error inside a sample becomes a Failed result, so one
/// broken sample cannot stop the others.
class SampleRegistry
{
  public:
    /// @brief Adds a sample at the end of the list.
    /// @param name Letters, digits, `-` and `_` only, 1 to 32 characters, and not used yet.
    /// @param description One line that says what the sample shows.
    /// @param function The code of the sample (must not be empty).
    /// @throws std::invalid_argument if the name is not valid or already used, or the
    ///         function is empty. This is a programming error, not a user error.
    void add(std::string name, std::string description, SampleFunction function);

    /// @brief True if a sample with this name is registered.
    /// @param name The name of the sample.
    /// @return true if the sample is registered, otherwise false.
    bool contains(std::string_view name) const;

    /// @brief All samples, in the order they were added.
    /// @return The registered samples.
    const std::vector<SampleEntry>& entries() const noexcept;

    /// @brief Runs one sample and prints a header line and a result line around it.
    /// @param name The name of the sample.
    /// @param output Where the sample and the header and result lines are printed.
    /// @return The result of the sample. Failed if the name is unknown (nothing is run),
    ///         or if the sample threw an error.
    SampleResult run(std::string_view name, std::ostream& output) const;

    /// @brief Runs every sample in order. A failed sample does not stop the next ones.
    /// @param output Where the samples and their header and result lines are printed.
    /// @return The result of every sample, in the order they ran.
    std::vector<NamedSampleResult> runAll(std::ostream& output) const;

  private:
    const SampleEntry* find(std::string_view name) const;

    std::vector<SampleEntry> m_entries;
};

} // namespace exercise_manager::samples
