# Usage

Set up your data folder first: [workspace-setup.md](workspace-setup.md). Then build the
solution and start the program from the repository folder:

```powershell
.\bin\x64\Debug\ExerciseManager.App\ExerciseManager.App.exe
```

The program has three screens: the courses, one course, and one exercise. You choose by
typing a number and pressing Enter. The real program clears the console between screens.
The paths in the examples are made up.

## Courses screen

```text
========================================
                Courses
========================================
[1] C++ Basics -- Basics of C++
[2] Algorithms -- Sorting
========================================
[1] Open course
[2] Set default course
[3] Add course
[4] Update course
[5] Delete course
[6] Move course
[7] Exit
========================================
Choose option [1-7]:
```

## Course screen

```text
========================================
                Course
========================================
Name            : C++ Basics
Description     : Basics of C++
Full description: Variables, loops and functions
Folder          : C:\Projects\my-exercises\Courses\Course01
========================================
Exercises:
[1] adder -- Adds two numbers
[2] swapper -- Swaps two values
========================================
[1] Open exercise
[2] Set default exercise
[3] Add exercise
[4] Update exercise
[5] Delete exercise
[6] Move exercise
[7] Back to courses
[8] Exit
========================================
Choose option [1-8]:
```

The numbers in a list are **positions** (1 to N). They are not the course or exercise
numbers used in file names. The exercise screen and the course screen show the real class
name, folder and files of the exercise.

## Add, update and delete

**Add** asks for a name, a short description and a full description. Adding an exercise
also creates its own folder with the `.hpp` and `.cpp` files. The rules for names are listed in
[architecture.md](architecture.md#safety).

**Update** shows the current value of each field. Press Enter to keep it:

```text
Type /c at any question to cancel.
Press Enter to keep the current value.
Course name [C++ Basics]:
```

Renaming does not change any file.

**Delete** shows the item and asks `(y/n)`. Answering `y` removes the data and the folder
permanently. Deleting a course removes all its exercises.

## Move

Choose an item, then type its new position. The other items shift.

```text
Current position: 1 of 3
Type /c at any question to cancel.
Enter new position:
```

Only the order changes. Numbers, files and defaults stay the same, and the new order is
saved.

## Cancel with /c

Type `/c` at a question of an operation to cancel the whole operation. Nothing is changed,
including fields you already typed.

```text
Choose option [1-7]: 3
========================================
               Add course
Type /c at any question to cancel.
========================================
Course name: Temp
Short description: /c
```

`/c` is not used in the two main menus (they have Exit and Back) or in `(y/n)` questions
(answer `n`).

## Run an exercise

Edit the `.cpp` file in the exercise folder in your editor and save it. Then choose **Open
exercise**:

```text
========================================
                Exercise
========================================
Name            : swapper
Description     : Swaps two values
Full description: Swap a and b
Class           : ClsC01Exercise002
Folder          : C:\Projects\my-exercises\Courses\Course01\C01Exercise002
Header          : C:\Projects\my-exercises\Courses\Course01\C01Exercise002\C01Exercise002.hpp
Source          : C:\Projects\my-exercises\Courses\Course01\C01Exercise002\C01Exercise002.cpp
========================================
Run the exercise? (y/n): y
Building the exercise...
```

Your program runs in the same console, so it can read input. When it ends you see:

```text
Exercise finished with exit code 0.

Press Enter to continue...
```

If the build fails, the full compiler output is shown and nothing is run. There is no time
limit: stop a program that hangs with `Ctrl+C`, which can also close ExerciseManager.

## Defaults

Choose **Set default course** or **Set default exercise**:

```text
========================================
           Set default course
Type /c at any question to cancel.
========================================
No default course is set.
[1] Choose the default course
[2] Reset (no default course)
========================================
Choose option [1-2]:
```

- The default course opens when the program starts.
- Each course can have a default exercise. Its screen appears when you enter the course.
- Both are checked once on arrival, so going back does not open them again.
- If a default points to something that does not exist, or its file is damaged, the program
  tells you and asks whether to reset it.

## Common errors

Errors are shown as `Error: <message>`.

| Message | What to do |
|---|---|
| `Environment variable EXERCISE_WORKSPACE is missing or empty.` | [Set the variable](workspace-setup.md#set-the-variable) |
| `Exercise name contains a forbidden character.` | Choose another name. Course names get the same message |
| `A course with this name already exists.` | Choose another name |
| `An exercise with this name already exists.` | Choose another name |
| `An exercise folder already exists.` | A folder for the next free number is already in the course folder. Move it away |
| `Visual Studio with the C++ tools was not found.` | Install the **Desktop development with C++** workload |
| `Build failed:` | Read the compiler output below it and fix your code or a file in `shared` |
| `Data file is not valid JSON.` | Restore the file from your workspace Git repository |

## Try it with the samples

The samples run on temporary workspaces and never touch your data.

```powershell
.\bin\x64\Debug\ExerciseManager.Samples.App\ExerciseManager.Samples.App.exe --list
```

```text
Samples:
  courses    Add, update, move and delete courses with CourseService.
  exercises  Add (with generated files), update, move and delete exercises with ExerciseService.
  defaults   Default course and default exercise: DefaultsStore and the real CLI.
  cancel     Cancel any operation with /c in the real CLI. The workspace does not change.
  build      Build and run one exercise with the real compiler (needs Visual Studio).
```

Use `--only=<name>` to run one sample, for example `--only=cancel`, or no argument to run
them all. The `defaults` and `cancel` samples print complete console sessions.
