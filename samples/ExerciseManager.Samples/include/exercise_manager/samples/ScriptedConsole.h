#pragma once

#include "exercise_manager/cli/IConsole.h"

#include <cstddef>
#include <deque>
#include <initializer_list>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace exercise_manager::samples
{

/// @brief A console that reads ready-made lines and prints everything it is given.
///
/// It lets a sample run the real CLI without a person typing. Each line that is read is
/// also printed (echo) right after the prompt, so the output shows the whole session as if
/// somebody typed it. When the lines are finished, `readLine` returns false, like the end
/// of the input.
class ScriptedConsole : public cli::IConsole
{
  public:
    /// @brief Creates a console with ready-made input lines.
    /// @param lines The lines to read, in order.
    /// @param output Where everything is printed (for example `std::cout`). It must
    ///        outlive the console.
    ScriptedConsole(std::initializer_list<std::string> lines, std::ostream& output);

    /// @copydoc ScriptedConsole(std::initializer_list<std::string>, std::ostream&)
    ScriptedConsole(std::vector<std::string> lines, std::ostream& output);

    /// @brief Prints text without a line break.
    /// @param text The text to print.
    void write(std::string_view text) override;

    /// @brief Prints text followed by a line break.
    /// @param text The text to print.
    void writeLine(std::string_view text) override;

    /// @brief Takes the next ready-made line and prints it (echo).
    /// @param line Receives the line.
    /// @return false if there are no more lines (the output is not changed).
    bool readLine(std::string& line) override;

    /// @brief Does nothing, so the whole session stays on the screen.
    void clearScreen() override;

    /// @brief How many ready-made lines are still not read.
    std::size_t remainingLines() const noexcept;

    /// @brief True if every ready-made line was read.
    ///
    /// A sample checks this at the end: if a line is left, the scenario did not go the
    /// way the sample expected.
    bool allInputUsed() const noexcept;

  private:
    std::deque<std::string> m_input;
    std::ostream& m_output;
};

} // namespace exercise_manager::samples
