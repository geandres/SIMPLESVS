#include "Lyrics.h"
#include <algorithm>
#include <regex>

std::vector<LyricLine> Lyrics::parse(const juce::String& contents)
{
    std::vector<LyricLine> result;
    auto rows = juce::StringArray::fromLines(contents);
    const std::regex stamp(R"(^\s*\[(\d{1,2}):(\d{2})(?:\.(\d{1,3}))?\]\s*(.*)$)");
    double fallback = 0.0;

    for (const auto& row : rows)
    {
        const auto utf8 = row.toStdString();
        std::smatch match;
        if (std::regex_match(utf8, match, stamp))
        {
            const auto fraction = match[3].str();
            double part = 0.0;
            if (!fraction.empty())
                part = std::stod(fraction) / (fraction.size() == 1 ? 10.0 : fraction.size() == 2 ? 100.0 : 1000.0);
            result.push_back({ std::stoi(match[1].str()) * 60.0 + std::stoi(match[2].str()) + part,
                               juce::String(match[4].str()) });
        }
        else if (row.trim().isNotEmpty() && !row.trim().startsWith("["))
        {
            result.push_back({ fallback, row.trim() });
            fallback += 4.0;
        }
    }

    std::stable_sort(result.begin(), result.end(), [](const auto& a, const auto& b)
    {
        return a.timeSeconds < b.timeSeconds;
    });
    return result;
}

juce::String Lyrics::transpose(const juce::String& text, int semitones)
{
    static const char* sharp[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    static const char* flat[]  = { "C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B" };
    juce::String out;
    for (int i = 0; i < text.length();)
    {
        const auto c = text[i];
        const bool boundary = i == 0 || !juce::CharacterFunctions::isLetterOrDigit(text[i - 1]);
        if (boundary && c >= 'A' && c <= 'G')
        {
            int root = c == 'C' ? 0 : c == 'D' ? 2 : c == 'E' ? 4 : c == 'F' ? 5 :
                       c == 'G' ? 7 : c == 'A' ? 9 : 11;
            int consumed = 1;
            bool useFlat = false;
            if (i + 1 < text.length() && (text[i + 1] == '#' || text[i + 1] == 'b'))
            {
                useFlat = text[i + 1] == 'b';
                root += useFlat ? -1 : 1;
                consumed++;
            }
            const auto next = i + consumed;
            const bool chordLike = next >= text.length() || text[next] == '/' || text[next] == ' ' ||
                                   text[next] == '\t' || text[next] == '\n' || text[next] == 'm' ||
                                   text[next] == 'a' || text[next] == 'd' || text[next] == 's' ||
                                   text[next] == 'u' || text[next] == 'j' || text[next] == 'o' ||
                                   text[next] == '(';
            if (chordLike)
            {
                root = (root + semitones % 12 + 12) % 12;
                out += useFlat ? flat[root] : sharp[root];
                i += consumed;
                continue;
            }
        }
        out += c;
        ++i;
    }
    return out;
}

int Lyrics::currentLine(const std::vector<LyricLine>& lines, double seconds)
{
    auto found = std::upper_bound(lines.begin(), lines.end(), seconds,
        [](double time, const LyricLine& line) { return time < line.timeSeconds; });
    return found == lines.begin() ? -1 : static_cast<int>(std::distance(lines.begin(), found) - 1);
}
