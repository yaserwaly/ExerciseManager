#include "exercise_manager/samples/ScriptedConsole.h"

#include <iterator>
#include <utility>

namespace exercise_manager::samples
{

ScriptedConsole::ScriptedConsole(std::initializer_list<std::string> lines, std::ostream& output)
    : m_input(lines.begin(), lines.end()), m_output(output)
{
}

ScriptedConsole::ScriptedConsole(std::vector<std::string> lines, std::ostream& output)
    : m_input(std::make_move_iterator(lines.begin()), std::make_move_iterator(lines.end())),
      m_output(output)
{
}

void ScriptedConsole::write(std::string_view text)
{
    m_output << text;
}

void ScriptedConsole::writeLine(std::string_view text)
{
    m_output << text << '\n';
}

bool ScriptedConsole::readLine(std::string& line)
{
    if (m_input.empty())
    {
        return false;
    }

    line = std::move(m_input.front());
    m_input.pop_front();

    // Echo: the prompt was written without a line break, so the typed line follows it.
    m_output << line << '\n';
    return true;
}

void ScriptedConsole::clearScreen()
{
}

std::size_t ScriptedConsole::remainingLines() const noexcept
{
    return m_input.size();
}

bool ScriptedConsole::allInputUsed() const noexcept
{
    return m_input.empty();
}

} // namespace exercise_manager::samples
