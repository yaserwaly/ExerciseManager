#include "exercise_manager/samples/Samples.h"

namespace exercise_manager::samples
{

void registerAllSamples(SampleRegistry& registry)
{
    registry.add("courses", "Add, update, move and delete courses with CourseService.",
                 runCourseExample);
}

} // namespace exercise_manager::samples
