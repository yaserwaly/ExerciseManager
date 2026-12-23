/**
 * @example ExerciseExample.cpp
 * Shows how to manage the exercises of a course with `ExerciseService`: add (with the
 * generated `.hpp` and `.cpp` files), update, move and delete.
 *
 * The sample works on a temporary workspace (`SampleWorkspace`), so it never touches
 * real data. Every result is checked with `SampleChecks`, and each check is printed.
 */

#include "exercise_manager/samples/Samples.h"

#include "exercise_manager/CourseService.h"
#include "exercise_manager/Errors.h"
#include "exercise_manager/ExerciseService.h"
#include "exercise_manager/FileNaming.h"
#include "exercise_manager/JsonCourseRepository.h"
#include "exercise_manager/samples/SampleChecks.h"
#include "exercise_manager/samples/SampleWorkspace.h"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace exercise_manager::samples
{

namespace fs = std::filesystem;

namespace
{

std::string readFile(const fs::path& file)
{
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

bool contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

std::vector<int> exerciseNumbers(const ICourseRepository& repository, int courseId)
{
    std::vector<int> numbers;
    for (const Exercise& exercise : repository.load(courseId).exercises)
    {
        numbers.push_back(exercise.number);
    }
    return numbers;
}

// Prints the exercises as the CLI shows them: numbered 1..N in the stored order.
void printExercises(std::ostream& out, const ICourseRepository& repository, int courseId)
{
    const std::vector<Exercise> exercises = repository.load(courseId).exercises;
    if (exercises.empty())
    {
        out << "  (no exercises)\n";
    }
    for (std::size_t i = 0; i < exercises.size(); ++i)
    {
        out << "  [" << i + 1 << "] " << exercises[i].name << "  (exercise number "
            << exercises[i].number << ", class "
            << FileNaming::className(courseId, exercises[i].number) << ")\n";
    }
}

} // namespace

SampleResult runExerciseExample(std::ostream& out)
{
    SampleWorkspace sample("exercises");
    const Workspace& workspace = sample.workspace();
    JsonCourseRepository repository(workspace);
    CourseService courses(repository, workspace);
    ExerciseService exercises(repository, workspace);
    SampleChecks checks(out);

    courses.addCourse("C++ Basics", "Basics of C++", "Basics in full");
    constexpr int kCourse = 1;
    const auto header = [&](int number)
    {
        return workspace.exerciseDir(kCourse, number) / FileNaming::headerFileName(kCourse, number);
    };
    const auto source = [&](int number)
    {
        return workspace.exerciseDir(kCourse, number) / FileNaming::sourceFileName(kCourse, number);
    };

    out << "Step 1: add three exercises. Each one takes the first free number\n"
           "        and gets its own .hpp and .cpp files.\n";
    const int adder = exercises.addExercise(kCourse, "adder", "Adds two numbers",
                                            "Read two numbers and print the sum");
    const int swapper =
        exercises.addExercise(kCourse, "swapper", "Swaps two values", "Swap a and b");
    const int counter = exercises.addExercise(kCourse, "counter", "Counts to ten", "Print 1 to 10");
    printExercises(out, repository, kCourse);
    checks.check(adder == 1 && swapper == 2 && counter == 3, "the numbers are 1, 2 and 3");
    checks.check(fs::is_regular_file(header(1)) && fs::is_regular_file(source(1)),
                 "exercise 1 has its .hpp and .cpp files");
    checks.check(header(1).filename() == "C01Exercise001.hpp",
                 "the file names come from numbers only");

    out << "\nStep 2: look at the generated code of exercise 1.\n";
    const std::string headerText = readFile(header(1));
    const std::string sourceText = readFile(source(1));
    checks.check(contains(headerText, "namespace C01Exercise001 {"),
                 "the header has the namespace C01Exercise001");
    checks.check(contains(headerText, "class ClsC01Exercise001 {"),
                 "the header has the class ClsC01Exercise001");
    checks.check(contains(headerText, "static void Run();"), "the header declares Run()");
    checks.check(contains(sourceText, "Hello from Exercise 1!"),
                 "the source has a starting Run() that prints a message");
    checks.check(!contains(headerText, "{{") && !contains(sourceText, "{{"),
                 "no template placeholder is left in the files");

    out << "\nStep 3: the Core refuses a wrong name and a name that is already used.\n";
    checks.checkThrows<InvalidExerciseNameError>(
        "a name with a forbidden character is refused",
        [&] { exercises.addExercise(kCourse, "bad/name", "x", "y"); });
    checks.checkThrows<DuplicateExerciseError>(
        "a name that another exercise uses is refused",
        [&] { exercises.addExercise(kCourse, "adder", "x", "y"); });
    checks.check(exerciseNumbers(repository, kCourse).size() == 3 && !fs::exists(header(4)) &&
                     !fs::exists(source(4)),
                 "the refused calls added no exercise and no files");

    out << "\nStep 4: update exercise 2. Its number and its files do not change.\n";
    const std::string swapperHeaderBefore = readFile(header(2));
    exercises.updateExercise(kCourse, swapper, "value swapper", "Swaps two values", "Swap a and b");
    printExercises(out, repository, kCourse);
    checks.check(repository.load(kCourse).exercises[1].name == "value swapper",
                 "the new name is stored");
    checks.check(repository.load(kCourse).exercises[1].number == 2,
                 "the exercise number did not change");
    checks.check(readFile(header(2)) == swapperHeaderBefore, "renaming does not touch the files");
    checks.checkThrows<DuplicateExerciseError>(
        "an update cannot take the name of another exercise",
        [&] { exercises.updateExercise(kCourse, swapper, "adder", "x", "y"); });

    out << "\nStep 5: move exercise 3 to position 1. The others shift.\n";
    exercises.moveExercise(kCourse, counter, 1);
    printExercises(out, repository, kCourse);
    checks.check(exerciseNumbers(repository, kCourse) == std::vector<int>({3, 1, 2}),
                 "the stored order is now 3, 1, 2");
    checks.check(fs::is_regular_file(header(1)) && fs::is_regular_file(header(2)) &&
                     fs::is_regular_file(header(3)),
                 "moving changes the order only: every file is still there");
    checks.checkThrows<InvalidPositionError>("a position outside 1..N is refused",
                                             [&] { exercises.moveExercise(kCourse, counter, 4); });

    out << "\nStep 6: delete exercise 1. Its data and its files are removed.\n";
    exercises.deleteExercise(kCourse, adder);
    printExercises(out, repository, kCourse);
    checks.check(exerciseNumbers(repository, kCourse) == std::vector<int>({3, 2}),
                 "the other exercises keep their order");
    checks.check(!fs::exists(header(1)) && !fs::exists(source(1)),
                 "the .hpp and .cpp files of exercise 1 are gone");
    checks.check(fs::is_regular_file(header(2)) && fs::is_regular_file(source(3)),
                 "the files of the other exercises are not touched");
    checks.checkThrows<ExerciseNotFoundError>("deleting a missing exercise is an error",
                                              [&] { exercises.deleteExercise(kCourse, adder); });

    out << "\nStep 7: a deleted number is free again, and the new exercise is listed last.\n";
    const int reused =
        exercises.addExercise(kCourse, "reverser", "Reverses a text", "Reverse a string");
    printExercises(out, repository, kCourse);
    checks.check(reused == 1, "the new exercise reuses number 1");
    checks.check(exerciseNumbers(repository, kCourse) == std::vector<int>({3, 2, 1}),
                 "the new exercise is listed last");
    checks.check(fs::is_regular_file(header(1)) && fs::is_regular_file(source(1)),
                 "its files are generated again");

    out << "\nStep 8: the Core never overwrites your own code.\n";
    {
        fs::create_directories(workspace.exerciseDir(kCourse, 4));
        std::ofstream mine(header(4), std::ios::binary);
        mine << "// my own code";
    }
    checks.checkThrows<WorkspaceError>("adding an exercise whose folder exists is refused",
                                       [&] { exercises.addExercise(kCourse, "mine", "x", "y"); });
    checks.check(readFile(header(4)) == "// my own code", "the existing file is kept as it was");
    checks.check(!fs::exists(source(4)) && exerciseNumbers(repository, kCourse).size() == 3,
                 "nothing else was written and no exercise was added");

    out << '\n';
    return checks.result();
}

} // namespace exercise_manager::samples
