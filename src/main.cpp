#include <windows.h>
#include "rva_core.h"
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

static void usage() {
    std::fputs(
        "rva-conv - RVA / file offset / VA conversion via the section table\n"
        "usage: rva-conv [--json] <file> (--rva N | --offset N | --va N)\n"
        "  N accepts 0x hex or decimal\n",
        stderr);
}

static bool read_stdin(std::vector<uint8_t>& out) {
    uint8_t chunk[65536];
    size_t got;
    while ((got = std::fread(chunk, 1, sizeof chunk, stdin)) > 0) {
        out.insert(out.end(), chunk, chunk + got);
        if (std::ferror(stdin)) return false;
    }
    return true;
}

static std::wstring make_long_path(const wchar_t* raw) {
    std::wstring w = raw;
    if (w.starts_with(L"\\\\?\\") || w.size() < 248) return w;
    if (w.starts_with(L"\\\\")) return L"\\\\?\\UNC\\" + w.substr(2);
    return L"\\\\?\\" + w;
}

static bool parse_number(const wchar_t* text, uint64_t& out) {
    if (!*text) return false;
    wchar_t* end = nullptr;
    out = std::wcstoull(text, &end, 0);
    return end && *end == L'\0';
}

int wmain(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);

    bool json = false;
    const wchar_t* path_arg = nullptr;
    int mode = 0;
    uint64_t input_value = 0;
    for (int i = 1; i < argc; ++i) {
        std::wstring_view arg = argv[i];
        if (arg == L"--json") json = true;
        else if (arg == L"--help" || arg == L"-h") { usage(); return 0; }
        else if (arg == L"--rva" || arg == L"--offset" || arg == L"--va") {
            if (i + 1 >= argc) { usage(); return 2; }
            if (!parse_number(argv[++i], input_value)) {
                std::fwprintf(stderr, L"rva-conv: bad number %s\n", argv[i]);
                return 2;
            }
            mode = arg == L"--rva" ? 1 : (arg == L"--offset" ? 2 : 3);
        } else if (!path_arg) path_arg = argv[i];
        else { usage(); return 2; }
    }
    if (!path_arg || mode == 0) { usage(); return 2; }

    std::vector<uint8_t> bytes;
    if (wcscmp(path_arg, L"-") == 0) {
        if (!read_stdin(bytes)) { std::fputs("rva-conv: stdin read failed\n", stderr); return 1; }
    } else {
        HANDLE file = CreateFileW(make_long_path(path_arg).c_str(), GENERIC_READ,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            std::fwprintf(stderr, L"rva-conv: cannot open %s (win32 error %lu)\n", path_arg, GetLastError());
            return 1;
        }
        LARGE_INTEGER file_size;
        if (!GetFileSizeEx(file, &file_size)) { CloseHandle(file); return 1; }
        bytes.resize(static_cast<size_t>(file_size.QuadPart));
        DWORD total = 0;
        while (static_cast<size_t>(total) < bytes.size()) {
            DWORD got = 0;
            if (!ReadFile(file, bytes.data() + total, static_cast<DWORD>(bytes.size() - total), &got, nullptr) || got == 0) break;
            total += got;
        }
        CloseHandle(file);
        bytes.resize(total);
    }

    std::string error;
    auto table = rvacore::parse_section_table(bytes.data(), bytes.size(), error);
    if (!table) {
        std::fprintf(stderr, "rva-conv: %s\n", error.c_str());
        return 1;
    }

    const rvacore::SectionTable& t = *table;
    const uint32_t input32 = static_cast<uint32_t>(input_value);
    if (input_value > 0xffffffffull) { std::fputs("rva-conv: value does not fit in 32 bits\n", stderr); return 2; }

    std::optional<uint32_t> rva, offset;
    std::optional<uint64_t> va;
    const char* section = "";
    if (mode == 1) {
        rva = input32;
        offset = rvacore::rva_to_offset(t, input32);
        va = rvacore::rva_to_va(t, input32);
        section = rvacore::section_for_rva(t, input32).c_str();
    } else if (mode == 2) {
        offset = input32;
        rva = rvacore::offset_to_rva(t, input32);
        va = rva ? std::optional<uint64_t>(t.image_base + *rva) : std::nullopt;
        section = rva ? rvacore::section_for_rva(t, *rva).c_str() : "";
    } else {
        va = input_value;
        if (input_value < t.image_base || input_value - t.image_base > 0xffffffffull) {
            std::fputs("rva-conv: VA outside image_base range\n", stderr);
            return 1;
        }
        rva = static_cast<uint32_t>(input_value - t.image_base);
        offset = rvacore::rva_to_offset(t, *rva);
        section = rvacore::section_for_rva(t, *rva).c_str();
    }

    if (json) {
        std::string out = "{\"ok\":true,\"tool\":\"rva-conv\",\"rva\":";
        out += rva ? std::to_string(*rva) : "null";
        out += ",\"offset\":";
        out += offset ? std::to_string(*offset) : "null";
        out += ",\"va\":";
        out += va ? std::to_string(*va) : "null";
        out += ",\"section\":\"";
        out += section;
        out += "\"}\n";
        std::fwrite(out.data(), 1, out.size(), stdout);
    } else {
        char line[256];
        std::snprintf(line, sizeof line, "rva     %s\noffset  %s\nva      %s\nsection %s\n",
            rva ? [&] { static char b[24]; std::snprintf(b, 24, "0x%08x", *rva); return b; }() : "unmapped",
            offset ? [&] { static char b[24]; std::snprintf(b, 24, "0x%08x", *offset); return b; }() : "unmapped",
            va ? [&] { static char b[24]; std::snprintf(b, 24, "0x%012llx", static_cast<unsigned long long>(*va)); return b; }() : "unmapped",
            *section ? section : "(header)");
        std::fputs(line, stdout);
    }
    return 0;
}
