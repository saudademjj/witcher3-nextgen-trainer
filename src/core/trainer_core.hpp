#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace w3trainer {

inline std::string ToLowerAscii(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

inline std::string TrimAscii(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

// Issue #10: Safe general.ini patching (UTF-8 BOM, case-insensitive [General],
// ignores commented ;/# lines, replaces DBGConsoleOn in-place without duplicates).
inline std::string PatchGeneralIniContent(const std::string& content) {
    const std::string bom = "\xEF\xBB\xBF";
    bool hasBom = content.size() >= bom.size() && content.compare(0, bom.size(), bom) == 0;
    std::string body = hasBom ? content.substr(bom.size()) : content;
    std::string newline = (body.find("\r\n") != std::string::npos || body.empty()) ? "\r\n" : "\n";

    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos <= body.size()) {
        std::size_t next = body.find('\n', pos);
        std::string line = (next == std::string::npos) ? body.substr(pos) : body.substr(pos, next - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
        if (next == std::string::npos) {
            break;
        }
        pos = next + 1;
    }

    std::vector<std::string> outLines;
    outLines.reserve(lines.size() + 3);
    bool inGeneral = false;
    bool foundGeneral = false;
    bool patchedKey = false;

    for (const std::string& line : lines) {
        std::string trimmed = TrimAscii(line);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#') {
            outLines.push_back(line);
            continue;
        }
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            if (inGeneral && !patchedKey) {
                outLines.push_back("DBGConsoleOn=true");
                patchedKey = true;
            }
            if (ToLowerAscii(trimmed) == "[general]") {
                inGeneral = true;
                foundGeneral = true;
            } else {
                inGeneral = false;
            }
            outLines.push_back(line);
            continue;
        }
        if (inGeneral) {
            std::size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string key = ToLowerAscii(TrimAscii(trimmed.substr(0, eq)));
                if (key == "dbgconsoleon") {
                    if (!patchedKey) {
                        outLines.push_back("DBGConsoleOn=true");
                        patchedKey = true;
                    }
                    continue;
                }
            }
        }
        outLines.push_back(line);
    }

    if (inGeneral && !patchedKey) {
        outLines.push_back("DBGConsoleOn=true");
    } else if (!foundGeneral) {
        if (!outLines.empty() && !outLines.back().empty()) {
            outLines.push_back("");
        }
        outLines.push_back("[General]");
        outLines.push_back("DBGConsoleOn=true");
    }

    std::string result = hasBom ? bom : "";
    for (std::size_t i = 0; i < outLines.size(); ++i) {
        if (i > 0) {
            result += newline;
        }
        result += outLines[i];
    }
    return result;
}

// Issue #7: Correct REDengine 3 signature settime(days, hours, minutes, seconds)
inline std::string FormatSetTimeCommand(int hours, int minutes = 0) {
    int h = std::clamp(hours, 0, 23);
    int m = std::clamp(minutes, 0, 59);
    return "settime(0, " + std::to_string(h) + ", " + std::to_string(m) + ", 0)";
}

// Issue #7: Sanitize console arguments against quotes, semicolons, and control chars
inline std::string SanitizeConsoleArg(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (unsigned char c : raw) {
        if (c < 0x20 || c == ';' || c == '\'' || c == '"' || c == '\\') {
            continue;
        }
        out.push_back(static_cast<char>(c));
    }
    return out;
}

// Issue #7: RFC 4180 compliant CSV line parser
inline std::vector<std::string> ParseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(c);
            }
        } else {
            if (c == '"' && current.empty()) {
                inQuotes = true;
            } else if (c == ',') {
                fields.push_back(current);
                current.clear();
            } else {
                current.push_back(c);
            }
        }
    }
    fields.push_back(current);
    return fields;
}

// Issue #5: Use rfind so parent directories containing \bin\ do not break root detection
inline std::string ResolveWitcherRootFromExe(const std::string& exePath) {
    std::string normalized = exePath;
    for (char& c : normalized) {
        if (c == '/') {
            c = '\\';
        }
    }
    std::string lower = ToLowerAscii(normalized);
    std::size_t pos = lower.rfind("\\bin\\");
    if (pos == std::string::npos) {
        return "";
    }
    return normalized.substr(0, pos);
}

// Issue #6: Case-insensitive substring and subsequence fuzzy matcher
inline bool FuzzyMatch(const std::string& text, const std::string& query) {
    std::string q = TrimAscii(ToLowerAscii(query));
    if (q.empty()) {
        return true;
    }
    std::string t = ToLowerAscii(text);
    if (t.find(q) != std::string::npos) {
        return true;
    }
    std::size_t qi = 0;
    for (std::size_t ti = 0; ti < t.size() && qi < q.size(); ++ti) {
        if (t[ti] == q[qi]) {
            ++qi;
        }
    }
    return qi == q.size();
}

// Issue #1: Decoupled game bridge abstraction for Console / future AOB memory backends
struct BridgeResult {
    bool ok = false;
    std::string error;
};

class IGameBridge {
public:
    virtual ~IGameBridge() = default;
    virtual BridgeResult ExecuteCommand(const std::string& command) = 0;
    virtual bool IsGameReady() const = 0;
};

}  // namespace w3trainer
