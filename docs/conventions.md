# Conventions

How code, comments and tests are written in this project. Branches, commit messages and
pull requests are described in [CONTRIBUTING.md](../CONTRIBUTING.md).

## Naming

| Item | Style | Example |
|---|---|---|
| Namespaces | `snake_case` | `exercise_manager::cli` |
| Classes, structs, enums and their values | `PascalCase` | `CourseService`, `InputStatus::Cancelled` |
| Functions and variables | `camelCase` | `addExercise`, `courseId` |
| Private data members | `m_` prefix | `m_workspace` |
| Constants | `k` prefix | `kMaxCourseId` |
| Interfaces | `I` prefix | `ICourseRepository` |

Public fields of plain data structs have no prefix (`Course::id`).

## Files

- One main class per file, with the same name as the class.
- Headers use `.h` and `#pragma once`.
- Public headers live in the `include/exercise_manager/` folder of their project (the CLI
  and the samples add `cli/` or `samples/`). Sources live in `src/`.
- In the Core, the first include of a `.cpp` file is its own header. There are no
  precompiled headers.
- Add new source files with Visual Studio, so the project and filter files are updated.

Generated exercise files in the workspace are different: they use `.hpp` and `.cpp`, they
live in one folder per exercise, and their names come from `FileNaming`.

## Formatting

`.clang-format` and `.editorconfig` in the repository root are the reference: Microsoft
based style, Allman braces, 4 spaces, 100 columns, UTF-8 and CRLF line endings.

Code, comments and messages are written in English.

## Design rules

- Do not write file names or paths by hand. Names come from `FileNaming` and paths from
  `Workspace`.
- Pass what a class needs to its constructor, so tests can replace it.
- The Core throws errors derived from `ExerciseManagerError`. The CLI and the app catch and
  show them.
- The CLI navigates with loops and returns, never by calling a screen from inside itself.

## Documentation comments

Public classes and functions have Doxygen comments:

```cpp
/// @brief Checks that a name is allowed.
/// @param name The exercise name to check.
/// @throws InvalidExerciseNameError if the name is not allowed.
static void validate(std::string_view name);
```

- Always `@brief`. Add `@param`, `@return` and `@throws` where they tell the reader
  something. Simple getters need only `@brief`.
- Private members use normal `//` comments.
- Use `@copydoc` only when the original is part of the Doxygen input.
- Each sample file starts with an `@example` comment.

Generate the pages with `docs\generate.bat` (Doxygen must be installed). It should finish
without warnings.

## Tests

- Tests use GoogleTest and live in `tests/ExerciseManager.Tests`, usually in one
  `<Class>Tests.cpp` file per class.
- A test name says the expected behaviour, for example
  `DeleteCourseCancelledKeepsTheCourse`.
- A test that touches the disk creates its own temporary folder and removes it. It never
  uses your real workspace.
- Use fakes for the repository, the console and the build runner when the real one is not
  what is being tested.
