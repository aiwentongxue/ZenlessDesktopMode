#import "MachOImage.hpp"

#include <algorithm>
#include <cstring>
#include <libkern/OSCacheControl.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>

namespace zzz {
namespace {

template<class Visitor>
void VisitCommands(const mach_header_64 &header, Visitor visit) {
    if (header.magic != MH_MAGIC_64 || header.cputype != CPU_TYPE_ARM64) return;
    const auto *cursor = reinterpret_cast<const uint8_t *>(&header + 1);
    size_t remaining = header.sizeofcmds;
    for (unsigned i = 0; i < header.ncmds && remaining >= sizeof(load_command); ++i) {
        const auto &command = *reinterpret_cast<const load_command *>(cursor);
        if (command.cmdsize < sizeof(command) || command.cmdsize > remaining) return;
        if (!visit(command)) return;
        cursor += command.cmdsize;
        remaining -= command.cmdsize;
    }
}

} // namespace

bool MachOImage::hasUUID(const ImageUUID &uuid) const {
    bool matches = false;
    VisitCommands(header_, [&](const load_command &command) {
        if (command.cmd != LC_UUID || command.cmdsize < sizeof(uuid_command)) return true;
        const auto &info = reinterpret_cast<const uuid_command &>(command);
        matches = std::equal(uuid.begin(), uuid.end(), info.uuid);
        return false;
    });
    return matches;
}

const section_64 *MachOImage::section(const char *segmentName, const char *sectionName) const {
    const section_64 *found = nullptr;
    VisitCommands(header_, [&](const load_command &command) {
        if (command.cmd != LC_SEGMENT_64 || command.cmdsize < sizeof(segment_command_64)) return true;
        const auto &segment = reinterpret_cast<const segment_command_64 &>(command);
        if (std::strncmp(segment.segname, segmentName, sizeof(segment.segname)) != 0) return true;
        if (segment.nsects > (command.cmdsize - sizeof(segment)) / sizeof(section_64)) return false;
        const auto *sections = reinterpret_cast<const section_64 *>(&segment + 1);
        for (uint32_t i = 0; i < segment.nsects; ++i) {
            if (std::strncmp(sections[i].sectname, sectionName, sizeof(sections[i].sectname)) != 0) continue;
            found = &sections[i];
            break;
        }
        return false;
    });
    return found;
}

desktop::compat::Text MachOImage::text() const {
    const auto *code = section("__TEXT", "__text");
    if (!code || code->addr > UINT32_MAX || code->size > UINT32_MAX - code->addr ||
        code->addr % sizeof(uint32_t) || code->size % sizeof(uint32_t)) return {};
    return {static_cast<uint32_t>(code->addr),
            {reinterpret_cast<const uint32_t *>(address(code->addr)), code->size / sizeof(uint32_t)}};
}

bool MachOImage::contains(const char *segmentName, const char *sectionName, uintptr_t offset, size_t size) const {
    const auto *area = section(segmentName, sectionName);
    return area && offset >= area->addr && size <= area->size && offset - area->addr <= area->size - size;
}

bool MachOImage::matchesCode(uint32_t offset, std::span<const uint32_t> words) const {
    return offset % alignof(uint32_t) == 0 && contains("__TEXT", "__text", offset, words.size_bytes()) &&
        std::memcmp(reinterpret_cast<const void *>(address(offset)), words.data(), words.size_bytes()) == 0;
}

bool MachOImage::replaceCode(uint32_t offset, std::span<const uint32_t> expected,
                             std::span<const uint32_t> replacement) const {
    if (expected.empty() || expected.size() != replacement.size() || !matchesCode(offset, expected)) return false;
    const auto location = address(offset);
    const mach_vm_address_t page = location & ~(mach_vm_address_t(vm_page_size) - 1);
    if (location - page + expected.size_bytes() > vm_page_size) return false;
    auto task = mach_task_self();
    if (mach_vm_protect(task, page, vm_page_size, false,
                        VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY) != KERN_SUCCESS) return false;

    auto *words = reinterpret_cast<uint32_t *>(location);
    const auto write = [&](std::span<const uint32_t> instructions) {
        if (instructions.size() == 1) __atomic_store_n(words, instructions.front(), __ATOMIC_RELAXED);
        else std::memcpy(words, instructions.data(), instructions.size_bytes());
        sys_icache_invalidate(words, instructions.size_bytes());
    };
    write(replacement);
    const auto executable = VM_PROT_READ | VM_PROT_EXECUTE;
    if (mach_vm_protect(task, page, vm_page_size, false, executable) == KERN_SUCCESS) return true;
    write(expected);
    mach_vm_protect(task, page, vm_page_size, false, executable);
    return false;
}

bool MachOImage::changeCode(std::span<const InstructionChange> changes) const {
    for (const auto &change : changes) {
        if (!matchesCode(change.offset, {&change.before, 1})) return false;
    }
    size_t count = 0;
    for (const auto &change : changes) {
        if (!replaceCode(change.offset, {&change.before, 1}, {&change.after, 1})) {
            while (count) {
                const auto &applied = changes[--count];
                replaceCode(applied.offset, {&applied.after, 1}, {&applied.before, 1});
            }
            return false;
        }
        ++count;
    }
    return true;
}

} // namespace zzz
