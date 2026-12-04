#pragma once

#include "exercise_manager/Workspace.h"

#include <filesystem>
#include <string_view>

namespace exercise_manager::samples
{

/// @brief A temporary workspace for one sample run.
///
/// The folder is created under the system temp folder and is deleted when the object is
/// destroyed, even if the sample fails. It never reads `EXERCISE_WORKSPACE`, so a sample can
/// never touch the user's real data.
///
/// If the environment variable `EXERCISE_SAMPLES_KEEP` is `1`, the folder is kept and its
/// path is printed, so it can be looked at after the run.
class SampleWorkspace
{
  public:
    /// @brief Name of the environment variable that keeps the folder.
    static constexpr const char* kKeepEnvironmentVariable = "EXERCISE_SAMPLES_KEEP";

    /// @brief Creates a new, empty workspace in a unique temporary folder.
    /// @param sampleName Used in the folder name. Letters, digits, `-` and `_` only,
    ///        1 to 32 characters.
    /// @throws WorkspaceError if the name is not valid or the folders cannot be created.
    explicit SampleWorkspace(std::string_view sampleName);

    /// @brief Deletes the folder (unless `EXERCISE_SAMPLES_KEEP` is `1`). Never throws.
    ~SampleWorkspace();

    SampleWorkspace(const SampleWorkspace&) = delete;
    SampleWorkspace& operator=(const SampleWorkspace&) = delete;

    /// @brief The workspace to give to the Core and the CLI.
    const Workspace& workspace() const noexcept;

    /// @brief The temporary folder.
    const std::filesystem::path& root() const noexcept;

    /// @brief True if the folder will be kept after the run.
    bool keepsFiles() const noexcept;

  private:
    Workspace m_workspace;
    bool m_keep;
};

} // namespace exercise_manager::samples
