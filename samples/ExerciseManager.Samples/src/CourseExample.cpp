/**
 * @example CourseExample.cpp
 * Shows how to manage courses with `CourseService`: add, update, move and delete.
 *
 * The sample works on a temporary workspace (`SampleWorkspace`), so it never touches
 * real data. Every result is checked with `SampleChecks`, and each check is printed.
 */

#include "exercise_manager/samples/Samples.h"

#include "exercise_manager/CourseService.h"
#include "exercise_manager/Errors.h"
#include "exercise_manager/JsonCourseRepository.h"
#include "exercise_manager/samples/SampleChecks.h"
#include "exercise_manager/samples/SampleWorkspace.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace exercise_manager::samples
{

namespace fs = std::filesystem;

namespace
{

// Prints the courses as the CLI shows them: numbered 1..N in the stored order.
void printCourses(std::ostream& out, const CourseService& courses)
{
    const std::vector<Course> list = courses.listCourses();
    if (list.empty())
    {
        out << "  (no courses)\n";
    }
    for (std::size_t i = 0; i < list.size(); ++i)
    {
        out << "  [" << i + 1 << "] " << list[i].name << "  (course number " << list[i].id << ")\n";
    }
}

} // namespace

SampleResult runCourseExample(std::ostream& out)
{
    SampleWorkspace sample("courses");
    JsonCourseRepository repository(sample.workspace());
    CourseService courses(repository, sample.workspace());
    SampleChecks checks(out);

    out << "Step 1: add three courses. Each one takes the first free number.\n";
    const int first =
        courses.addCourse("C++ Basics", "Basics of C++", "Variables, loops and functions");
    const int second = courses.addCourse("Algorithms", "Sorting", "Sorting and searching");
    const int third = courses.addCourse("Data Structures", "Containers", "Lists and maps");
    printCourses(out, courses);
    checks.check(first == 1 && second == 2 && third == 3, "the numbers are 1, 2 and 3");
    checks.check(repository.listCourseIds() == std::vector<int>({1, 2, 3}),
                 "the courses are stored in creation order");
    checks.check(repository.load(1).fullDescription == "Variables, loops and functions",
                 "the descriptions are stored");

    out << "\nStep 2: the Core refuses a wrong name and a name that is already used.\n";
    checks.checkThrows<InvalidExerciseNameError>("a name with a forbidden character is refused",
                                                 [&] { courses.addCourse("bad/name", "x", "y"); });
    checks.checkThrows<DuplicateCourseError>("a name that another course uses is refused",
                                             [&] { courses.addCourse("Algorithms", "x", "y"); });
    checks.check(courses.listCourses().size() == 3, "nothing was added by the refused calls");

    out << "\nStep 3: update the name and the descriptions of course 2.\n";
    courses.updateCourse(second, "Algorithms and Problem Solving", "Sorting and searching",
                         "Sorting, searching and recursion");
    printCourses(out, courses);
    checks.check(repository.load(second).name == "Algorithms and Problem Solving",
                 "the new name is stored");
    checks.check(repository.load(second).id == second, "the course number did not change");
    checks.checkThrows<DuplicateCourseError>(
        "an update cannot take the name of another course",
        [&] { courses.updateCourse(second, "C++ Basics", "x", "y"); });

    out << "\nStep 4: move course 3 to position 1. The others shift.\n";
    courses.moveCourse(third, 1);
    printCourses(out, courses);
    checks.check(repository.listCourseIds() == std::vector<int>({3, 1, 2}),
                 "the stored order is now 3, 1, 2");
    checks.check(repository.load(third).name == "Data Structures",
                 "moving changes the order only, not the course");

    out << "\nStep 5: delete course 1. Its data and its whole folder are removed.\n";
    checks.check(fs::is_directory(sample.workspace().courseDir(first)),
                 "the course folder exists before the delete");
    courses.deleteCourse(first);
    printCourses(out, courses);
    checks.check(!repository.exists(first), "the course is not stored anymore");
    checks.check(!fs::exists(sample.workspace().courseDir(first)), "the course folder is gone");
    checks.check(repository.listCourseIds() == std::vector<int>({3, 2}),
                 "the other courses keep their order");
    checks.checkThrows<CourseNotFoundError>("deleting a missing course is an error",
                                            [&] { courses.deleteCourse(first); });

    out << "\nStep 6: a deleted number is free again, and the new course is listed last.\n";
    const int reused = courses.addCourse("Templates", "Generic code", "Function templates");
    printCourses(out, courses);
    checks.check(reused == 1, "the new course reuses number 1");
    checks.check(repository.listCourseIds() == std::vector<int>({3, 2, 1}),
                 "the new course is listed last");

    out << '\n';
    return checks.result();
}

} // namespace exercise_manager::samples
