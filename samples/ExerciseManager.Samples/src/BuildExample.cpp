/**
 * @example BuildExample.cpp
 * Shows how one exercise is built and run on demand with `MsvcBuildRunner`.
 *
 * It builds and runs the exercise that was generated, then an exercise that uses a shared
 * library (every `.cpp` in the `shared` folder is compiled with the exercise), then a
 * build that fails on purpose (the error carries the compiler output), and last the fixed
 * code again.
 *
 * This sample needs Visual Studio with the C++ tools. If it is not installed, the sample
 * is skipped (not failed). The output of the exercise itself goes straight to the console.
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
#include "exercise_manager/MsvcBuildRunner.h"
#include "exercise_manager/samples/SampleChecks.h"
#include "exercise_manager/samples/SampleSession.h"
#include "exercise_manager/samples/SampleWorkspace.h"

#include <filesystem>
#include <fstream>
#include <string>

namespace exercise_manager::samples
{

namespace fs = std::filesystem;

namespace
{

// Writes a text file (and its folder) exactly as given.
void writeFile(const fs::path& file, const std::string& text)
{
    fs::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << text;
}

// A shared library: it lives in the `shared` folder and is compiled with every exercise.
constexpr const char* kSharedHeader = R"code(#pragma once

namespace shared_math {

int sumOf(int a, int b);

}
)code";

constexpr const char* kSharedSource = R"code(#include "MathHelper.h"

namespace shared_math {

int sumOf(int a, int b) {
    return a + b;
}

}
)code";

// The solution written by the user: it uses the shared library.
constexpr const char* kExerciseSource = R"code(#include "C01Exercise001.hpp"
#include "MathHelper.h"

#include <iostream>

namespace C01Exercise001 {

    void ClsC01Exercise001::Run() {
        std::cout << "2 + 3 = " << shared_math::sumOf(2, 3) << "\n";
    }

}
)code";

} // namespace

SampleResult runBuildExample(std::ostream& out)
{
    out << "Looking for Visual Studio with the C++ tools...\n";
    try
    {
        const fs::path vcvarsall = MsvcBuildRunner::findVcvarsall();
        out << "Found: " << vcvarsall.string() << "\n\n";
    }
    catch (const BuildError& error)
    {
        out << "Not found: " << error.what() << "\n\n";
        return SampleResult::skipped(error.what());
    }

    SampleWorkspace sample("build");
    const Workspace& workspace = sample.workspace();
    JsonCourseRepository repository(workspace);
    CourseService courses(repository, workspace);
    ExerciseService exercises(repository, workspace);
    MsvcBuildRunner runner(workspace);
    SampleChecks checks(out);

    constexpr int kCourse = 1;
    constexpr int kNumber = 1;
    const fs::path sourceFile =
        workspace.exerciseDir(kCourse, kNumber) / FileNaming::sourceFileName(kCourse, kNumber);
    const fs::path exeFile = workspace.buildDir() / "exercise.exe";

    out << "Step 1: add a course and an exercise. The generated code is ready to build.\n";
    courses.addCourse("C++ Basics", "Basics of C++", "Basics in full");
    exercises.addExercise(kCourse, "adder", "Adds two numbers", "Print the sum");
    checks.check(fs::is_regular_file(sourceFile), "the exercise source file exists");

    out << "\nStep 2: build and run the generated exercise (the next line is printed by it).\n";
    out.flush();
    const BuildResult generated = runner.buildAndRun(kCourse, kNumber);
    out.flush();
    checks.check(generated.exitCode == 0, "the exercise ran and returned exit code 0");
    checks.check(fs::is_regular_file(exeFile), "the program was built in the build folder");
    checks.check(fs::is_regular_file(workspace.buildDir() / "launcher.cpp"),
                 "a launcher with main() was generated for this run");

    out << "\nStep 3: write your own code with a shared library, then build and run it.\n";
    writeFile(workspace.sharedDir() / "MathHelper.h", kSharedHeader);
    writeFile(workspace.sharedDir() / "MathHelper.cpp", kSharedSource);
    writeFile(sourceFile, kExerciseSource);
    out.flush();
    const BuildResult withShared = runner.buildAndRun(kCourse, kNumber);
    out.flush();
    checks.check(withShared.exitCode == 0,
                 "the exercise built with the .cpp of the shared folder and ran");

    out << "\nStep 4: break the code on purpose. The build fails with the compiler output.\n";
    {
        std::ofstream broken(sourceFile, std::ios::binary | std::ios::app);
        broken << "\nthis is a syntax error\n";
    }
    bool refused = false;
    std::string compilerOutput;
    try
    {
        runner.buildAndRun(kCourse, kNumber);
    }
    catch (const BuildError& error)
    {
        refused = true;
        compilerOutput = error.what();
    }
    out << compilerOutput << '\n';
    checks.check(refused, "a failed build throws BuildError");
    checks.check(contains(compilerOutput, "error C"), "the error carries the compiler output");
    checks.check(!fs::exists(exeFile), "the old program is gone, so it can never run by mistake");

    out << "\nStep 5: fix the code. The same exercise builds and runs again.\n";
    writeFile(sourceFile, kExerciseSource);
    out.flush();
    const BuildResult fixed = runner.buildAndRun(kCourse, kNumber);
    out.flush();
    checks.check(fixed.exitCode == 0, "the fixed exercise ran and returned exit code 0");
    checks.check(fs::is_regular_file(exeFile), "the program was built again");

    out << '\n';
    return checks.result();
}

} // namespace exercise_manager::samples
