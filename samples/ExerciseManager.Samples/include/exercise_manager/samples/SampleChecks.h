#pragma once

#include "exercise_manager/samples/SampleResult.h"

#include <cstddef>
#include <ostream>
#include <string>
#include <string_view>

namespace exercise_manager::samples
{

/// @brief Checks the results of a sample and prints each check as it is made.
///
/// A sample uses explicit checks, never `assert`, because `assert` disappears in Release.
/// A failed check does not stop the sample: it is counted, and the sample ends with a
/// Failed result that names the first failed check.
class SampleChecks
{
  public:
    /// @brief Creates a checker that prints to a stream.
    /// @param output Where each check is printed. It must outlive the checker.
    explicit SampleChecks(std::ostream& output);

    /// @brief Makes one check and prints `[ok]` or `[FAIL]` with its description.
    /// @param condition What must be true.
    /// @param description What is being checked, in words.
    void check(bool condition, std::string_view description);

    /// @brief Checks that a function throws a given type of error.
    ///
    /// Any other type of error is not caught here, so it stops the sample (the registry
    /// turns it into a Failed result).
    /// @tparam Error The expected type of error.
    /// @param description What is being checked, in words.
    /// @param function The code that must throw.
    template <typename Error, typename Function>
    void checkThrows(std::string_view description, Function&& function)
    {
        bool thrown = false;
        try
        {
            function();
        }
        catch (const Error&)
        {
            thrown = true;
        }
        check(thrown, description);
    }

    /// @brief How many checks were made.
    std::size_t total() const noexcept;

    /// @brief How many checks failed.
    std::size_t failed() const noexcept;

    /// @brief True if no check failed (also true when no check was made).
    bool allPassed() const noexcept;

    /// @brief The result of the sample: Passed, or Failed with the count and the first failure.
    /// @return Passed if no check failed, otherwise Failed with a message.
    SampleResult result() const;

  private:
    std::ostream& m_output;
    std::size_t m_total = 0;
    std::size_t m_failed = 0;
    std::string m_firstFailure;
};

} // namespace exercise_manager::samples
