#include "../src/rva_core.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>

static const uint8_t* load(const char* path, std::vector<uint8_t>& buf) {
    std::ifstream in(path, std::ios::binary);
    buf.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return buf.data();
}

int main(int argc, char** argv) {
    if (argc != 2) { fprintf(stderr, "usage: test_core <fixture.exe>\n"); return 2; }
    std::vector<uint8_t> buf;
    const uint8_t* bytes = load(argv[1], buf);

    std::string error;
    auto t = rvacore::parse_section_table(bytes, buf.size(), error);
    assert(t && error.empty());
    assert(t->pe32_plus && t->image_base == 0x140000000);
    assert(t->sections.size() == 3);
    assert(t->sections[0].name == ".text" && t->sections[0].virtual_address == 0x1000 && t->sections[0].pointer_to_raw_data == 0x400);

    auto off = rvacore::rva_to_offset(*t, 0x1000);
    assert(off && *off == 0x400);
    auto rva = rvacore::offset_to_rva(*t, 0x400);
    assert(rva && *rva == 0x1000);

    auto mid = rvacore::rva_to_offset(*t, 0x1005);
    assert(mid && *mid == 0x405);
    auto back = rvacore::offset_to_rva(*t, *mid);
    assert(back && *back == 0x1005);

    auto hdr = rvacore::rva_to_offset(*t, 0x10);
    assert(hdr && *hdr == 0x10);

    assert(!rvacore::rva_to_offset(*t, 0x1000000));
    assert(!rvacore::offset_to_rva(*t, 0xFFFFFFF0));

    auto sec = rvacore::section_for_rva(*t, 0x1000);
    assert(sec == ".text");
    assert(rvacore::section_for_rva(*t, 0x5) == "header");
    assert(rvacore::section_for_rva(*t, 0x7F000000).empty());

    auto va = rvacore::rva_to_va(*t, 0x1000);
    assert(va && *va == 0x140001000);

    auto trunc = buf;
    trunc.resize(200);
    assert(!rvacore::parse_section_table(trunc.data(), trunc.size(), error));

    puts("test_core: all assertions passed");
    return 0;
}
