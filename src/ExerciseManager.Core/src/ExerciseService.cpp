#include "exercise_manager/ExerciseService.h"

#include "exercise_manager/Errors.h"
#include "exercise_manager/FileNaming.h"
#include "exercise_manager/NameValidator.h"

#include <algorithm>
#include <vector>
#include <filesystem>
#include <system_error>
#include <utility>

namespace exercise_manager
{

ExerciseService::ExerciseService(ICourseRepository& repository, const Workspace& workspace)
    : m_repository(repository), m_workspace(workspace), m_generator(workspace),
      m_defaults(workspace)
{
}

int ExerciseService::nextExerciseNumber(const Course& course)
{
    std::vector<int> used;
    used.reserve(course.exercises.size());
    for (const Exercise& exercise : course.exercises)
    {
        used.push_back(exercise.number);
    }
    std::sort(used.begin(), used.end());

    int candidate = 1;
    for (const int number : used)
    {
        if (number == candidate)
        {
            ++candidate;
        }
        else if (number > candidate)
        {
            break;
        }
    }

    if (candidate > FileNaming::kMaxExerciseNumber)
    {
        throw InvalidExerciseNameError("The course is full: no free exercise number.");
    }
    return candidate;
}

int ExerciseService::addExercise(int courseId, const std::string& name,
                                 const std::string& description, const std::string& fullDescription)
{
    NameValidator::validate(name);

    Course course = m_repository.load(courseId);

    const bool duplicate =
        std::any_of(course.exercises.begin(), course.exercises.end(),
                    [&name](const Exercise& exercise) { return exercise.name == name; });
    if (duplicate)
    {
        throw DuplicateExerciseError("An exercise with this name already exists.");
    }

    const int number = nextExerciseNumber(course);

    // Files first: if this fails, the stored data is still unchanged.
    m_generator.generateExerciseFiles(courseId, number);

    course.exercises.push_back(Exercise{number, name, description, fullDescription});
    try
    {
        m_repository.save(course);
    }
    catch (...)
    {
        // Do not leave the folder of an exercise that was never stored. The generator
        // refuses an existing folder, so this folder was created by this call.
        std::error_code ignored;
        std::filesystem::remove_all(m_workspace.exerciseDir(courseId, number), ignored);
        throw;
    }
    return number;
}

void ExerciseService::updateExercise(int courseId, int exerciseNumber, const std::string& name,
                                     const std::string& description,
                                     const std::string& fullDescription)
{
    NameValidator::validate(name);

    Course course = m_repository.load(courseId);

    const auto target = std::find_if(course.exercises.begin(), course.exercises.end(),
                                     [exerciseNumber](const Exercise& exercise)
                                     { return exercise.number == exerciseNumber; });
    if (target == course.exercises.end())
    {
        throw ExerciseNotFoundError("Exercise does not exist in this course.");
    }

    const bool duplicate =
        std::any_of(course.exercises.begin(), course.exercises.end(), [&](const Exercise& other)
                    { return other.number != exerciseNumber && other.name == name; });
    if (duplicate)
    {
        throw DuplicateExerciseError("Another exercise already uses this name.");
    }

    target->name = name;
    target->description = description;
    target->fullDescription = fullDescription;
    m_repository.save(course);
}

void ExerciseService::deleteExercise(int courseId, int exerciseNumber)
{
    Course course = m_repository.load(courseId);

    const auto target = std::find_if(course.exercises.begin(), course.exercises.end(),
                                     [exerciseNumber](const Exercise& exercise)
                                     { return exercise.number == exerciseNumber; });
    if (target == course.exercises.end())
    {
        throw ExerciseNotFoundError("Exercise does not exist in this course.");
    }

    // Check the path before changing anything.
    const std::filesystem::path exerciseDir =
        m_workspace.guard().ensureInside(m_workspace.exerciseDir(courseId, exerciseNumber));

    // Data first: a leftover file is better than a listed exercise without files.
    course.exercises.erase(target);
    m_repository.save(course);

    // The number of a deleted exercise is reused, so it must not stay the default.
    // A corrupt defaults file is ignored here: the CLI asks the user to reset it.
    std::optional<int> defaultExercise;
    try
    {
        defaultExercise = m_defaults.loadDefaultExercise(courseId);
    }
    catch (const StorageError&)
    {
        defaultExercise.reset();
    }
    if (defaultExercise == exerciseNumber)
    {
        m_defaults.clearDefaultExercise(courseId);
    }

    // The whole folder goes, including any file the user added. A missing folder is not an
    // error.
    std::error_code error;
    std::filesystem::remove_all(exerciseDir, error);
    if (error)
    {
        throw WorkspaceError("Could not delete the exercise folder.");
    }
}

void ExerciseService::moveExercise(int courseId, int exerciseNumber, int newPosition)
{
    Course course = m_repository.load(courseId);

    const auto target = std::find_if(course.exercises.begin(), course.exercises.end(),
                                     [exerciseNumber](const Exercise& exercise)
                                     { return exercise.number == exerciseNumber; });
    if (target == course.exercises.end())
    {
        throw ExerciseNotFoundError("Exercise does not exist in this course.");
    }

    const int count = static_cast<int>(course.exercises.size());
    if (newPosition < 1 || newPosition > count)
    {
        throw InvalidPositionError("The new position is out of range.");
    }

    const int currentIndex = static_cast<int>(target - course.exercises.begin());
    const int newIndex = newPosition - 1;
    if (currentIndex == newIndex)
    {
        return; // already there: nothing to write
    }

    Exercise moved = std::move(*target);
    course.exercises.erase(target);
    course.exercises.insert(course.exercises.begin() + newIndex, std::move(moved));
    m_repository.save(course);
}

} // namespace exercise_manager
