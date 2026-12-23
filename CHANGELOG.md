# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/),
and this project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Changed
- **Breaking:** each exercise now has its own folder: `Courses/Course01/C01Exercise001/` holds `C01Exercise001.hpp` and `C01Exercise001.cpp`. Workspaces made with 1.0.0 must be moved once; a PowerShell snippet is in `docs/workspace-setup.md`. There is no automatic move.
- Deleting an exercise now deletes its whole folder, including any file you added to it. Adding an exercise is refused with `An exercise folder already exists.` if the folder is there, and the new folder is removed if saving fails.
- Running an exercise compiles every `.cpp` file inside its folder (including sub-folders) together with the `.cpp` files of `shared`. The include folders are now `Courses` and `shared`, and the launcher includes the header by its path, for example `Course01/C01Exercise001/C01Exercise001.hpp`.
- The exercise screen and the delete screen show a `Folder` line, and the delete question says "and its folder".

### Added
- `FileNaming::exerciseFolderName` and `FileNaming::exerciseIncludePath`, and `Workspace::exerciseDir`.
- The `{{HeaderInclude}}` placeholder of the launcher template.

## [1.0.0] - 2026-12-10

### Added
- Samples: two projects in `samples/` that are built with the solution: `ExerciseManager.Samples` (a static library with the samples) and `ExerciseManager.Samples.App` (a small console program that runs them).
- Five samples, one per feature: `courses`, `exercises`, `defaults`, `cancel` and `build`. Each one checks its own results with explicit checks (never `assert`) and prints every check as `[ok]` or `[FAIL]`. Each file starts with a Doxygen `@example` comment.
- The samples run on a temporary workspace (`SampleWorkspace`) that is deleted afterwards, even if a sample fails. They never read `EXERCISE_WORKSPACE`, so they never touch real data. Setting `EXERCISE_SAMPLES_KEEP=1` keeps the folder and prints its path.
- The `defaults` and `cancel` samples run the real CLI (`CliApp`) on a scripted console (`ScriptedConsole`), so the whole session is printed. The `cancel` sample compares a snapshot of the whole workspace before and after, to prove that cancelling with `/c` changes nothing.
- The `build` sample uses the real `MsvcBuildRunner`: it builds and runs a generated exercise, an exercise that uses a shared library, a build that fails on purpose (with the compiler output), and the fixed code. It is skipped, not failed, if Visual Studio is not installed.
- Samples program: no argument runs every sample, `--list` shows the names, `--only=<name>` runs one sample and `--help` shows the usage. A summary is printed at the end. Exit code: 0 if every sample passed or was skipped, 1 if a sample failed, 2 for wrong arguments.
- Support code of the samples: `SampleResult`, `SampleChecks`, `SampleRegistry`, `ScriptedConsole`, `SampleWorkspace` and `SampleSession` (`RecordingRunner` and `runSession`).
- Tests for the support code, the program and every sample that needs no compiler. The `build` sample is not run by the tests, because `MsvcBuildRunnerTests` already cover the real build.
- Documentation: a final `README.md` and four pages in `docs/` (`usage.md` with output taken from the samples, `workspace-setup.md`, `architecture.md` and `conventions.md`). The member prefix in `CONTRIBUTING.md` is corrected to `m_`.

### Changed
- Doxygen reads the samples (`INPUT`) and looks for examples in sub-folders (`EXAMPLE_RECURSIVE`), so each sample has its own `@example` page.
- Code documentation: Doxygen now also reads the CLI project and no longer reads `README.md` (this removes its only warning), so `doxygen Doxyfile` ends with no warnings. Missing member, `@param` and `@return` comments were added in the Core, CLI and samples headers, and the extra blank lines in `docs/overview.md` were removed.

## [0.1.0] - 2026-11-30

### Added
- Visual Studio solution with Core, App and Tests projects.
- Shared `Directory.Build.props` (C++20, `/W4`, central output paths).
- GitHub templates for pull requests and issues.
- Contribution guidelines.
- Exercise service: add, update and permanently delete exercises (data and source files).
- Exercise numbering: a new exercise takes the first free number, and a deleted number is reused.
- Exercise templates (header and source) stored in code, filled in by `TemplateEngine`.
- Code generator: creates the `.hpp` and `.cpp` files of an exercise and never overwrites existing files.
- `ExerciseService::addExercise` now generates the exercise files, and removes them again if storing the data fails.
- Build runner interface (`IBuildRunner`) and `MsvcBuildRunner`: builds and runs one exercise on demand with `cl.exe`. Visual Studio is found with `vswhere.exe` and its environment is loaded with `vcvarsall.bat`, so no Developer Command Prompt is needed.
- Launcher template (`Templates::kLauncherSource`), generated into the workspace `build` folder for every run.
- A failed build throws `BuildError` with the compiler output, and a stale exe is never run.
- Shared sources: every `.cpp` directly inside the workspace `shared` folder is compiled with the exercise.
- Course service (`CourseService`): add, update, list and permanently delete courses (stored data and the course folder).
- Course numbering: a new course takes the first free number (1 to 99), and a deleted number is reused.
- Course names are checked by `NameValidator`, and a name already used by another course is rejected with the new `DuplicateCourseError`.
- `ICourseRepository::remove` and `JsonCourseRepository::remove`: remove a course from `Courses.json` (the course folder is deleted by the service).
- Defaults store (`DefaultsStore`): saves the default course in `Courses/DefaultCourse.json` and the default exercise of each course in `CourseNN/DefaultExercise.json`. It stores numbers only, writes safely through a temporary file, and a missing file means "no default".
- `Workspace::defaultCourseFile()` and `Workspace::defaultExerciseFile()`, with the file name constants.
- Deleting a course or an exercise also clears it as the default, because deleted numbers are reused: `CourseService::deleteCourse` clears the default course, and `ExerciseService::deleteExercise` clears the default exercise of its course.
- CLI project (`ExerciseManager.Cli`, a static library): the `IConsole` interface with the real `StdConsole`, input helpers (`ConsoleUtils`: number in a range, yes/no, text, text that keeps the current value) and `CliApp` with the menus and the navigation. Navigation uses loops and returns, never nested calls, so the whole program is tested with a fake console and a fake build runner.
- Courses screen: list, open, add, update, delete (with y/n confirmation) and set or reset the default course.
- Course screen: the exercises list, with open (builds and runs only that exercise on demand), add, update, delete (with y/n confirmation) and set or reset the default exercise.
- Lists are numbered 1 to N for display only. The number typed by the user is converted to the real course or exercise number, which is never shown as the list number.
- The default course opens when the program starts, and the default exercise opens once when arriving at a course. A default that is missing or damaged is reported, and the user is asked whether to reset it.
- Errors thrown by the Core are shown as `Error: <message>`, and a failed build shows the full compiler output. Every operation waits for Enter before the menu comes back.
- The console app starts the CLI. It reads the workspace folder from `EXERCISE_WORKSPACE`, shows a clear message with an example when it is missing, and creates the workspace folders on start.
- List order: courses and exercises are listed in creation order (the newest item is last), not by their real number. A new item that takes a free number is listed last. The stored order is the display order.
- Move: `ExerciseService::moveExercise` and `CourseService::moveCourse` move an item to another position (1 to N) and the other items shift. The numbers, folders, files and defaults do not change, and moving an item to its own position writes nothing.
- `ICourseRepository::reorder` and `JsonCourseRepository::reorder`: store a new order of the courses. The list must match the stored courses exactly, otherwise `StorageError` is thrown and nothing is written.
- New `InvalidPositionError`, thrown when a position is not between 1 and the number of items.
- CLI: a `Move` option in the courses screen and in the course screen. It asks for the item and its new position, shows the current position, and shows a message when the item is already there.
- Cancel word: typing `/c` (any letter case, spaces around it are ignored) at a question of an operation cancels the whole operation and goes back to the menu, with nothing changed on disk. It works when choosing a course or an exercise, when typing the name and the descriptions (add and update), when typing the new position (move) and when choosing option 1 or 2 (set default). The main menus and the yes/no questions do not use it.
- Cancelling in the middle of an add or an update drops every field typed before it. It is handled before the services are called, so the Core never sees it.
- `ConsoleUtils`: `readNumberOrCancel`, `readTextOrCancel` and `readTextOrKeepOrCancel` tell a cancel apart from the end of the input, using `InputStatus` and `CancellableInput<T>`. The existing helpers are not changed. The cancel word lives in one place (`kCancelInput`), with `cancelHint()` and `cancelNotice()` built from it.
- Cancel hint: the questions that choose a course or an exercise show `(/c to cancel)`, and each add, update, move and set default screen shows `Type /c at any question to cancel.` once.

### Changed
- Exercise number comment updated: deleted numbers are now reused.
- Removed the unused `_deleted` folder from `Workspace` (`kDeletedFolder`, `deletedDir()` and its creation in `initialize()`), because exercises are now deleted permanently.
- `Directory.Build.props` also adds the CLI include folder to every project.
- `JsonCourseRepository::save` no longer sorts `Courses.json` by number: a new course goes to the end and an existing course keeps its position. `listCourseIds` and `CourseService::listCourses` return the stored order, and the CLI no longer sorts the exercises.
- Menu option numbers changed: the courses screen has `Move` = 6 and `Exit` = 7, and the course screen has `Move` = 6, `Back to courses` = 7 and `Exit` = 8.
- The questions that choose a course or an exercise now read `Enter course number (/c to cancel): ` and `Enter exercise number (/c to cancel): `.
- Builds use several processors: `Directory.Build.props` turns on `MultiProcessorCompilation` (`/MP`) for every project and configuration. On the author's machine a full Debug x64 rebuild of the solution went from about 76 seconds to about 24 seconds.