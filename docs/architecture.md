# Architecture

This page describes how the code is organised and what happens on disk. For the short
introduction see [overview.md](overview.md). To set up your own data folder see
[workspace-setup.md](workspace-setup.md).

## Projects

| Project | Type | Depends on | Content |
|---|---|---|---|
| `ExerciseManager.Core` | static library | `third_party` (nlohmann/json) | Data, rules, storage, code generation, build runner |
| `ExerciseManager.Cli` | static library | Core | Menus and navigation |
| `ExerciseManager.App` | program | Cli, Core | `main`: creates the objects and starts the CLI |
| `ExerciseManager.Samples` | static library | Cli, Core | Runnable examples |
| `ExerciseManager.Samples.App` | program | Samples | Runs the examples |
| `ExerciseManager.Tests` | program | Samples, Cli, Core, GoogleTest | Tests |

Dependencies go one way only: Core knows nothing about the CLI.

## Layers inside the Core

| Layer | Types |
|---|---|
| Domain | `Exercise`, `Course`, the error types, `FileNaming`, `NameValidator` |
| Application | `CourseService`, `ExerciseService` |
| Infrastructure | `JsonCourseRepository`, `Workspace`, `PathGuard`, `DefaultsStore`, `TemplateEngine`, `Templates`, `CodeGenerator`, `MsvcBuildRunner` |

Two interfaces allow parts to be replaced, for example by fakes in tests:

- `ICourseRepository`: the services read and write courses through it.
- `IBuildRunner`: the CLI builds and runs an exercise through it.

The CLI also talks to the user through an interface, `IConsole`.

## Numbers, names and order

- A course has a number from 1 to 99, and an exercise has a number from 1 to 999 inside
  its course.
- A new item takes the first free number, so the number of a deleted item is used again.
- File, folder and class names come from these numbers only, never from the text typed by
  the user. Course 1, exercise 1 gives `C01Exercise001.hpp`, `C01Exercise001.cpp`, the
  namespace `C01Exercise001` and the class `ClsC01Exercise001`. The two files live in their
  own folder `Course01/C01Exercise001`, inside the course folder `Course01`.
- The stored order is the display order. A new item goes to the end, and moving an item
  changes the order only, not its number or files.

## Main flows

### Add an exercise (`ExerciseService::addExercise`)

1. Check the name with `NameValidator`.
2. Load the course and refuse a name that it already uses.
3. Take the first free number.
4. Generate the exercise folder with the `.hpp` and `.cpp` files. If the folder already
   exists, nothing is written.
5. Save the exercise. If saving fails, the new exercise folder is removed again.

### Delete an exercise (`ExerciseService::deleteExercise`)

1. Load the course and find the exercise.
2. Check the exercise folder path with `PathGuard`.
3. Remove the exercise from the stored data.
4. Clear the default exercise if it was this one.
5. Delete the whole exercise folder, including any file you added to it. A missing folder
   is not an error.

The data is changed first: a leftover folder is better than a listed exercise without files.
Deleting a course works the same way: stored data, then the default course, then the whole
course folder. There is no undo.

### Run an exercise (`MsvcBuildRunner::buildAndRun`)

1. Check the numbers and that the source file exists inside the exercise folder.
2. Write `build/launcher.cpp`, which includes the exercise header by its path (for example
   `Course01/C01Exercise001/C01Exercise001.hpp`) and calls `Run()`.
3. Remove the old `build/exercise.exe`, so a stale program can never run.
4. Find Visual Studio with `vswhere.exe` and load its environment with `vcvarsall.bat`.
5. Compile with `cl` (`/std:c++20 /EHsc`) the launcher, every `.cpp` file inside the
   exercise folder (including its sub-folders) and every `.cpp` file directly inside
   `shared`. The `Courses` folder and `shared` are include folders.
6. If the build fails, throw `BuildError` with the compiler output.
7. Run the program on the same console and return its exit code. There is no time limit.

Only the chosen exercise is compiled, so the build time does not grow with the number of
exercises.

## Stored files

All data lives in the workspace folder, outside this repository.

`Courses/Courses.json` lists the courses:

```json
{
  "schema_version": 1,
  "courses": [
    { "id": 1, "name": "C++ Basics", "description": "...", "full_description": "..." }
  ]
}
```

`Courses/Course01/Exercises.json` lists the exercises of one course:

```json
{
  "schema_version": 1,
  "course_id": 1,
  "exercises": [
    { "number": 1, "name": "adder", "description": "...", "full_description": "..." }
  ]
}
```

The defaults are optional files. A missing file means "no default".

```text
Courses/DefaultCourse.json              { "schema_version": 1, "course_id": 1 }
Courses/Course01/DefaultExercise.json   { "schema_version": 1, "exercise_number": 1 }
```

JSON files are written to a temporary file first, which then replaces the real file.
Invalid JSON, a missing field or an unsupported schema version raises `StorageError`.

## Safety

- `NameValidator` refuses course and exercise names that are empty, longer than 64 bytes,
  contain control characters, any of `| < > " ? * : / \` or `..`, end with a dot or a
  space, or are reserved Windows device names. Descriptions are free text.
- `PathGuard` resolves a path and refuses it if it is outside the workspace. It is used for
  the exercise source files, the defaults files, the build folder and before a delete.

## Errors

The Core reports its own errors with exceptions derived from `ExerciseManagerError`:

| Error | Meaning |
|---|---|
| `CourseNotFoundError`, `ExerciseNotFoundError` | The item does not exist |
| `DuplicateCourseError`, `DuplicateExerciseError` | The name is already used |
| `InvalidExerciseNameError` | A name is not allowed, or a number is out of range |
| `InvalidPositionError` | A position in a list is out of range |
| `WorkspaceError` | A path or the workspace is invalid or unsafe |
| `StorageError` | Data cannot be read or written, or is invalid |
| `BuildError` | The compiler was not found or the build failed |

The CLI catches them and shows `Error: <message>`.

## Testing

Tests use GoogleTest. Tests that touch the disk work in their own temporary folder. The
services can be tested with an in-memory repository, and the CLI with a fake console and a
fake build runner. `MsvcBuildRunnerTests` use the real compiler.

GitHub Actions builds and tests Debug and Release (x64), and a privacy check fails if
personal data is tracked.
