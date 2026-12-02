#include "exercise_manager/samples/Samples.h"

namespace exercise_manager::samples
{

void registerAllSamples(SampleRegistry& registry)
{
    registry.add("courses", "Add, update, move and delete courses with CourseService.",
                 runCourseExample);

    registry.add(
        "exercises",
        "Add (with generated files), update, move and delete exercises with ExerciseService.",
        runExerciseExample);

    registry.add("defaults", "Default course and default exercise: DefaultsStore and the real CLI.",
                 runDefaultsExample);

    registry.add("cancel",
                 "Cancel any operation with /c in the real CLI. The workspace does not change.",
                 runCancelExample);
}

} // namespace exercise_manager::samples
