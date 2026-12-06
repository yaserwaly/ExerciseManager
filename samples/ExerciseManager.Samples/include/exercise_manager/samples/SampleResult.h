#pragma once

#include <string>
#include <utility>

namespace exercise_manager::samples
{

/// @brief How a sample ended.
enum class SampleStatus
{
    Passed, ///< The sample ran and every check was true.
    Failed, ///< A check was false, or the sample threw an unexpected error.
    Skipped ///< The sample could not run here (for example, Visual Studio is not installed).
};

/// @brief The status as upper-case text: PASSED, FAILED or SKIPPED.
inline const char* statusText(SampleStatus status) noexcept
{
    switch (status)
    {
    case SampleStatus::Passed:
        return "PASSED";
    case SampleStatus::Skipped:
        return "SKIPPED";
    case SampleStatus::Failed:
        break;
    }
    return "FAILED";
}

/// @brief The result of running one sample.
///
/// A sample checks its own results with explicit checks (never `assert`, which
/// disappears in Release) and reports them here.
struct SampleResult
{
    /// @brief How the sample ended. Failed until a sample says otherwise.
    SampleStatus status = SampleStatus::Failed;

    /// @brief A short message: what failed, or why the sample was skipped.
    std::string message;

    /// @brief A sample that ran and passed.
    /// @return A Passed result without a message.
    static SampleResult passed()
    {
        return SampleResult{SampleStatus::Passed, {}};
    }

    /// @brief A sample that failed.
    /// @param message What went wrong.
    /// @return A Failed result with the message.
    static SampleResult failed(std::string message)
    {
        return SampleResult{SampleStatus::Failed, std::move(message)};
    }

    /// @brief A sample that could not run in this environment.
    /// @param message Why it was skipped.
    /// @return A Skipped result with the message.
    static SampleResult skipped(std::string message)
    {
        return SampleResult{SampleStatus::Skipped, std::move(message)};
    }

    /// @brief True if the sample did not fail (Passed or Skipped).
    ///
    /// The sample program uses this for its exit code: a skipped sample is not a failure.
    /// @return true for Passed and Skipped, false for Failed.
    bool isSuccess() const noexcept
    {
        return status != SampleStatus::Failed;
    }
};

} // namespace exercise_manager::samples
