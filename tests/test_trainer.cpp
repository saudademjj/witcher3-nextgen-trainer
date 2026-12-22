#include "../src/database.h"
#include "../src/trainer_core.hpp"

#include <iostream>

static int failures = 0;
static void Check(bool ok, const char* name) {
    if (!ok) { std::cerr << "[FAIL] " << name << "\n"; ++failures; }
}

static void CheckCatalog(const std::vector<DbEntry>& entries, std::size_t minimum, const char* name) {
    Check(entries.size() >= minimum, name);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        Check(!e.category.empty() && !e.name.empty() && !e.code.empty(), "catalogue entry has empty fields");
        Check(e.iconIndex == static_cast<int>(i), "icon index does not match the atlas order");
        Check(e.code.find(L'\'') == std::wstring::npos, "code would break the console command");
    }
}

int main() {
    using namespace w3trainer;

    // The catalogue may grow but must never shrink.
    CheckCatalog(GetBuiltinItems(), 361, "at least 361 items");
    CheckCatalog(GetBuiltinNpcs(), 70, "at least 70 NPCs");

    Check(PatchGeneralIniContent("[General]\r\n;DBGConsoleOn=true\r\nA=1") ==
          "[General]\r\n;DBGConsoleOn=true\r\nA=1\r\nDBGConsoleOn=true", "commented key is not enabled");
    Check(PatchGeneralIniContent("[general]\r\nDBGConsoleOn=false\r\nA=1") ==
          "[general]\r\nDBGConsoleOn=true\r\nA=1", "false is replaced in place");
    Check(PatchGeneralIniContent("[General]\nA=1\n[Other]\nB=2") ==
          "[General]\nA=1\nDBGConsoleOn=true\n[Other]\nB=2", "key stays inside [General]");
    const std::string enabled = "\xEF\xBB\xBF[General]\r\nDBGConsoleOn=true\r\n";
    Check(PatchGeneralIniContent(enabled) == enabled, "enabled file is unchanged");

    Check(ResolveWitcherRootFromExe("D:\\bin\\Games\\W3\\bin\\x64_dx12\\witcher3.exe") == "D:\\bin\\Games\\W3",
          "parent folder named bin");
    Check(ParseCsvLine("cat,\"a, \"\"b\"\"\",code") == std::vector<std::string>({"cat", "a, \"b\"", "code"}),
          "quoted CSV field");

    if (failures == 0) std::cout << "all tests passed\n";
    return failures == 0 ? 0 : 1;
}
