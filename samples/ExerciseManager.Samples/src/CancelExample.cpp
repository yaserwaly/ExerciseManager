/**
 * @example CancelExample.cpp
 * Shows how to cancel an operation by typing `/c` at any question.
 *
 * The real CLI (`CliApp`) runs on a scripted console, so you can read the whole session.
 * Every operation is cancelled at every question it asks, and the sample compares a
 * snapshot of the whole workspace before and after: nothing on the disk changed. A last
 * session shows that the same operations work normally after a cancel.
 *
 * The sample works on a temporary workspace (`SampleWorkspace`), so it never touches
 * real data. Every result is checked with `SampleChecks`, and each check is printed.
 */

#include "exercise_manager/samples/Samples.h"

#include "exercise_manager/CourseService.h"
#include "exercise_manager/DefaultsStore.h"
#include "exercise_manager/ExerciseService.h"
#include "exercise_manager/FileNaming.h"
#include "exercise_manager/JsonCourseRepository.h"
#include "exercise_manager/samples/SampleChecks.h"
#include "exercise_manager/samples/SampleSession.h"
#include "exercise_manager/samples/SampleWorkspace.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace exercise_manager::samples
{

namespace fs = std::filesystem;

namespace
{

// Every folder and file of the workspace: its path, and its content for a file.
using Snapshot = std::map<std::string, std::string>;

std::string readFile(const fs::path& file)
{
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

Snapshot takeSnapshot(const fs::path& root)
{
    Snapshot snapshot;
    for (const fs::directory_entry& entry : fs::recursive_directory_iterator(root))
    {
        const std::string name = fs::relative(entry.path(), root).generic_string();
        snapshot[name] = entry.is_directory() ? "<folder>" : readFile(entry.path());
    }
    return snapshot;
}

} // namespace

SampleResult runCancelExample(std::ostream& out)
{
    SampleWorkspace sample("cancel");
    const Workspace& workspace = sample.workspace();
    JsonCourseRepository repository(workspace);
    CourseService courses(repository, workspace);
    ExerciseService exercises(repository, workspace);
    DefaultsStore defaults(workspace);
    RecordingRunner runner;
    SampleChecks checks(out);

    out << "Setup: two courses, and three exercises in course 1.\n";
    courses.addCourse("C++ Basics", "Basics of C++", "Variables, loops and functions");
    courses.addCourse("Algorithms", "Sorting", "Sorting and searching");
    exercises.addExercise(1, "adder", "Adds two numbers", "Print the sum");
    exercises.addExercise(1, "swapper", "Swaps two values", "Swap a and b");
    exercises.addExercise(1, "counter", "Counts to ten", "Print 1 to 10");

    const std::string notice = "Type /c at any question to cancel.";
    const std::string hint = "(/c to cancel)";
    const std::string enter = "Press Enter to continue...";

    out << "\nStep 1: take a snapshot of the whole workspace (every folder and file).\n";
    const Snapshot beforeCourses = takeSnapshot(workspace.root());
    checks.check(!beforeCourses.empty(), "the snapshot contains the workspace");

    out << "\nStep 2: on the courses screen, cancel every operation at every question.\n"
           "        Typing /c goes back to the menu and nothing is changed.\n";
    const SessionResult onCourses =
        runSession({"1", "/c",                     // open a course: cancel at the question
                    "3", "/c",                     // add a course: cancel at the name
                    "3", "Temp", "/c",             // add a course: cancel at the short description
                    "3", "Temp", "short",    "/c", // add a course: cancel at the full description
                    "4", "/c",                     // update a course: cancel at the question
                    "4", "1",    "new name", "/c", // update a course: cancel after the first field
                    "5", "/c",                     // delete a course: cancel at the question
                    "6", "/c",                     // move a course: cancel at the question
                    "6", "1",    "/c",             // move a course: cancel at the new position
                    "2", "/c",                     // set the default course: cancel at the menu
                    "2", "1",    "/c",             // set the default course: cancel at the question
                    "7"},                          // exit
                   repository, courses, exercises, defaults, runner, workspace, out);
    checks.check(takeSnapshot(workspace.root()) == beforeCourses,
                 "the workspace is exactly as it was before (every folder and file)");
    checks.check(contains(onCourses.text, "Enter course number " + hint + ": "),
                 "the questions that choose a course show the cancel hint");
    checks.check(contains(onCourses.text, notice), "the operation screens show the cancel notice");
    checks.check(!contains(onCourses.text, "successfully") &&
                     !contains(onCourses.text, "Default course set."),
                 "no success message was shown");
    checks.check(countOccurrences(onCourses.text, enter) == 0,
                 "a cancelled operation does not ask for Enter");
    checks.check(!defaults.loadDefaultCourse().has_value(), "no default course was saved");
    checks.check(onCourses.exitCode == 0 && onCourses.allInputUsed,
                 "the session ended normally and used every typed line");

    out << "\nStep 3: open course 1, and cancel every exercise operation the same way.\n";
    const Snapshot beforeExercises = takeSnapshot(workspace.root());
    const SessionResult onExercises = runSession(
        {"1", "1",                            // open course 1
         "1", "/c",                           // open an exercise: cancel at the question
         "3", "/c",                           // add an exercise: cancel at the name
         "3", "x",  "/c",                     // add an exercise: cancel at the short description
         "3", "x",  "short",   "/c",          // add an exercise: cancel at the full description
         "4", "/c",                           // update an exercise: cancel at the question
         "4", "1",  "renamed", "/c",          // update an exercise: cancel after the first field
         "4", "1",  "renamed", "short", "/c", // update an exercise: cancel at the last field
         "5", "/c",                           // delete an exercise: cancel at the question
         "6", "/c",                           // move an exercise: cancel at the question
         "6", "1",  "/c",                     // move an exercise: cancel at the new position
         "2", "/c",                           // set the default exercise: cancel at the menu
         "2", "1",  "/c",                     // set the default exercise: cancel at the question
         "7",                                 // back to the courses screen
         "7"},                                // exit
        repository, courses, exercises, defaults, runner, workspace, out);
    checks.check(takeSnapshot(workspace.root()) == beforeExercises,
                 "the workspace is exactly as it was before (every folder and file)");
    checks.check(contains(onExercises.text, "Enter exercise number " + hint + ": "),
                 "the questions that choose an exercise show the cancel hint");
    checks.check(!contains(onExercises.text, "successfully") &&
                     !contains(onExercises.text, "Default exercise set."),
                 "no success message was shown");
    checks.check(countOccurrences(onExercises.text, enter) == 0,
                 "a cancelled operation does not ask for Enter");
    checks.check(runner.calls.empty(), "cancelling at the question did not run an exercise");
    checks.check(!defaults.loadDefaultExercise(1).has_value(), "no default exercise was saved");
    checks.check(onExercises.exitCode == 0 && onExercises.allInputUsed,
                 "the session ended normally and used every typed line");

    out << "\nStep 4: after a cancel, the same operations work normally.\n";
    const SessionResult afterCancel =
        runSession({"3", "/c",                         // add a course, then cancel
                    "3", "Temp", "short", "full", "",  // add it again (and press Enter)
                    "1", "3",                          // open the new course (position 3)
                    "3", "/c",                         // add an exercise, then cancel
                    "3", "first", "short", "full", "", // add it again (and press Enter)
                    "7",                               // back to the courses screen
                    "7"},                              // exit
                   repository, courses, exercises, defaults, runner, workspace, out);
    checks.check(contains(afterCancel.text, "Course created successfully. Name: Temp"),
                 "the course is created after the cancelled try");
    checks.check(contains(afterCancel.text, "Exercise created successfully. Name: first"),
                 "the exercise is created after the cancelled try");
    checks.check(repository.exists(3) && repository.load(3).name == "Temp",
                 "the new course took the first free number");
    checks.check(repository.load(3).exercises.size() == 1 &&
                     repository.load(3).exercises[0].name == "first",
                 "the new exercise is stored in the new course");
    checks.check(
        fs::is_regular_file(workspace.exerciseDir(3, 1) / FileNaming::headerFileName(3, 1)) &&
            fs::is_regular_file(workspace.exerciseDir(3, 1) / FileNaming::sourceFileName(3, 1)),
                 "its source files were generated");
    checks.check(countOccurrences(afterCancel.text, enter) == 2,
                 "only the two real operations asked for Enter");
    checks.check(afterCancel.exitCode == 0 && afterCancel.allInputUsed,
                 "the session ended normally and used every typed line");

    out << '\n';
    return checks.result();
}

} // namespace exercise_manager::samples
