#include "exercise_manager/samples/SampleResult.h"
#include "exercise_manager/samples/SampleWorkspace.h"
#include "exercise_manager/samples/ScriptedConsole.h"
#include "exercise_manager/cli/ConsoleUtils.h"

#include "exercise_manager/Errors.h"
#include "exercise_manager/Workspace.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

using exercise_manager::Workspace;
using exercise_manager::WorkspaceError;
using exercise_manager::samples::SampleResult;
using exercise_manager::samples::SampleStatus;
using exercise_manager::samples::SampleWorkspace;
using exercise_manager::samples::ScriptedConsole;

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
