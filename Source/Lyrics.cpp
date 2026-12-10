#include "Lyrics.h"
#include <algorithm>
#include <regex>

std::vector<LyricLine> Lyrics::parse(const juce::String& contents)
{
    std::vector<LyricLine> result;
    auto rows = juce::StringArray::fromLines(contents);
    const std::regex stamp(R"(\[(\d{1,3}):(\d{2})(?:[.:](\d{1,3}))?\])");
    const std::regex lrcOffset(R"(^\s*\[offset:([+-]?\d+)\]\s*$)", std::regex::icase);
    double offsetSeconds = 0.0;
    double fallback = 0.0;

    for (const auto& row : rows)
    {
        const auto utf8 = row.toStdString();
        std::smatch offsetMatch;
        if (std::regex_match(utf8, offsetMatch, lrcOffset))
        {
            offsetSeconds = std::stod(offsetMatch[1].str()) / 1000.0;
            continue;
        }
        std::vector<double> timestamps;
        for (std::sregex_iterator it(utf8.begin(), utf8.end(), stamp), end; it != end; ++it)
        {
            const auto& match = *it;
            const auto fraction = match[3].str();
            double part = 0.0;
            if (!fraction.empty())
                part = std::stod(fraction) / (fraction.size() == 1 ? 10.0 : fraction.size() == 2 ? 100.0 : 1000.0);
            timestamps.push_back(std::stoi(match[1].str()) * 60.0 + std::stoi(match[2].str()) + part);
        }
        if (!timestamps.empty())
        {
            const std::regex timestampOnly(R"(\[\d{1,3}:\d{2}(?:[.:]\d{1,3})?\])");
            auto lyric = juce::String(std::regex_replace(utf8, timestampOnly, "")).trim();
            for (const auto time : timestamps)
                result.push_back({ time, lyric });
        }
        else if (row.trim().isNotEmpty() && !std::regex_match(utf8,
                 std::regex(R"(^\s*\[(ti|ar|al|by|offset|length|re|ve):.*\]\s*$)", std::regex::icase)))
        {
            result.push_back({ fallback, row.trim() });
            fallback += 4.0;
        }
    }

    std::stable_sort(result.begin(), result.end(), [](const auto& a, const auto& b)
    {
        return a.timeSeconds < b.timeSeconds;
    });
    for (auto& line : result)
        line.timeSeconds = std::max(0.0, line.timeSeconds + offsetSeconds);
    return result;
}

juce::String Lyrics::transpose(const juce::String& text, int semitones)
{
    static const char* sharp[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    static const char* flat[]  = { "C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B" };
    const std::regex chord(R"(^([A-G])([#b]?)(.*?)(?:/([A-G])([#b]?))?$)");
    auto transposeRoot = [&](char letter, const std::string& accidental, bool preferFlat)
    {
        int root = letter == 'C' ? 0 : letter == 'D' ? 2 : letter == 'E' ? 4 : letter == 'F' ? 5 :
                   letter == 'G' ? 7 : letter == 'A' ? 9 : 11;
        if (accidental == "#") ++root;
        if (accidental == "b") --root;
        root = (root + semitones % 12 + 12) % 12;
        return std::string(preferFlat ? flat[root] : sharp[root]);
    };
    auto transposeToken = [&](const std::string& token) -> std::string
    {
        std::smatch m;
        if (!std::regex_match(token, m, chord)) return token;
        const auto quality = m[3].str();
        // Avoid treating ordinary lyric words as chords. Qualities are limited to common chord syntax.
        static const std::regex validQuality(R"(^$|^(?:m(?:maj|M)[0-9]+|(?:maj|min|m|dim|aug|sus[24]?|add[0-9]+|M|°|ø)?(?:5|6|7|9|11|13)?(?:sus[24]?|add[0-9]+)?[0-9+#b-]*)$)");
        if (!std::regex_match(quality, validQuality)) return token;
        const bool preferFlat = m[2].str() == "b";
        std::string out = transposeRoot(m[1].str()[0], m[2].str(), preferFlat) + quality;
        if (m[4].matched)
        {
            const bool bassFlat = m[5].str() == "b";
            out += "/" + transposeRoot(m[4].str()[0], m[5].str(), bassFlat);
        }
        return out;
    };

    auto transformBracketed = [&](const std::string& source)
    {
        std::string out;
        for (size_t i = 0; i < source.size();)
        {
            if (source[i] == '[')
            {
                const auto close = source.find(']', i + 1);
                if (close != std::string::npos)
                {
                    const auto token = source.substr(i + 1, close - i - 1);
                    const auto moved = transposeToken(token);
                    if (moved != token) { out += "[" + moved + "]"; i = close + 1; continue; }
                }
            }
            out += source[i++];
        }
        return out;
    };

    const auto utf8 = text.toStdString();
    const auto bracketed = transformBracketed(utf8);
    if (bracketed != utf8) return juce::String(bracketed);

    // A plain chord chart is transposed as a row; prose is left intact.
    std::vector<std::string> tokens;
    std::regex tokenPattern(R"([^\s|]+|\|)");
    for (std::sregex_iterator it(utf8.begin(), utf8.end(), tokenPattern), end; it != end; ++it)
        tokens.push_back(it->str());
    if (tokens.empty()) return text;
    for (const auto& token : tokens)
        if (token != "|" && transposeToken(token) == token) return text;
    std::string out;
    size_t cursor = 0;
    for (const auto& token : tokens)
    {
        const auto at = utf8.find(token, cursor);
        out.append(utf8, cursor, at - cursor);
        out += token == "|" ? token : transposeToken(token);
        cursor = at + token.size();
    }
    out.append(utf8, cursor, std::string::npos);
    return juce::String(out);
}

int Lyrics::currentLine(const std::vector<LyricLine>& lines, double seconds)
{
    auto found = std::upper_bound(lines.begin(), lines.end(), seconds,
        [](double time, const LyricLine& line) { return time < line.timeSeconds; });
    return found == lines.begin() ? -1 : static_cast<int>(std::distance(lines.begin(), found) - 1);
}
