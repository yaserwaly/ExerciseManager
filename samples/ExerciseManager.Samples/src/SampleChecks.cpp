#include "exercise_manager/samples/SampleChecks.h"

namespace exercise_manager::samples
{

SampleChecks::SampleChecks(std::ostream& output) : m_output(output)
{
}

void SampleChecks::check(bool condition, std::string_view description)
{
    ++m_total;
    if (condition)
    {
        m_output << "  [ok]   " << description << '\n';
        return;
    }

    ++m_failed;
    if (m_firstFailure.empty())
    {
        m_firstFailure = std::string(description);
    }
    m_output << "  [FAIL] " << description << '\n';
}

std::size_t SampleChecks::total() const noexcept
{
    return m_total;
}

std::size_t SampleChecks::failed() const noexcept
{
    return m_failed;
}

bool SampleChecks::allPassed() const noexcept
{
    return m_failed == 0;
}

SampleResult SampleChecks::result() const
{
    if (allPassed())
    {
        return SampleResult::passed();
    }
    return SampleResult::failed(std::to_string(m_failed) + " of " + std::to_string(m_total) +
                                " checks failed. First: " + m_firstFailure);
}

} // namespace exercise_manager::samples
