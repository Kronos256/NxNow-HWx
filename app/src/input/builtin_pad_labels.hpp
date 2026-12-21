#pragma once

// Knulli gives SDL its handhelds' built-in controls by position, as an Xbox
// controller: the button printed A (on the right) is SDL's B, and X and Y
// are swapped too. Knulli's own menu, like the Switch, goes by the printed
// letters. NxNow does the same: in the SDL_GAMECONTROLLERCONFIG lines of
// built-in controls (GUID on the host bus, "19000000..."), A/B and X/Y are
// swapped back. Bluetooth and USB controllers keep their mapping.

#include <string>
#include <vector>

namespace nxnow::input
{

inline std::string BuiltInPadByLabels(const std::string& config)
{
    std::string result;
    std::size_t start = 0;
    while (start <= config.size())
    {
        std::size_t end = config.find('\n', start);
        if (end == std::string::npos)
            end = config.size();
        std::string line = config.substr(start, end - start);

        if (line.rfind("19000000", 0) == 0)
        {
            std::vector<std::string> fields;
            std::size_t from = 0;
            while (true)
            {
                const std::size_t comma = line.find(',', from);
                fields.push_back(line.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
                if (comma == std::string::npos)
                    break;
                from = comma + 1;
            }
            // Only the field names change: "a:b4" becomes "b:b4".
            for (std::size_t i = 2; i < fields.size(); ++i)
            {
                std::string& field = fields[i];
                if (field.size() < 2 || field[1] != ':')
                    continue;
                switch (field[0])
                {
                case 'a': field[0] = 'b'; break;
                case 'b': field[0] = 'a'; break;
                case 'x': field[0] = 'y'; break;
                case 'y': field[0] = 'x'; break;
                default: break;
                }
            }
            line.clear();
            for (std::size_t i = 0; i < fields.size(); ++i)
            {
                if (i > 0)
                    line += ',';
                line += fields[i];
            }
        }

        result += line;
        if (end == config.size())
            break;
        result += '\n';
        start = end + 1;
    }
    return result;
}

} // namespace nxnow::input
