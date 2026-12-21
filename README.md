# ExerciseManager

A personal C++ console tool for managing coding exercises across a series of courses
inside a single project, instead of one project per exercise.

Only the exercise you choose is built and run, so the build time does not grow with the
number of exercises.

## Features

- Courses and exercises: add, update, move and delete, each with a name, a short
  description and a full description.
- Automatic numbering: a new item takes the first free number.
- Generated code: adding an exercise creates its own folder with the `.hpp` and `.cpp` files, ready to edit.
- Build and run on demand: only the chosen exercise is compiled, together with your shared
  code, and it runs on the same console.
- A default course that opens at start, and a default exercise for each course.
- Cancel any operation by typing `/c`.
- Runnable samples that show every feature on a temporary workspace.

## Requirements

- Windows
- Visual Studio 2026 with the **Desktop development with C++** workload (C++20)
- GoogleTest in `C:\googletest`, only to build and run the tests

## Quick start

1. Open `ExerciseManager.slnx` in Visual Studio, set the platform to **x64**, and build the
   `ExerciseManager.App` project.
2. Choose a folder for your data and set it (outside this repository):

   ```powershell
   $env:EXERCISE_WORKSPACE = "C:\Projects\my-exercises"
   ```

3. Run the program from the same window:

   ```powershell
   .\bin\x64\Debug\ExerciseManager.App\ExerciseManager.App.exe
   ```

## Documentation

| Page | Content |
|---|---|
| [Usage](docs/usage.md) | The screens, the options and what to expect |
| [Workspace setup](docs/workspace-setup.md) | Your data folder, shared code and Git |
| [Architecture](docs/architecture.md) | Projects, layers, flows and file formats |
| [Conventions](docs/conventions.md) | Naming, comments and tests |
| [Contributing](CONTRIBUTING.md) | Branches, commits and pull requests |
| [Changelog](CHANGELOG.md) | What changed in each version |

## Privacy

Your courses, exercises and shared libraries live in a separate personal workspace and are
never part of this repository.

## License

MIT
