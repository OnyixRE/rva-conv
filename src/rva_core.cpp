#include "rva_core.h"

namespace rvacore {

namespace {

std::optional<uint64_t> read_le(const uint8_t* bytes, size_t size, size_t offset, size_t width) {
    if (width == 0 || width > 8 || offset > size || size - offset < width) return std::nullopt;
    uint64_t value = 0;
    for (size_t i = 0; i < width; ++i) value |= static_cast<uint64_t>(bytes[offset + i]) << (8 * i);
    return value;
}

}

std::optional<SectionTable> parse_section_table(const uint8_t* bytes, size_t size, std::string& error) {
    if (size < 64) { error = "file smaller than DOS header"; return std::nullopt; }
    if (bytes[0] != 'M' || bytes[1] != 'Z') { error = "missing MZ signature"; return std::nullopt; }
    auto lfanew = read_le(bytes, size, 0x3c, 4);
    if (!lfanew) { error = "e_lfanew unreadable"; return std::nullopt; }
    const size_t pe_off = static_cast<size_t>(*lfanew);
    if (pe_off + 24 > size) { error = "PE signature beyond EOF"; return std::nullopt; }
    if (bytes[pe_off] != 'P' || bytes[pe_off + 1] != 'E' || bytes[pe_off + 2] || bytes[pe_off + 3]) {
        error = "missing PE\\0\\0 signature";
        return std::nullopt;
    }

    const size_t coff_off = pe_off + 4;
    auto nsec = read_le(bytes, size, coff_off + 2, 2);
    auto optsize = read_le(bytes, size, coff_off + 16, 2);
    if (!nsec || !optsize) { error = "COFF header truncated"; return std::nullopt; }
    if (*nsec > 96) { error = "section count out of range"; return std::nullopt; }

    const size_t opt_off = coff_off + 20;
    if (opt_off + *optsize > size) { error = "optional header beyond EOF"; return std::nullopt; }

    auto magic = read_le(bytes, size, opt_off, 2);
    if (!magic) { error = "optional header truncated"; return std::nullopt; }
    const bool plus = *magic == 0x20b;
    if (!plus && *magic != 0x10b) { error = "unknown optional header magic"; return std::nullopt; }

    auto base = read_le(bytes, size, opt_off + (plus ? 24 : 28), plus ? 8 : 4);
    if (!base) { error = "image base unreadable"; return std::nullopt; }

    const size_t sec_off = opt_off + *optsize;
    if (sec_off + static_cast<size_t>(*nsec) * 40 > size) { error = "section table beyond EOF"; return std::nullopt; }

    SectionTable table{};
    table.pe32_plus = plus;
    table.image_base = *base;
    table.file_size = size;
    for (uint16_t i = 0; i < *nsec; ++i) {
        const size_t s = sec_off + i * 40;
        SectionEntry se{};
        char name[9] = {};
        for (int c = 0; c < 8; ++c) name[c] = static_cast<char>(bytes[s + c]);
        se.name = name;
        auto vsz = read_le(bytes, size, s + 8, 4);
        auto va = read_le(bytes, size, s + 12, 4);
        auto rsz = read_le(bytes, size, s + 16, 4);
        auto rptr = read_le(bytes, size, s + 20, 4);
        auto schars = read_le(bytes, size, s + 36, 4);
        if (!vsz || !va || !rsz || !rptr || !schars) { error = "section entry truncated"; return std::nullopt; }
        se.virtual_size = static_cast<uint32_t>(*vsz);
        se.virtual_address = static_cast<uint32_t>(*va);
        se.size_of_raw_data = static_cast<uint32_t>(*rsz);
        se.pointer_to_raw_data = static_cast<uint32_t>(*rptr);
        se.characteristics = static_cast<uint32_t>(*schars);
        table.sections.push_back(se);
    }
    return table;
}

std::optional<uint32_t> rva_to_offset(const SectionTable& table, uint32_t rva) {
    if (table.sections.empty()) return std::nullopt;
    uint32_t first_rva = table.sections[0].virtual_address;
    if (rva < first_rva) {
        if (rva >= table.file_size) return std::nullopt;
        return rva;
    }
    for (const SectionEntry& s : table.sections) {
        const uint32_t vsize = s.virtual_size > s.size_of_raw_data ? s.virtual_size : s.size_of_raw_data;
        if (rva >= s.virtual_address && rva < s.virtual_address + vsize) {
            const uint32_t into = rva - s.virtual_address;
            if (into >= s.size_of_raw_data) return std::nullopt;
            return s.pointer_to_raw_data + into;
        }
    }
    return std::nullopt;
}

std::optional<uint32_t> offset_to_rva(const SectionTable& table, uint32_t offset) {
    if (offset >= table.file_size) return std::nullopt;
    for (const SectionEntry& s : table.sections) {
        if (s.size_of_raw_data == 0) continue;
        if (offset >= s.pointer_to_raw_data && offset < s.pointer_to_raw_data + s.size_of_raw_data) {
            return s.virtual_address + (offset - s.pointer_to_raw_data);
        }
    }
    return std::nullopt;
}

std::optional<uint64_t> rva_to_va(const SectionTable& table, uint32_t rva) {
    auto mapped = rva_to_offset(table, rva);
    if (!mapped && rva < (table.sections.empty() ? 0u : table.sections[0].virtual_address)) {
        auto hdr = rva_to_offset(table, rva);
        if (!hdr) return std::nullopt;
    }
    return table.image_base + rva;
}

std::string section_for_rva(const SectionTable& table, uint32_t rva) {
    for (const SectionEntry& s : table.sections) {
        const uint32_t vsize = s.virtual_size > s.size_of_raw_data ? s.virtual_size : s.size_of_raw_data;
        if (rva >= s.virtual_address && rva < s.virtual_address + vsize) return s.name;
    }
    if (!table.sections.empty() && rva < table.sections[0].virtual_address) return "header";
    return "";
}

}
