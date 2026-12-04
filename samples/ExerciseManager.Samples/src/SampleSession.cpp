#include "exercise_manager/samples/SampleSession.h"

#include "exercise_manager/cli/CliApp.h"
#include "exercise_manager/samples/ScriptedConsole.h"

#include <cstddef>
#include <sstream>

namespace exercise_manager::samples
{

BuildResult RecordingRunner::buildAndRun(int courseId, int exerciseNumber)
{
    calls.emplace_back(courseId, exerciseNumber);
    return BuildResult{0};
}

SessionResult runSession(std::vector<std::string> lines, ICourseRepository& repository,
                         CourseService& courses, ExerciseService& exercises,
                         DefaultsStore& defaults, IBuildRunner& runner, const Workspace& workspace,
                         std::ostream& out)
{
    std::ostringstream captured;
    ScriptedConsole console(std::move(lines), captured);
    cli::CliApp app(console, repository, courses, exercises, defaults, runner, workspace);

    SessionResult result;
    result.exitCode = app.run();
    result.allInputUsed = console.allInputUsed();
    result.text = captured.str();

    out << "----- console session starts -----\n"
        << result.text << "----- console session ends -----\n";
    return result;
}

bool contains(std::string_view text, std::string_view part)
{
    return text.find(part) != std::string_view::npos;
}

std::size_t countOccurrences(std::string_view text, std::string_view part)
{
    if (part.empty())
    {
        return 0;
    }

    std::size_t count = 0;
    for (std::size_t position = text.find(part); position != std::string_view::npos;
         position = text.find(part, position + part.size()))
    {
        ++count;
    }
    return count;
}

bool appearsBefore(std::string_view text, std::string_view first, std::string_view second)
{
    const std::size_t a = text.find(first);
    if (a == std::string_view::npos)
    {
        return false;
    }
    return text.find(second, a + first.size()) != std::string_view::npos;
}

} // namespace exercise_manager::samples
