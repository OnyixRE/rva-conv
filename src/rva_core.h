#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace rvacore {

struct SectionEntry {
    std::string name;
    uint32_t virtual_size;
    uint32_t virtual_address;
    uint32_t size_of_raw_data;
    uint32_t pointer_to_raw_data;
    uint32_t characteristics;
};

struct SectionTable {
    bool pe32_plus;
    uint64_t image_base;
    std::vector<SectionEntry> sections;
    uint64_t file_size;
};

std::optional<SectionTable> parse_section_table(const uint8_t* bytes, size_t size, std::string& error);

// Exact mapping: an RVA inside a section's raw data maps linearly. Header RVAs
// (below the first section) map 1:1 to file offsets. Discardable-to-EOF tail
// (raw size 0 but virtual size > 0) has no file mapping.
std::optional<uint32_t> rva_to_offset(const SectionTable& table, uint32_t rva);
std::optional<uint32_t> offset_to_rva(const SectionTable& table, uint32_t offset);
std::optional<uint64_t> rva_to_va(const SectionTable& table, uint32_t rva);

std::string section_for_rva(const SectionTable& table, uint32_t rva);

}
