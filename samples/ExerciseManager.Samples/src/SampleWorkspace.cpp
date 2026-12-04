#include "exercise_manager/samples/SampleWorkspace.h"

#include "exercise_manager/Errors.h"
#include "exercise_manager/PathGuard.h"

#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <system_error>

namespace exercise_manager::samples
{

namespace fs = std::filesystem;

namespace
{

constexpr std::string_view kFolderPrefix = "em_samples_";
constexpr std::size_t kMaxNameLength = 32;

// The name goes into a folder name, so only safe characters are allowed.
void checkSampleName(std::string_view name)
{
    bool valid = !name.empty() && name.size() <= kMaxNameLength;
    for (const char c : name)
    {
        const unsigned char code = static_cast<unsigned char>(c);
        if (!std::isalnum(code) && c != '-' && c != '_')
        {
            valid = false;
        }
    }
    if (!valid)
    {
        throw WorkspaceError("Sample name is not valid.");
    }
}

// A folder name that does not exist yet: em_samples_<name>_<timestamp>[_<n>].
fs::path makeUniqueRoot(std::string_view sampleName)
{
    checkSampleName(sampleName);

    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const long long stamp = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();

    const fs::path temp = fs::temp_directory_path();
    const std::string baseName =
        std::string(kFolderPrefix) + std::string(sampleName) + "_" + std::to_string(stamp);

    fs::path candidate = temp / baseName;
    std::error_code error;
    for (int attempt = 1; fs::exists(candidate, error); ++attempt)
    {
        candidate = temp / (baseName + "_" + std::to_string(attempt));
    }
    return candidate;
}

bool keepRequested()
{
    char* buffer = nullptr;
    std::size_t size = 0;
    if (_dupenv_s(&buffer, &size, SampleWorkspace::kKeepEnvironmentVariable) != 0 ||
        buffer == nullptr)
    {
        return false;
    }
    const bool keep = std::string(buffer) == "1";
    std::free(buffer);
    return keep;
}

// Deletes a sample folder, but only if it is really one: its name starts with the sample
// prefix and it is inside the system temp folder. Anything else is left alone.
void removeSafely(const fs::path& root) noexcept
{
    try
    {
        if (root.filename().string().rfind(kFolderPrefix, 0) != 0)
        {
            return;
        }

        const PathGuard tempGuard(fs::temp_directory_path());
        tempGuard.ensureInside(root);

        std::error_code error;
        fs::remove_all(root, error);
    }
    catch (...)
    {
        // A destructor must not throw. A leftover temp folder is harmless.
    }
}

} // namespace

SampleWorkspace::SampleWorkspace(std::string_view sampleName)
    : m_workspace(makeUniqueRoot(sampleName)), m_keep(keepRequested())
{
    try
    {
        m_workspace.initialize();
    }
    catch (...)
    {
        // The destructor does not run when a constructor throws, so clean up here.
        removeSafely(m_workspace.root());
        throw;
    }
}

SampleWorkspace::~SampleWorkspace()
{
    if (m_keep)
    {
        std::cout << "Sample workspace kept: " << m_workspace.root().string() << '\n';
        return;
    }
    removeSafely(m_workspace.root());
}

const Workspace& SampleWorkspace::workspace() const noexcept
{
    return m_workspace;
}

const fs::path& SampleWorkspace::root() const noexcept
{
    return m_workspace.root();
}

bool SampleWorkspace::keepsFiles() const noexcept
{
    return m_keep;
}

} // namespace exercise_manager::samples
