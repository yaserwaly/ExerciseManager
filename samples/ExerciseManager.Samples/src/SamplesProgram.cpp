#include "exercise_manager/samples/SamplesProgram.h"

#include "exercise_manager/samples/SampleWorkspace.h"

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace exercise_manager::samples
{

namespace
{

constexpr std::string_view kOnlyPrefix = "--only=";

enum class Mode
{
    RunAll,
    List,
    Only,
    Help
};

struct Command
{
    Mode mode = Mode::RunAll;
    std::string sampleName;
};

// Reads the arguments. Returns false (with a message) if they are wrong.
bool parseArguments(const std::vector<std::string>& arguments, Command& command, std::string& error)
{
    if (arguments.empty())
    {
        return true;
    }
    if (arguments.size() > 1)
    {
        error = "Too many arguments.";
        return false;
    }

    const std::string& argument = arguments.front();
    if (argument == "--list")
    {
        command.mode = Mode::List;
        return true;
    }
    if (argument == "--help")
    {
        command.mode = Mode::Help;
        return true;
    }
    if (argument.rfind(kOnlyPrefix, 0) == 0)
    {
        command.sampleName = argument.substr(kOnlyPrefix.size());
        if (command.sampleName.empty())
        {
            error = "--only needs the name of a sample, for example --only=courses.";
            return false;
        }
        command.mode = Mode::Only;
        return true;
    }

    error = "Unknown argument: " + argument;
    return false;
}

std::string padRight(std::string text, std::size_t width)
{
    if (text.size() < width)
    {
        text.append(width - text.size(), ' ');
    }
    return text;
}

std::string sampleNames(const SampleRegistry& registry)
{
    std::string names;
    for (const SampleEntry& entry : registry.entries())
    {
        if (!names.empty())
        {
            names += ", ";
        }
        names += entry.name;
    }
    return names;
}

void printUsage(std::ostream& stream)
{
    stream << "Usage: ExerciseManager.Samples.App [--list | --only=<name> | --help]\n"
              "\n"
              "  (no argument)   Run every sample.\n"
              "  --list          Show the names of the samples.\n"
              "  --only=<name>   Run one sample.\n"
              "  --help          Show this text.\n"
              "\n"
              "Set "
           << SampleWorkspace::kKeepEnvironmentVariable
           << "=1 to keep the temporary workspace of each sample.\n"
              "Exit code: 0 = every sample passed or was skipped, 1 = a sample failed,\n"
              "           2 = wrong arguments.\n";
}

void printList(std::ostream& stream, const SampleRegistry& registry)
{
    std::size_t width = 0;
    for (const SampleEntry& entry : registry.entries())
    {
        width = std::max(width, entry.name.size());
    }

    stream << "Samples:\n";
    for (const SampleEntry& entry : registry.entries())
    {
        stream << "  " << padRight(entry.name, width) << "  " << entry.description << '\n';
    }
}

// Prints the status of every sample that ran, and the totals.
void printSummary(std::ostream& stream, const std::vector<NamedSampleResult>& results)
{
    std::size_t passed = 0;
    std::size_t skipped = 0;
    std::size_t failed = 0;

    stream << "=== Summary ===\n";
    for (const NamedSampleResult& item : results)
    {
        stream << "  " << padRight(statusText(item.result.status), 7) << "  " << item.name;
        if (!item.result.message.empty())
        {
            stream << ": " << item.result.message;
        }
        stream << '\n';

        switch (item.result.status)
        {
        case SampleStatus::Passed:
            ++passed;
            break;
        case SampleStatus::Skipped:
            ++skipped;
            break;
        case SampleStatus::Failed:
            ++failed;
            break;
        }
    }
    stream << '\n' << passed << " passed, " << skipped << " skipped, " << failed << " failed\n";
}

} // namespace

int runSamplesProgram(const std::vector<std::string>& arguments, const SampleRegistry& registry,
                      std::ostream& out, std::ostream& err)
{
    Command command;
    std::string error;
    if (!parseArguments(arguments, command, error))
    {
        err << "Error: " << error << "\n\n";
        printUsage(err);
        return kExitUsageError;
    }

    if (command.mode == Mode::Help)
    {
        printUsage(out);
        return kExitSuccess;
    }
    if (command.mode == Mode::List)
    {
        printList(out, registry);
        return kExitSuccess;
    }

    std::vector<NamedSampleResult> results;
    if (command.mode == Mode::Only)
    {
        if (!registry.contains(command.sampleName))
        {
            err << "Error: Unknown sample: " << command.sampleName << "\n"
                << "Available samples: " << sampleNames(registry) << "\n";
            return kExitUsageError;
        }
        results.push_back(
            NamedSampleResult{command.sampleName, registry.run(command.sampleName, out)});
    }
    else
    {
        results = registry.runAll(out);
    }

    printSummary(out, results);

    const bool anyFailed =
        std::any_of(results.begin(), results.end(),
                    [](const NamedSampleResult& item) { return !item.result.isSuccess(); });
    return anyFailed ? kExitSampleFailed : kExitSuccess;
}

} // namespace exercise_manager::samples
