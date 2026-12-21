# Workspace setup

The workspace is your own folder for courses, exercises and shared code. The program reads
its location from the `EXERCISE_WORKSPACE` environment variable.

Keep the workspace **outside** this repository, so your personal data is never committed
with the program. The paths below are examples.

## Set the variable

For the current PowerShell window only:

```powershell
$env:EXERCISE_WORKSPACE = "C:\Projects\my-exercises"
```

For your Windows user, permanently:

```powershell
[Environment]::SetEnvironmentVariable("EXERCISE_WORKSPACE", "C:\Projects\my-exercises", "User")
```

Open a new terminal (and restart Visual Studio) after this, so the new value is seen.

In Visual Studio only: right-click `ExerciseManager.App`, then **Properties > Debugging >
Environment**, and enter:

```text
EXERCISE_WORKSPACE=C:\Projects\my-exercises
```

If the variable is missing or empty, the program explains how to set it and exits.

## Folder layout

You do not need to create the folders. The program creates the workspace, `Courses`,
`shared` and `build` when it starts.

```text
my-exercises/
|-- Courses/
|   |-- Courses.json              list of courses
|   |-- DefaultCourse.json        optional
|   `-- Course01/
|       |-- Exercises.json        list of exercises
|       |-- DefaultExercise.json  optional
|       `-- C01Exercise001/       one folder per exercise
|           |-- C01Exercise001.hpp
|           `-- C01Exercise001.cpp    your solution goes here
|-- shared/                       code used by several exercises
`-- build/                        output of the last build
```

You edit the files inside the exercise folders (you can add more `.hpp` and `.cpp` files
there) and the files in `shared`. Leave the
JSON files to the program. The file formats are described in
[architecture.md](architecture.md).

## Shared code

Put code that several exercises use in `shared`. For example, with `shared/MathHelper.h`
and `shared/MathHelper.cpp`, an exercise only needs:

```cpp
#include "MathHelper.h"
```

- Every `.cpp` file directly inside `shared` is compiled with every exercise, whether the
  exercise uses it or not. A compile error in one of them stops every build.
- `.cpp` files in sub-folders of `shared` are not compiled.
- Do not define `main` in a shared file. The program generates its own.
- The `Courses` folder and `shared` are include folders, so a header of another exercise can be written as `#include "Course01/C01Exercise001/C01Exercise001.hpp"`. The `.cpp` files of the other exercise are not compiled with yours yet, so only code that lives in headers can be used this way.

## Moving from the old layout

Before this version, the two files of an exercise were directly in the course folder
(`Courses/Course01/C01Exercise001.hpp`). Now each exercise has its own folder. There is no
automatic move. Commit your workspace in Git first, then run this once from the workspace
folder:

```powershell
Set-Location C:\Projects\my-exercises
Get-ChildItem .\Courses -Directory | ForEach-Object {
  Get-ChildItem $_.FullName -File | ForEach-Object {
    if ($_.Name -match '^(C\d{2}Exercise\d{3})\.(hpp|cpp)$') {
      $dir = Join-Path $_.DirectoryName $Matches[1]
      New-Item -ItemType Directory -Force -Path $dir | Out-Null
      Move-Item -LiteralPath $_.FullName -Destination $dir
    }
  }
}
```

Files that do not match the exercise names are left where they are.

## Keep the workspace in Git

Deleting a course or an exercise in the program removes its files and folder **permanently**. Git is
the only way to get them back, so give the workspace its own repository:

```powershell
Set-Location C:\Projects\my-exercises
git init
Set-Content .gitignore "build/"
git add .
git commit -m "chore: initial workspace"
```

Commit regularly, and always before you delete something. If you push this repository to a
server, make it private unless you really want to publish your solutions.
