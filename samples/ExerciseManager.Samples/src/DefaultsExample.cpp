/**
 * @example DefaultsExample.cpp
 * Shows the default course and the default exercise of each course.
 *
 * First `DefaultsStore` is used directly. Then the real CLI (`CliApp`) runs on a scripted
 * console, so you can read the whole session: setting the defaults, restarting the program
 * (the default course and its default exercise open by themselves) and resetting them.
 *
 * The sample works on a temporary workspace (`SampleWorkspace`), so it never touches
 * real data. Every result is checked with `SampleChecks`, and each check is printed.
 */

#include "exercise_manager/samples/Samples.h"

#include "exercise_manager/CourseService.h"
#include "exercise_manager/DefaultsStore.h"
#include "exercise_manager/Errors.h"
#include "exercise_manager/ExerciseService.h"
#include "exercise_manager/IBuildRunner.h"
#include "exercise_manager/JsonCourseRepository.h"
#include "exercise_manager/cli/CliApp.h"
#include "exercise_manager/samples/SampleChecks.h"
#include "exercise_manager/samples/SampleWorkspace.h"
#include "exercise_manager/samples/ScriptedConsole.h"

#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace exercise_manager::samples
{

namespace
{

using Calls = std::vector<std::pair<int, int>>;

// A build runner that builds nothing and only records which exercise was run.
// The real build is shown by the `build` sample.
class RecordingRunner : public IBuildRunner
{
  public:
    BuildResult buildAndRun(int courseId, int exerciseNumber) override
    {
        calls.emplace_back(courseId, exerciseNumber);
        return BuildResult{0};
    }

    Calls calls;
};

struct SessionResult
{
    std::string text;
    int exitCode = -1;
    bool allInputUsed = false;
};

// Runs the real CLI on a scripted console. The session is captured in a string, then
// printed, so the sample can look at it.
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

bool contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

// True if `first` appears in the text, and `second` appears after it.
bool appearsBefore(const std::string& text, const std::string& first, const std::string& second)
{
    const std::size_t a = text.find(first);
    const std::size_t b = text.find(second);
    return a != std::string::npos && b != std::string::npos && a < b;
}

} // namespace

SampleResult runDefaultsExample(std::ostream& out)
{
    SampleWorkspace sample("defaults");
    const Workspace& workspace = sample.workspace();
    JsonCourseRepository repository(workspace);
    CourseService courses(repository, workspace);
    ExerciseService exercises(repository, workspace);
    DefaultsStore defaults(workspace);
    RecordingRunner runner;
    SampleChecks checks(out);

    out << "Setup: two courses with exercises, created with the services.\n";
    courses.addCourse("C++ Basics", "Basics of C++", "Variables, loops and functions");
    courses.addCourse("Algorithms", "Sorting", "Sorting and searching");
    exercises.addExercise(1, "adder", "Adds two numbers", "Print the sum");
    exercises.addExercise(1, "swapper", "Swaps two values", "Swap a and b");
    exercises.addExercise(1, "counter", "Counts to ten", "Print 1 to 10");
    exercises.addExercise(2, "sorter", "Sorts numbers", "Sort a list");

    out << "\nStep 1: DefaultsStore keeps numbers only. A missing file means \"no default\".\n";
    checks.check(!defaults.loadDefaultCourse().has_value(), "there is no default course at first");
    checks.check(!defaults.loadDefaultExercise(1).has_value(),
                 "there is no default exercise at first");
    defaults.saveDefaultCourse(1);
    checks.check(defaults.loadDefaultCourse() == 1, "the default course is saved and read back");
    defaults.saveDefaultCourse(2);
    checks.check(defaults.loadDefaultCourse() == 2, "saving again replaces the default course");
    defaults.saveDefaultExercise(1, 2);
    defaults.saveDefaultExercise(2, 1);
    checks.check(defaults.loadDefaultExercise(1) == 2 && defaults.loadDefaultExercise(2) == 1,
                 "each course has its own default exercise");
    defaults.clearDefaultCourse();
    checks.check(!defaults.loadDefaultCourse().has_value() && defaults.loadDefaultExercise(1) == 2,
                 "clearing the default course keeps the default exercises");
    defaults.clearDefaultExercise(1);
    checks.check(!defaults.loadDefaultExercise(1).has_value() &&
                     defaults.loadDefaultExercise(2) == 1,
                 "clearing the default exercise of course 1 keeps the one of course 2");
    defaults.clearDefaultExercise(2);
    defaults.clearDefaultCourse(); // nothing is set: this does nothing and does not throw
    checks.check(!defaults.loadDefaultCourse().has_value() &&
                     !defaults.loadDefaultExercise(2).has_value(),
                 "everything is cleared again");

    out << "\nStep 2: the store refuses numbers that cannot be real.\n";
    checks.checkThrows<InvalidExerciseNameError>("course number 0 is refused",
                                                 [&] { defaults.saveDefaultCourse(0); });
    checks.checkThrows<InvalidExerciseNameError>("exercise number 0 is refused",
                                                 [&] { defaults.saveDefaultExercise(1, 0); });
    checks.checkThrows<WorkspaceError>("a default exercise needs an existing course folder",
                                       [&] { defaults.saveDefaultExercise(5, 1); });
    checks.check(!defaults.loadDefaultCourse().has_value() &&
                     !defaults.loadDefaultExercise(1).has_value(),
                 "the refused calls saved nothing");

    out << "\nStep 3: deleting the default exercise or the default course clears it,\n"
           "        because a deleted number is reused by the next new item.\n";
    defaults.saveDefaultExercise(1, 3);
    exercises.deleteExercise(1, 3);
    checks.check(!defaults.loadDefaultExercise(1).has_value(),
                 "deleting the default exercise clears the default");
    const int temp = courses.addCourse("Temp", "", "");
    defaults.saveDefaultCourse(temp);
    courses.deleteCourse(temp);
    checks.check(!defaults.loadDefaultCourse().has_value(),
                 "deleting the default course clears the default");

    out << "\nStep 4: set the default course in the CLI (option 2, then course 1).\n";
    const SessionResult setCourse = runSession({"2", "1", "1", "", "7"}, repository, courses,
                                               exercises, defaults, runner, workspace, out);
    checks.check(contains(setCourse.text, "Default course set. Name: C++ Basics"),
                 "the CLI confirms the default course");
    checks.check(defaults.loadDefaultCourse() == 1, "the default course 1 is stored");
    checks.check(setCourse.exitCode == 0 && setCourse.allInputUsed,
                 "the session ended normally and used every typed line");

    out << "\nStep 5: restart. The default course opens by itself. Set its default\n"
           "        exercise (option 2, then exercise 2 of the list).\n";
    const SessionResult setExercise = runSession({"2", "1", "2", "", "7", "7"}, repository, courses,
                                                 exercises, defaults, runner, workspace, out);
    checks.check(appearsBefore(setExercise.text, "Exercises:", "[1] Open course"),
                 "the course screen opened before the courses screen");
    checks.check(contains(setExercise.text, "Default exercise set. Name: swapper"),
                 "the CLI confirms the default exercise");
    checks.check(defaults.loadDefaultExercise(1) == 2,
                 "the real exercise number 2 is stored (the number typed was a list position)");
    checks.check(setExercise.exitCode == 0 && setExercise.allInputUsed,
                 "the session ended normally and used every typed line");

    out << "\nStep 6: restart again. The default course opens, then its default\n"
           "        exercise opens and is run (answer y).\n";
    runner.calls.clear();
    const SessionResult restart = runSession({"y", "", "7", "7"}, repository, courses, exercises,
                                             defaults, runner, workspace, out);
    checks.check(appearsBefore(restart.text, "Run the exercise?", "Exercises:"),
                 "the exercise screen came before the exercises list");
    checks.check(contains(restart.text, "Class           : ClsC01Exercise002"),
                 "it is exercise 2 of course 1");
    checks.check(runner.calls == Calls({{1, 2}}), "exactly that exercise was run");
    checks.check(restart.exitCode == 0 && restart.allInputUsed,
                 "the session ended normally and used every typed line");

    out << "\nStep 7: restart and reset both defaults (answer n to the run question).\n";
    runner.calls.clear();
    const SessionResult reset = runSession({"n", "2", "2", "", "7", "2", "2", "", "7"}, repository,
                                           courses, exercises, defaults, runner, workspace, out);
    checks.check(contains(reset.text, "Default exercise removed.") &&
                     contains(reset.text, "Default course removed."),
                 "the CLI confirms both resets");
    checks.check(!defaults.loadDefaultExercise(1).has_value() &&
                     !defaults.loadDefaultCourse().has_value(),
                 "no default is stored anymore");
    checks.check(runner.calls.empty(), "answering n did not run the exercise");
    checks.check(reset.exitCode == 0 && reset.allInputUsed,
                 "the session ended normally and used every typed line");

    out << '\n';
    return checks.result();
}

} // namespace exercise_manager::samples
