#include "core/trainer_core.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void ExpectTrue(bool cond, const std::string& name) {
    if (!cond) {
        std::cerr << "[FAIL] " << name << "\n";
        ++gFailures;
    }
}

void ExpectEq(const std::string& actual, const std::string& expected, const std::string& name) {
    if (actual != expected) {
        std::cerr << "[FAIL] " << name << "\n  actual:   [" << actual << "]\n  expected: [" << expected << "]\n";
        ++gFailures;
    }
}

void TestGeneralIniPatching() {
    using w3trainer::PatchGeneralIniContent;

    // 1. Commented ;DBGConsoleOn=true must not false-positive
    std::string commented = "[General]\r\n;DBGConsoleOn=true\r\nConfigVersion=2";
    std::string patched1 = PatchGeneralIniContent(commented);
    ExpectTrue(patched1.find("\r\nDBGConsoleOn=true") != std::string::npos, "commented line should still append active key");

    // 2. Replace DBGConsoleOn=false in-place without duplicating
    std::string disabled = "[general]\r\nDBGConsoleOn=false\r\nConfigVersion=2";
    std::string patched2 = PatchGeneralIniContent(disabled);
    ExpectTrue(patched2.find("DBGConsoleOn=false") == std::string::npos, "false value must be replaced");
    ExpectTrue(patched2.find("DBGConsoleOn=true") != std::string::npos, "true value must be present");

    // 3. Preserve UTF-8 BOM
    std::string withBom = "\xEF\xBB\xBF[General]\r\nConfigVersion=2";
    std::string patched3 = PatchGeneralIniContent(withBom);
    ExpectTrue(patched3.rfind("\xEF\xBB\xBF", 0) == 0, "UTF-8 BOM must be preserved");
    ExpectTrue(patched3.find("DBGConsoleOn=true") != std::string::npos, "BOM file must be patched");
}

void TestSetTimeAndSanitizer() {
    ExpectEq(w3trainer::FormatSetTimeCommand(14, 30), "settime(0, 14, 30, 0)", "settime days=0 hours=14 minutes=30");
    ExpectEq(w3trainer::FormatSetTimeCommand(99, -5), "settime(0, 23, 0, 0)", "settime clamps out-of-range");
    ExpectEq(w3trainer::SanitizeConsoleArg("Aerondight';god\n"), "Aerondightgod", "sanitizer strips quotes/semicolon/newline");
}

void TestCsvParser() {
    auto fields = w3trainer::ParseCsvLine("aerondight,\"Sword, \"\"Silver\"\"\",Weapon,12");
    ExpectTrue(fields.size() == 4, "RFC 4180 CSV field count");
    if (fields.size() == 4) {
        ExpectEq(fields[0], "aerondight", "CSV field 0");
        ExpectEq(fields[1], "Sword, \"Silver\"", "CSV quoted comma and escaped quote");
        ExpectEq(fields[2], "Weapon", "CSV field 2");
        ExpectEq(fields[3], "12", "CSV field 3");
    }
}

void TestGameRootResolver() {
    std::string path = "D:\\bin\\Games\\Witcher3\\bin\\x64_dx12\\witcher3.exe";
    ExpectEq(w3trainer::ResolveWitcherRootFromExe(path), "D:\\bin\\Games\\Witcher3", "rfind handles parent \\bin\\ directory");
}

void TestFuzzyMatch() {
    ExpectTrue(w3trainer::FuzzyMatch("Aerondight Silver Sword", "aero"), "substring fuzzy match");
    ExpectTrue(w3trainer::FuzzyMatch("Aerondight Silver Sword", "ass"), "subsequence fuzzy match");
    ExpectTrue(!w3trainer::FuzzyMatch("Aerondight", "zzz"), "non-matching query");
}

}  // namespace

int main() {
    TestGeneralIniPatching();
    TestSetTimeAndSanitizer();
    TestCsvParser();
    TestGameRootResolver();
    TestFuzzyMatch();

    if (gFailures > 0) {
        std::cerr << gFailures << " test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All core unit tests passed.\n";
    return EXIT_SUCCESS;
}
