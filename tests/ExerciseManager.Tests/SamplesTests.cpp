#include "exercise_manager/samples/SampleResult.h"
#include "exercise_manager/samples/SampleWorkspace.h"
#include "exercise_manager/samples/ScriptedConsole.h"
#include "exercise_manager/cli/ConsoleUtils.h"
#include "exercise_manager/samples/SampleRegistry.h"
#include "exercise_manager/samples/SampleChecks.h"
#include "exercise_manager/samples/Samples.h"
#include "exercise_manager/CourseService.h"
#include "exercise_manager/DefaultsStore.h"
#include "exercise_manager/ExerciseService.h"
#include "exercise_manager/JsonCourseRepository.h"
#include "exercise_manager/samples/SampleSession.h"
#include "exercise_manager/samples/SamplesProgram.h"

#include "exercise_manager/Errors.h"
#include "exercise_manager/Workspace.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

using exercise_manager::Workspace;
using exercise_manager::WorkspaceError;
using exercise_manager::samples::SampleResult;
using exercise_manager::samples::SampleStatus;
using exercise_manager::samples::SampleWorkspace;
using exercise_manager::samples::ScriptedConsole;
using exercise_manager::samples::NamedSampleResult;
using exercise_manager::samples::SampleRegistry;
using exercise_manager::samples::SampleChecks;
using exercise_manager::samples::registerAllSamples;
using exercise_manager::samples::runCourseExample;
using exercise_manager::samples::runExerciseExample;
using exercise_manager::samples::runDefaultsExample;
using exercise_manager::samples::runCancelExample;
using exercise_manager::CourseService;
using exercise_manager::DefaultsStore;
using exercise_manager::ExerciseService;
using exercise_manager::JsonCourseRepository;
using exercise_manager::samples::RecordingRunner;
using exercise_manager::samples::runSession;

namespace samples = exercise_manager::samples;

// ---------- SampleResult ----------

TEST(SamplesTests, SampleResultFailsByDefault)
{
    const SampleResult result;

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_TRUE(result.message.empty());
    EXPECT_FALSE(result.isSuccess());
}

TEST(SamplesTests, PassedResultIsASuccessWithoutMessage)
{
    const SampleResult result = SampleResult::passed();

    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_TRUE(result.message.empty());
    EXPECT_TRUE(result.isSuccess());
}

TEST(SamplesTests, FailedResultKeepsItsMessageAndIsNotASuccess)
{
    const SampleResult result = SampleResult::failed("a check was false");

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_EQ(result.message, "a check was false");
    EXPECT_FALSE(result.isSuccess());
}

TEST(SamplesTests, SkippedResultKeepsItsMessageAndIsNotAFailure)
{
    const SampleResult result = SampleResult::skipped("Visual Studio was not found");

    EXPECT_EQ(result.status, SampleStatus::Skipped);
    EXPECT_EQ(result.message, "Visual Studio was not found");
    EXPECT_TRUE(result.isSuccess());
}

// ---------- SampleWorkspace ----------

namespace
{

// Makes sure the environment variables of these tests never leak into other tests.
class SampleWorkspaceTests : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        _putenv_s(SampleWorkspace::kKeepEnvironmentVariable, "");
    }

    void TearDown() override
    {
        _putenv_s(SampleWorkspace::kKeepEnvironmentVariable, "");
        _putenv_s(Workspace::kEnvironmentVariable, "");
    }
};

} // namespace

TEST_F(SampleWorkspaceTests, RootIsInsideTheTempFolderAndNamedAfterTheSample)
{
    const SampleWorkspace sample("courses");

    const fs::path temp = Workspace(fs::temp_directory_path()).root();
    EXPECT_EQ(sample.root().parent_path(), temp);
    EXPECT_EQ(sample.root().filename().string().rfind("em_samples_courses_", 0), 0u);
}

TEST_F(SampleWorkspaceTests, CreatesTheWorkspaceFolders)
{
    const SampleWorkspace sample("folders");

    EXPECT_TRUE(fs::is_directory(sample.workspace().coursesDir()));
    EXPECT_TRUE(fs::is_directory(sample.workspace().sharedDir()));
    EXPECT_TRUE(fs::is_directory(sample.workspace().buildDir()));
}

TEST_F(SampleWorkspaceTests, RemovesItsFolderWhenDestroyed)
{
    fs::path root;
    {
        const SampleWorkspace sample("remove");
        root = sample.root();
        ASSERT_TRUE(fs::is_directory(root));
    }

    EXPECT_FALSE(fs::exists(root));
}

TEST_F(SampleWorkspaceTests, RemovesFilesCreatedInsideItsFolder)
{
    fs::path root;
    {
        const SampleWorkspace sample("files");
        root = sample.root();
        std::ofstream(sample.workspace().sharedDir() / "helper.cpp") << "// helper";
    }

    EXPECT_FALSE(fs::exists(root));
}

TEST_F(SampleWorkspaceTests, RemovesItsFolderEvenWhenTheSampleThrows)
{
    fs::path root;
    try
    {
        const SampleWorkspace sample("throws");
        root = sample.root();
        throw std::runtime_error("the sample failed");
    }
    catch (const std::runtime_error&)
    {
    }

    EXPECT_FALSE(root.empty());
    EXPECT_FALSE(fs::exists(root));
}

TEST_F(SampleWorkspaceTests, TwoWorkspacesWithTheSameNameDoNotShareAFolder)
{
    const SampleWorkspace first("same");
    const SampleWorkspace second("same");

    EXPECT_NE(first.root(), second.root());
    EXPECT_TRUE(fs::is_directory(first.root()));
    EXPECT_TRUE(fs::is_directory(second.root()));
}

TEST_F(SampleWorkspaceTests, KeepsItsFolderWhenTheKeepVariableIsOne)
{
    ASSERT_EQ(_putenv_s(SampleWorkspace::kKeepEnvironmentVariable, "1"), 0);

    fs::path root;
    testing::internal::CaptureStdout();
    {
        const SampleWorkspace sample("keep");
        root = sample.root();
        EXPECT_TRUE(sample.keepsFiles());
    }
    const std::string output = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(fs::is_directory(root));
    EXPECT_NE(output.find(root.string()), std::string::npos);

    std::error_code ignored;
    fs::remove_all(root, ignored);
}

TEST_F(SampleWorkspaceTests, DoesNotKeepItsFolderWhenTheKeepVariableIsNotOne)
{
    ASSERT_EQ(_putenv_s(SampleWorkspace::kKeepEnvironmentVariable, "0"), 0);

    fs::path root;
    {
        const SampleWorkspace sample("nokeep");
        root = sample.root();
        EXPECT_FALSE(sample.keepsFiles());
    }

    EXPECT_FALSE(fs::exists(root));
}

TEST_F(SampleWorkspaceTests, IgnoresTheExerciseWorkspaceVariable)
{
    const fs::path personal = fs::temp_directory_path() / "em_samples_test_personal_workspace";
    std::error_code ignored;
    fs::remove_all(personal, ignored);
    ASSERT_EQ(_putenv_s(Workspace::kEnvironmentVariable, personal.string().c_str()), 0);

    {
        const SampleWorkspace sample("ignore");
        EXPECT_NE(sample.root(), Workspace(personal).root());
    }

    EXPECT_FALSE(fs::exists(personal));
}

TEST_F(SampleWorkspaceTests, RejectsNamesThatCouldBreakThePath)
{
    const std::string tooLong(33, 'a');
    const std::string names[] = {"", "a/b", "a\\b", "..", "a b", "a:b", tooLong};

    for (const std::string& name : names)
    {
        EXPECT_THROW(SampleWorkspace{name}, WorkspaceError) << "name: " << name;
    }
}

TEST_F(SampleWorkspaceTests, AcceptsLettersDigitsDashAndUnderscore)
{
    EXPECT_NO_THROW(SampleWorkspace{"build-2_a"});
}

// ---------- ScriptedConsole ----------

TEST(ScriptedConsoleTests, ReadLineReturnsTheLinesInOrder)
{
    std::ostringstream output;
    ScriptedConsole console({"first", "second"}, output);

    std::string line;
    ASSERT_TRUE(console.readLine(line));
    EXPECT_EQ(line, "first");
    ASSERT_TRUE(console.readLine(line));
    EXPECT_EQ(line, "second");
}

TEST(ScriptedConsoleTests, ReadLineReturnsFalseWhenTheLinesAreFinished)
{
    std::ostringstream output;
    ScriptedConsole console({"only"}, output);

    std::string line;
    ASSERT_TRUE(console.readLine(line));
    EXPECT_FALSE(console.readLine(line));
    EXPECT_FALSE(console.readLine(line));
}

TEST(ScriptedConsoleTests, ReadLineEchoesTheLineAfterThePrompt)
{
    std::ostringstream output;
    ScriptedConsole console({"bob"}, output);

    console.write("Name: ");
    std::string line;
    console.readLine(line);

    EXPECT_EQ(output.str(), "Name: bob\n");
}

TEST(ScriptedConsoleTests, AnEmptyLineIsEchoedAsAnEmptyLine)
{
    std::ostringstream output;
    ScriptedConsole console({""}, output);

    console.write("Press Enter to continue...");
    std::string line;
    ASSERT_TRUE(console.readLine(line));

    EXPECT_TRUE(line.empty());
    EXPECT_EQ(output.str(), "Press Enter to continue...\n");
}

TEST(ScriptedConsoleTests, WriteAndWriteLineGoToTheOutput)
{
    std::ostringstream output;
    ScriptedConsole console({}, output);

    console.write("a");
    console.writeLine("b");
    console.writeLine("");

    EXPECT_EQ(output.str(), "ab\n\n");
}

TEST(ScriptedConsoleTests, ClearScreenWritesNothing)
{
    std::ostringstream output;
    ScriptedConsole console({}, output);

    console.writeLine("before");
    console.clearScreen();

    EXPECT_EQ(output.str(), "before\n");
}

TEST(ScriptedConsoleTests, TheEndOfTheInputWritesNothing)
{
    std::ostringstream output;
    ScriptedConsole console({}, output);

    std::string line;
    EXPECT_FALSE(console.readLine(line));

    EXPECT_TRUE(output.str().empty());
}

TEST(ScriptedConsoleTests, AllInputUsedTellsIfLinesAreLeft)
{
    std::ostringstream output;
    ScriptedConsole console({"a", "b"}, output);

    EXPECT_FALSE(console.allInputUsed());
    EXPECT_EQ(console.remainingLines(), 2u);

    std::string line;
    console.readLine(line);
    EXPECT_FALSE(console.allInputUsed());
    EXPECT_EQ(console.remainingLines(), 1u);

    console.readLine(line);
    EXPECT_TRUE(console.allInputUsed());
    EXPECT_EQ(console.remainingLines(), 0u);
}

TEST(ScriptedConsoleTests, WorksWithTheConsoleHelpersOfTheCli)
{
    std::ostringstream output;
    ScriptedConsole console({"9", "3"}, output);

    const auto number = exercise_manager::cli::ConsoleUtils::readNumber(console, "Choose: ", 1, 5);

    EXPECT_EQ(number, 3);
    EXPECT_EQ(output.str(), "Choose: 9\n"
                            "Invalid input. Please enter a number between 1 and 5.\n"
                            "Choose: 3\n");
    EXPECT_TRUE(console.allInputUsed());
}

// ---------- SampleRegistry ----------

namespace
{

bool contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

} // namespace

TEST(SampleRegistryTests, AnEmptyRegistryHasNoSamples)
{
    const SampleRegistry registry;

    EXPECT_TRUE(registry.entries().empty());
    EXPECT_FALSE(registry.contains("courses"));
}

TEST(SampleRegistryTests, AddedSamplesAreFoundAndKeepTheirOrder)
{
    SampleRegistry registry;
    registry.add("b-second", "second", [](std::ostream&) { return SampleResult::passed(); });
    registry.add("a_first", "first", [](std::ostream&) { return SampleResult::passed(); });

    ASSERT_EQ(registry.entries().size(), 2u);
    EXPECT_EQ(registry.entries()[0].name, "b-second");
    EXPECT_EQ(registry.entries()[0].description, "second");
    EXPECT_EQ(registry.entries()[1].name, "a_first");
    EXPECT_TRUE(registry.contains("b-second"));
    EXPECT_TRUE(registry.contains("a_first"));
    EXPECT_FALSE(registry.contains("missing"));
}

TEST(SampleRegistryTests, AddRejectsADuplicateName)
{
    SampleRegistry registry;
    registry.add("same", "one", [](std::ostream&) { return SampleResult::passed(); });

    EXPECT_THROW(registry.add("same", "two", [](std::ostream&) { return SampleResult::passed(); }),
                 std::invalid_argument);
    EXPECT_EQ(registry.entries().size(), 1u);
}

TEST(SampleRegistryTests, AddRejectsNamesThatAreNotValid)
{
    SampleRegistry registry;
    const std::string tooLong(33, 'a');
    const std::string names[] = {"", "a b", "a/b", "..", "a:b", tooLong};

    for (const std::string& name : names)
    {
        EXPECT_THROW(registry.add(name, "x", [](std::ostream&) { return SampleResult::passed(); }),
                     std::invalid_argument)
            << "name: " << name;
    }
    EXPECT_TRUE(registry.entries().empty());
}

TEST(SampleRegistryTests, AddRejectsAnEmptyFunction)
{
    SampleRegistry registry;

    EXPECT_THROW(registry.add("empty", "x", exercise_manager::samples::SampleFunction{}),
                 std::invalid_argument);
    EXPECT_TRUE(registry.entries().empty());
}

TEST(SampleRegistryTests, RunCallsTheSampleAndReturnsItsResult)
{
    SampleRegistry registry;
    bool called = false;
    registry.add("one", "d",
                 [&called](std::ostream& out)
                 {
                     called = true;
                     out << "inside the sample\n";
                     return SampleResult::passed();
                 });
    std::ostringstream output;

    const SampleResult result = registry.run("one", output);

    EXPECT_TRUE(called);
    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_TRUE(contains(output.str(), "inside the sample\n"));
}

TEST(SampleRegistryTests, RunPrintsAHeaderAndAPassedLine)
{
    SampleRegistry registry;
    registry.add("one", "Shows one thing.", [](std::ostream&) { return SampleResult::passed(); });
    std::ostringstream output;

    registry.run("one", output);

    EXPECT_EQ(output.str(), "=== Sample: one ===\n"
                            "Shows one thing.\n\n"
                            "=== one: PASSED ===\n\n");
}

TEST(SampleRegistryTests, RunPrintsTheMessageOfAFailedSample)
{
    SampleRegistry registry;
    registry.add("one", "",
                 [](std::ostream&) { return SampleResult::failed("a check was false"); });
    std::ostringstream output;

    const SampleResult result = registry.run("one", output);

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_TRUE(contains(output.str(), "=== one: FAILED: a check was false ===\n"));
}

TEST(SampleRegistryTests, RunPrintsTheMessageOfASkippedSample)
{
    SampleRegistry registry;
    registry.add("one", "", [](std::ostream&) { return SampleResult::skipped("no compiler"); });
    std::ostringstream output;

    const SampleResult result = registry.run("one", output);

    EXPECT_EQ(result.status, SampleStatus::Skipped);
    EXPECT_TRUE(contains(output.str(), "=== one: SKIPPED: no compiler ===\n"));
}

TEST(SampleRegistryTests, RunTurnsAnExceptionIntoAFailedResult)
{
    SampleRegistry registry;
    registry.add("boom", "",
                 [](std::ostream&) -> SampleResult { throw std::runtime_error("boom"); });
    std::ostringstream output;

    const SampleResult result = registry.run("boom", output);

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_TRUE(contains(result.message, "boom"));
    EXPECT_TRUE(contains(output.str(), "=== boom: FAILED: "));
}

TEST(SampleRegistryTests, RunTurnsAnUnknownExceptionIntoAFailedResult)
{
    SampleRegistry registry;
    registry.add("odd", "", [](std::ostream&) -> SampleResult { throw 42; });
    std::ostringstream output;

    EXPECT_EQ(registry.run("odd", output).status, SampleStatus::Failed);
}

TEST(SampleRegistryTests, RunOfAnUnknownNameFailsWithoutRunningAnything)
{
    SampleRegistry registry;
    bool called = false;
    registry.add("one", "",
                 [&called](std::ostream&)
                 {
                     called = true;
                     return SampleResult::passed();
                 });
    std::ostringstream output;

    const SampleResult result = registry.run("missing", output);

    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_TRUE(contains(result.message, "missing"));
    EXPECT_FALSE(called);
    EXPECT_TRUE(output.str().empty());
}

TEST(SampleRegistryTests, RunAllRunsEverySampleInOrderEvenAfterAFailure)
{
    SampleRegistry registry;
    registry.add("one", "", [](std::ostream&) { return SampleResult::passed(); });
    registry.add("two", "", [](std::ostream&) { return SampleResult::failed("bad"); });
    registry.add("three", "", [](std::ostream&) { return SampleResult::skipped("later"); });
    std::ostringstream output;

    const std::vector<NamedSampleResult> results = registry.runAll(output);

    ASSERT_EQ(results.size(), 3u);
    EXPECT_EQ(results[0].name, "one");
    EXPECT_EQ(results[0].result.status, SampleStatus::Passed);
    EXPECT_EQ(results[1].name, "two");
    EXPECT_EQ(results[1].result.status, SampleStatus::Failed);
    EXPECT_EQ(results[2].name, "three");
    EXPECT_EQ(results[2].result.status, SampleStatus::Skipped);
}

// ---------- SampleChecks ----------

TEST(SampleChecksTests, NewChecksHaveNoFailures)
{
    std::ostringstream output;
    const SampleChecks checks(output);

    EXPECT_EQ(checks.total(), 0u);
    EXPECT_EQ(checks.failed(), 0u);
    EXPECT_TRUE(checks.allPassed());
    EXPECT_EQ(checks.result().status, SampleStatus::Passed);
    EXPECT_TRUE(output.str().empty());
}

TEST(SampleChecksTests, APassingCheckIsPrintedAsOk)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.check(true, "a thing is true");

    EXPECT_EQ(output.str(), "  [ok]   a thing is true\n");
    EXPECT_EQ(checks.total(), 1u);
    EXPECT_EQ(checks.failed(), 0u);
    EXPECT_TRUE(checks.allPassed());
}

TEST(SampleChecksTests, AFailingCheckIsPrintedAsFailAndCounted)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.check(false, "a thing is true");

    EXPECT_EQ(output.str(), "  [FAIL] a thing is true\n");
    EXPECT_EQ(checks.total(), 1u);
    EXPECT_EQ(checks.failed(), 1u);
    EXPECT_FALSE(checks.allPassed());
}

TEST(SampleChecksTests, AFailedCheckDoesNotStopTheNextChecks)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.check(true, "a");
    checks.check(false, "b");
    checks.check(true, "c");

    EXPECT_EQ(checks.total(), 3u);
    EXPECT_EQ(checks.failed(), 1u);
    EXPECT_EQ(output.str(), "  [ok]   a\n  [FAIL] b\n  [ok]   c\n");
}

TEST(SampleChecksTests, TheResultIsFailedWithTheCountAndTheFirstFailure)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.check(true, "a");
    checks.check(false, "b");
    checks.check(false, "c");

    const SampleResult result = checks.result();
    EXPECT_EQ(result.status, SampleStatus::Failed);
    EXPECT_EQ(result.message, "2 of 3 checks failed. First: b");
}

TEST(SampleChecksTests, AllPassingChecksGiveAPassedResult)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.check(true, "a");
    checks.check(true, "b");

    EXPECT_EQ(checks.result().status, SampleStatus::Passed);
    EXPECT_TRUE(checks.result().message.empty());
}

TEST(SampleChecksTests, CheckThrowsPassesWhenTheErrorIsThrown)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.checkThrows<std::runtime_error>("it throws", [] { throw std::runtime_error("x"); });

    EXPECT_TRUE(checks.allPassed());
    EXPECT_EQ(output.str(), "  [ok]   it throws\n");
}

TEST(SampleChecksTests, CheckThrowsFailsWhenNothingIsThrown)
{
    std::ostringstream output;
    SampleChecks checks(output);

    checks.checkThrows<std::runtime_error>("it throws", [] {});

    EXPECT_FALSE(checks.allPassed());
    EXPECT_EQ(output.str(), "  [FAIL] it throws\n");
}

TEST(SampleChecksTests, CheckThrowsLetsAnotherTypeOfErrorThrough)
{
    std::ostringstream output;
    SampleChecks checks(output);

    EXPECT_THROW(checks.checkThrows<std::runtime_error>("it throws",
                                                        [] { throw std::logic_error("other"); }),
                 std::logic_error);
    EXPECT_EQ(checks.total(), 0u);
}

// ---------- CourseExample ----------

TEST(CourseExampleTests, PassesAndShowsEveryStep)
{
    std::ostringstream output;

    const SampleResult result = runCourseExample(output);

    EXPECT_EQ(result.status, SampleStatus::Passed) << result.message << "\n" << output.str();
    EXPECT_NE(output.str().find("[ok]"), std::string::npos);
    EXPECT_EQ(output.str().find("[FAIL]"), std::string::npos);
    EXPECT_NE(output.str().find("Step 6:"), std::string::npos);
}

TEST(CourseExampleTests, IgnoresTheExerciseWorkspaceVariable)
{
    const fs::path personal = fs::temp_directory_path() / "em_samples_test_course_personal";
    std::error_code ignored;
    fs::remove_all(personal, ignored);
    ASSERT_EQ(_putenv_s(Workspace::kEnvironmentVariable, personal.string().c_str()), 0);

    std::ostringstream output;
    const SampleResult result = runCourseExample(output);
    _putenv_s(Workspace::kEnvironmentVariable, "");

    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_FALSE(fs::exists(personal));
}

TEST(CourseExampleTests, LeavesNoTemporaryFolderBehind)
{
    auto countFolders = []
    {
        std::size_t count = 0;
        for (const fs::directory_entry& entry : fs::directory_iterator(fs::temp_directory_path()))
        {
            if (entry.path().filename().string().rfind("em_samples_courses_", 0) == 0)
            {
                ++count;
            }
        }
        return count;
    };
    const std::size_t before = countFolders();

    std::ostringstream output;
    runCourseExample(output);

    EXPECT_EQ(countFolders(), before);
}

TEST(CourseExampleTests, IsRegisteredAsCoursesAndPassesThroughTheRegistry)
{
    SampleRegistry registry;
    registerAllSamples(registry);
    std::ostringstream output;

    ASSERT_TRUE(registry.contains("courses"));
    EXPECT_EQ(registry.run("courses", output).status, SampleStatus::Passed);
}

// ---------- ExerciseExample ----------

TEST(ExerciseExampleTests, PassesAndShowsEveryStep)
{
    std::ostringstream output;

    const SampleResult result = runExerciseExample(output);

    EXPECT_EQ(result.status, SampleStatus::Passed) << result.message << "\n" << output.str();
    EXPECT_NE(output.str().find("[ok]"), std::string::npos);
    EXPECT_EQ(output.str().find("[FAIL]"), std::string::npos);
    EXPECT_NE(output.str().find("Step 8:"), std::string::npos);
}

TEST(ExerciseExampleTests, IgnoresTheExerciseWorkspaceVariable)
{
    const fs::path personal = fs::temp_directory_path() / "em_samples_test_exercise_personal";
    std::error_code ignored;
    fs::remove_all(personal, ignored);
    ASSERT_EQ(_putenv_s(Workspace::kEnvironmentVariable, personal.string().c_str()), 0);

    std::ostringstream output;
    const SampleResult result = runExerciseExample(output);
    _putenv_s(Workspace::kEnvironmentVariable, "");

    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_FALSE(fs::exists(personal));
}

TEST(ExerciseExampleTests, LeavesNoTemporaryFolderBehind)
{
    auto countFolders = []
    {
        std::size_t count = 0;
        for (const fs::directory_entry& entry : fs::directory_iterator(fs::temp_directory_path()))
        {
            if (entry.path().filename().string().rfind("em_samples_exercises_", 0) == 0)
            {
                ++count;
            }
        }
        return count;
    };
    const std::size_t before = countFolders();

    std::ostringstream output;
    runExerciseExample(output);

    EXPECT_EQ(countFolders(), before);
}

TEST(ExerciseExampleTests, IsRegisteredAfterCoursesAndPassesThroughTheRegistry)
{
    SampleRegistry registry;
    registerAllSamples(registry);
    std::ostringstream output;

    ASSERT_GE(registry.entries().size(), 2u);
    EXPECT_EQ(registry.entries()[0].name, "courses");
    EXPECT_EQ(registry.entries()[1].name, "exercises");
    EXPECT_EQ(registry.run("exercises", output).status, SampleStatus::Passed);
}

// ---------- DefaultsExample ----------

TEST(DefaultsExampleTests, PassesAndShowsTheConsoleSessions)
{
    std::ostringstream output;

    const SampleResult result = runDefaultsExample(output);

    EXPECT_EQ(result.status, SampleStatus::Passed) << result.message << "\n" << output.str();
    EXPECT_NE(output.str().find("[ok]"), std::string::npos);
    EXPECT_EQ(output.str().find("[FAIL]"), std::string::npos);
    EXPECT_NE(output.str().find("----- console session starts -----"), std::string::npos);
    EXPECT_NE(output.str().find("Step 7:"), std::string::npos);
}

TEST(DefaultsExampleTests, IgnoresTheExerciseWorkspaceVariable)
{
    const fs::path personal = fs::temp_directory_path() / "em_samples_test_defaults_personal";
    std::error_code ignored;
    fs::remove_all(personal, ignored);
    ASSERT_EQ(_putenv_s(Workspace::kEnvironmentVariable, personal.string().c_str()), 0);

    std::ostringstream output;
    const SampleResult result = runDefaultsExample(output);
    _putenv_s(Workspace::kEnvironmentVariable, "");

    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_FALSE(fs::exists(personal));
}

TEST(DefaultsExampleTests, LeavesNoTemporaryFolderBehind)
{
    auto countFolders = []
    {
        std::size_t count = 0;
        for (const fs::directory_entry& entry : fs::directory_iterator(fs::temp_directory_path()))
        {
            if (entry.path().filename().string().rfind("em_samples_defaults_", 0) == 0)
            {
                ++count;
            }
        }
        return count;
    };
    const std::size_t before = countFolders();

    std::ostringstream output;
    runDefaultsExample(output);

    EXPECT_EQ(countFolders(), before);
}

TEST(DefaultsExampleTests, IsRegisteredThirdAndPassesThroughTheRegistry)
{
    SampleRegistry registry;
    registerAllSamples(registry);
    std::ostringstream output;

    ASSERT_GE(registry.entries().size(), 3u);
    EXPECT_EQ(registry.entries()[2].name, "defaults");
    EXPECT_EQ(registry.run("defaults", output).status, SampleStatus::Passed);
}

// ---------- SampleSession ----------

namespace
{

// A temporary workspace with the real storage and services, for the session tests.
struct SessionFixture
{
    SampleWorkspace sample{"session"};
    JsonCourseRepository repository{sample.workspace()};
    CourseService courses{repository, sample.workspace()};
    ExerciseService exercises{repository, sample.workspace()};
    DefaultsStore defaults{sample.workspace()};
    RecordingRunner runner;
};

} // namespace

TEST(SampleSessionTests, RecordingRunnerRecordsEveryCallAndReturnsExitCodeZero)
{
    RecordingRunner runner;

    EXPECT_EQ(runner.buildAndRun(1, 2).exitCode, 0);
    EXPECT_EQ(runner.buildAndRun(3, 4).exitCode, 0);

    EXPECT_EQ(runner.calls, samples::Calls({{1, 2}, {3, 4}}));
}

TEST(SampleSessionTests, RunSessionReturnsTheTextTheExitCodeAndTheInputState)
{
    SessionFixture f;
    std::ostringstream out;

    const samples::SessionResult result =
        runSession({"7"}, f.repository, f.courses, f.exercises, f.defaults, f.runner,
                   f.sample.workspace(), out);

    EXPECT_EQ(result.exitCode, 0);
    EXPECT_TRUE(result.allInputUsed);
    EXPECT_TRUE(samples::contains(result.text, "[1] Open course\n"));
    EXPECT_TRUE(samples::contains(result.text, "Choose option [1-7]: 7\n"));
}

TEST(SampleSessionTests, RunSessionPrintsTheSessionBetweenTwoMarkers)
{
    SessionFixture f;
    std::ostringstream out;

    const samples::SessionResult result =
        runSession({"7"}, f.repository, f.courses, f.exercises, f.defaults, f.runner,
                   f.sample.workspace(), out);

    EXPECT_TRUE(
        samples::appearsBefore(out.str(), "----- console session starts -----\n", result.text));
    EXPECT_TRUE(
        samples::appearsBefore(out.str(), result.text, "----- console session ends -----\n"));
}

TEST(SampleSessionTests, RunSessionReportsLinesThatWereNotUsed)
{
    SessionFixture f;
    std::ostringstream out;

    const samples::SessionResult result =
        runSession({"7", "7"}, f.repository, f.courses, f.exercises, f.defaults, f.runner,
                   f.sample.workspace(), out);

    EXPECT_EQ(result.exitCode, 0);
    EXPECT_FALSE(result.allInputUsed);
}

TEST(SampleSessionTests, ContainsFindsAPartOfATextAndNothingElse)
{
    EXPECT_TRUE(samples::contains("abc def", "c d"));
    EXPECT_FALSE(samples::contains("abc def", "xyz"));
}

TEST(SampleSessionTests, CountOccurrencesCountsSeparateMatchesOnly)
{
    EXPECT_EQ(samples::countOccurrences("ab ab ab", "ab"), 3u);
    EXPECT_EQ(samples::countOccurrences("aaaa", "aa"), 2u);
    EXPECT_EQ(samples::countOccurrences("abc", "x"), 0u);
    EXPECT_EQ(samples::countOccurrences("abc", ""), 0u);
}

TEST(SampleSessionTests, AppearsBeforeNeedsBothPartsInTheRightOrder)
{
    EXPECT_TRUE(samples::appearsBefore("one two", "one", "two"));
    EXPECT_FALSE(samples::appearsBefore("two one", "one", "two"));
    EXPECT_FALSE(samples::appearsBefore("one", "one", "two"));
    EXPECT_FALSE(samples::appearsBefore("two", "one", "two"));
}

// ---------- CancelExample ----------

TEST(CancelExampleTests, PassesAndShowsTheConsoleSessions)
{
    std::ostringstream output;

    const SampleResult result = runCancelExample(output);

    EXPECT_EQ(result.status, SampleStatus::Passed) << result.message << "\n" << output.str();
    EXPECT_NE(output.str().find("[ok]"), std::string::npos);
    EXPECT_EQ(output.str().find("[FAIL]"), std::string::npos);
    EXPECT_NE(output.str().find("----- console session starts -----"), std::string::npos);
    EXPECT_NE(output.str().find("Step 4:"), std::string::npos);
}

TEST(CancelExampleTests, IgnoresTheExerciseWorkspaceVariable)
{
    const fs::path personal = fs::temp_directory_path() / "em_samples_test_cancel_personal";
    std::error_code ignored;
    fs::remove_all(personal, ignored);
    ASSERT_EQ(_putenv_s(Workspace::kEnvironmentVariable, personal.string().c_str()), 0);

    std::ostringstream output;
    const SampleResult result = runCancelExample(output);
    _putenv_s(Workspace::kEnvironmentVariable, "");

    EXPECT_EQ(result.status, SampleStatus::Passed);
    EXPECT_FALSE(fs::exists(personal));
}

TEST(CancelExampleTests, LeavesNoTemporaryFolderBehind)
{
    auto countFolders = []
    {
        std::size_t count = 0;
        for (const fs::directory_entry& entry : fs::directory_iterator(fs::temp_directory_path()))
        {
            if (entry.path().filename().string().rfind("em_samples_cancel_", 0) == 0)
            {
                ++count;
            }
        }
        return count;
    };
    const std::size_t before = countFolders();

    std::ostringstream output;
    runCancelExample(output);

    EXPECT_EQ(countFolders(), before);
}

TEST(CancelExampleTests, IsRegisteredFourthAndPassesThroughTheRegistry)
{
    SampleRegistry registry;
    registerAllSamples(registry);
    std::ostringstream output;

    ASSERT_GE(registry.entries().size(), 4u);
    EXPECT_EQ(registry.entries()[3].name, "cancel");
    EXPECT_EQ(registry.run("cancel", output).status, SampleStatus::Passed);
}

// ---------- BuildExample ----------

TEST(BuildExampleTests, IsRegisteredFifthAndHasADescription)
{
    SampleRegistry registry;
    registerAllSamples(registry);

    ASSERT_EQ(registry.entries().size(), 5u);
    EXPECT_EQ(registry.entries()[4].name, "build");
    EXPECT_FALSE(registry.entries()[4].description.empty());
}

TEST(BuildExampleTests, RegisterAllSamplesAddsEverySampleOnce)
{
    SampleRegistry registry;
    registerAllSamples(registry);

    const char* const names[] = {"courses", "exercises", "defaults", "cancel", "build"};
    ASSERT_EQ(registry.entries().size(), 5u);
    for (std::size_t i = 0; i < 5; ++i)
    {
        EXPECT_EQ(registry.entries()[i].name, names[i]);
    }
    EXPECT_THROW(registerAllSamples(registry), std::invalid_argument);
}

// ---------- statusText ----------

TEST(SamplesTests, StatusTextIsTheUpperCaseNameOfTheStatus)
{
    EXPECT_STREQ(exercise_manager::samples::statusText(SampleStatus::Passed), "PASSED");
    EXPECT_STREQ(exercise_manager::samples::statusText(SampleStatus::Skipped), "SKIPPED");
    EXPECT_STREQ(exercise_manager::samples::statusText(SampleStatus::Failed), "FAILED");
}

// ---------- SamplesProgram ----------

namespace
{

struct ProgramRun
{
    int exitCode = -1;
    std::string out;
    std::string err;
};

// Fake samples that only record that they ran: alpha passes, beta is skipped, and gamma
// (only if asked) fails.
SampleRegistry makeProgramRegistry(std::vector<std::string>& ran, bool withFailure)
{
    SampleRegistry registry;
    registry.add("alpha", "First sample.",
                 [&ran](std::ostream& out)
                 {
                     ran.push_back("alpha");
                     out << "alpha ran\n";
                     return SampleResult::passed();
                 });
    if (withFailure)
    {
        registry.add("gamma", "Fails.",
                     [&ran](std::ostream&)
                     {
                         ran.push_back("gamma");
                         return SampleResult::failed("a check was false");
                     });
    }
    registry.add("beta", "Second sample.",
                 [&ran](std::ostream&)
                 {
                     ran.push_back("beta");
                     return SampleResult::skipped("no compiler");
                 });
    return registry;
}

ProgramRun runProgram(const std::vector<std::string>& arguments, const SampleRegistry& registry)
{
    std::ostringstream out;
    std::ostringstream err;
    ProgramRun run;
    run.exitCode = samples::runSamplesProgram(arguments, registry, out, err);
    run.out = out.str();
    run.err = err.str();
    return run;
}

} // namespace

TEST(SamplesProgramTests, NoArgumentRunsEverySampleInOrderAndSucceeds)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSuccess);
    EXPECT_EQ(ran, (std::vector<std::string>{"alpha", "beta"}));
    EXPECT_TRUE(contains(run.out, "alpha ran\n"));
    EXPECT_TRUE(contains(run.out, "=== Summary ===\n"));
    EXPECT_TRUE(contains(run.out, "1 passed, 1 skipped, 0 failed\n"));
    EXPECT_TRUE(run.err.empty());
}

TEST(SamplesProgramTests, AFailedSampleGivesExitCodeOneAndTheOthersStillRun)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, true);

    const ProgramRun run = runProgram({}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSampleFailed);
    EXPECT_EQ(ran, (std::vector<std::string>{"alpha", "gamma", "beta"}));
    EXPECT_TRUE(contains(run.out, "gamma: a check was false\n"));
    EXPECT_TRUE(contains(run.out, "1 passed, 1 skipped, 1 failed\n"));
}

TEST(SamplesProgramTests, TheSummaryShowsTheReasonOfASkippedSample)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({}, registry);

    EXPECT_TRUE(contains(run.out, "SKIPPED"));
    EXPECT_TRUE(contains(run.out, "beta: no compiler\n"));
}

TEST(SamplesProgramTests, ListShowsNamesAndDescriptionsAndRunsNothing)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({"--list"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSuccess);
    EXPECT_TRUE(ran.empty());
    EXPECT_TRUE(contains(run.out, "alpha"));
    EXPECT_TRUE(contains(run.out, "First sample."));
    EXPECT_TRUE(contains(run.out, "beta"));
    EXPECT_TRUE(contains(run.out, "Second sample."));
    EXPECT_FALSE(contains(run.out, "=== Summary ==="));
}

TEST(SamplesProgramTests, OnlyRunsTheChosenSampleAndNothingElse)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, true);

    const ProgramRun run = runProgram({"--only=beta"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSuccess);
    EXPECT_EQ(ran, (std::vector<std::string>{"beta"}));
    EXPECT_TRUE(contains(run.out, "0 passed, 1 skipped, 0 failed\n"));
}

TEST(SamplesProgramTests, OnlyWithAFailingSampleGivesExitCodeOne)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, true);

    const ProgramRun run = runProgram({"--only=gamma"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSampleFailed);
    EXPECT_EQ(ran, (std::vector<std::string>{"gamma"}));
}

TEST(SamplesProgramTests, OnlyWithAnUnknownNameIsAUsageErrorAndRunsNothing)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({"--only=nope"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitUsageError);
    EXPECT_TRUE(ran.empty());
    EXPECT_TRUE(run.out.empty());
    EXPECT_TRUE(contains(run.err, "Unknown sample: nope"));
    EXPECT_TRUE(contains(run.err, "Available samples: alpha, beta"));
}

TEST(SamplesProgramTests, OnlyWithoutANameIsAUsageError)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({"--only="}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitUsageError);
    EXPECT_TRUE(ran.empty());
    EXPECT_TRUE(contains(run.err, "--only needs the name of a sample"));
}

TEST(SamplesProgramTests, AnUnknownArgumentIsAUsageErrorWithTheUsageText)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({"--whatever"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitUsageError);
    EXPECT_TRUE(ran.empty());
    EXPECT_TRUE(run.out.empty());
    EXPECT_TRUE(contains(run.err, "Unknown argument: --whatever"));
    EXPECT_TRUE(contains(run.err, "Usage: ExerciseManager.Samples.App"));
}

TEST(SamplesProgramTests, MoreThanOneArgumentIsAUsageError)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({"--list", "--only=alpha"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitUsageError);
    EXPECT_TRUE(ran.empty());
    EXPECT_TRUE(contains(run.err, "Too many arguments."));
}

TEST(SamplesProgramTests, HelpShowsTheUsageOnTheOutputAndSucceeds)
{
    std::vector<std::string> ran;
    const SampleRegistry registry = makeProgramRegistry(ran, false);

    const ProgramRun run = runProgram({"--help"}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSuccess);
    EXPECT_TRUE(ran.empty());
    EXPECT_TRUE(run.err.empty());
    EXPECT_TRUE(contains(run.out, "Usage: ExerciseManager.Samples.App"));
    EXPECT_TRUE(contains(run.out, "EXERCISE_SAMPLES_KEEP=1"));
}

TEST(SamplesProgramTests, AnEmptyRegistryRunsNothingAndSucceeds)
{
    const SampleRegistry registry;

    const ProgramRun run = runProgram({}, registry);

    EXPECT_EQ(run.exitCode, samples::kExitSuccess);
    EXPECT_TRUE(contains(run.out, "0 passed, 0 skipped, 0 failed\n"));
}
