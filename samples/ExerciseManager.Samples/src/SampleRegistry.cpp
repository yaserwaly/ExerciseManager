#include "exercise_manager/samples/SampleRegistry.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <exception>
#include <stdexcept>
#include <utility>

namespace exercise_manager::samples
{

namespace
{

constexpr std::size_t kMaxNameLength = 32;

bool isValidName(std::string_view name)
{
    if (name.empty() || name.size() > kMaxNameLength)
    {
        return false;
    }
    return std::all_of(
        name.begin(), name.end(), [](char c)
        { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '-' || c == '_'; });
}

const char* statusText(SampleStatus status)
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

// Runs the code of one sample. An error inside it becomes a Failed result.
SampleResult runGuarded(const SampleEntry& entry, std::ostream& output)
{
    try
    {
        return entry.run(output);
    }
    catch (const std::exception& error)
    {
        return SampleResult::failed(std::string("Unexpected error: ") + error.what());
    }
    catch (...)
    {
        return SampleResult::failed("Unexpected error of an unknown type.");
    }
}

} // namespace

void SampleRegistry::add(std::string name, std::string description, SampleFunction function)
{
    if (!isValidName(name))
    {
        throw std::invalid_argument("Sample name is not valid.");
    }
    if (find(name) != nullptr)
    {
        throw std::invalid_argument("A sample with this name is already registered.");
    }
    if (!function)
    {
        throw std::invalid_argument("Sample function must not be empty.");
    }

    m_entries.push_back(SampleEntry{std::move(name), std::move(description), std::move(function)});
}

bool SampleRegistry::contains(std::string_view name) const
{
    return find(name) != nullptr;
}

const std::vector<SampleEntry>& SampleRegistry::entries() const noexcept
{
    return m_entries;
}

SampleResult SampleRegistry::run(std::string_view name, std::ostream& output) const
{
    const SampleEntry* entry = find(name);
    if (entry == nullptr)
    {
        return SampleResult::failed("Unknown sample: " + std::string(name));
    }

    output << "=== Sample: " << entry->name << " ===\n";
    if (!entry->description.empty())
    {
        output << entry->description << "\n\n";
    }

    const SampleResult result = runGuarded(*entry, output);

    output << "=== " << entry->name << ": " << statusText(result.status);
    if (!result.message.empty())
    {
        output << ": " << result.message;
    }
    output << " ===\n\n";
    return result;
}

std::vector<NamedSampleResult> SampleRegistry::runAll(std::ostream& output) const
{
    std::vector<NamedSampleResult> results;
    results.reserve(m_entries.size());
    for (const SampleEntry& entry : m_entries)
    {
        results.push_back(NamedSampleResult{entry.name, run(entry.name, output)});
    }
    return results;
}

const SampleEntry* SampleRegistry::find(std::string_view name) const
{
    const auto it = std::find_if(m_entries.begin(), m_entries.end(),
                                 [name](const SampleEntry& entry) { return entry.name == name; });
    return it != m_entries.end() ? &*it : nullptr;
}

} // namespace exercise_manager::samples
