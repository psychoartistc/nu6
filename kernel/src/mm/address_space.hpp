#pragma once

#include <mm/virtual/slub_backend.hpp>
#include <mm/kernel_mm.hpp>
#include <mm/virtual/aslr.hpp>

namespace mm {
using user_vma_tree_t = vma_tree<>;

// address space for a userland process
template <typename T_vma> class address_space {
private:
  std::pair<std::uintptr_t, std::uintptr_t> m_bounds{};

  T_vma m_vmaTree;
  page_table m_pageTable{};

public:
  address_space()
    requires std::same_as<T_vma, kernel_vma_tree_t>
      : m_bounds(aslr_manager::generate_kernel()), m_vmaTree(m_bounds) {}

  address_space()
    requires std::same_as<T_vma, user_vma_tree_t>
      : m_bounds(aslr_manager::generate_user()), m_vmaTree(m_bounds) {}

  std::pair<std::uintptr_t, std::uintptr_t> bounds() const { return m_bounds; }

  T_vma &vma_tree() { return m_vmaTree; }
  page_table &page_table() { return m_pageTable; }

  std::expected<void *, page_table::error_code>
  allocate_virtual(std::size_t size, protection prot,
                   bool no_demand_paging = false, bool bypass_wxorx = false) {
    if (!bypass_wxorx && prot_violates_wxorx(prot))
      return std::unexpected<page_table::error_code>(
          page_table::error_code::wxorx_violation);

    auto res = m_vmaTree.allocate(size);
    if (!res)
      return std::unexpected<page_table::error_code>(
          page_table::error_code::tree_error);

    if (no_demand_paging) {
      // map immediately
      auto res2 = map_vma(m_pageTable, *res, prot, bypass_wxorx);
      if (!res2)
        return std::unexpected<page_table::error_code>(res2.error());
    }

    res->bypass_wxorx = bypass_wxorx;
    res->protect = prot;

    // in demand paging, mapping and physical allocation
    // is done when a page fault occurs, so we ignore mapping here obviously
    // and return an unmapped address
    return reinterpret_cast<void *>(res->address);
  }

  std::expected<void, page_table::error_code> free_virtual(void *ptr) {
    vma *area = m_vmaTree.find(reinterpret_cast<std::uintptr_t>(ptr));
    if (!area)
      return std::unexpected<page_table::error_code>(
          page_table::error_code::tree_error);

    if (area->flags.test(vma::vma_flags::mapped)) {
      for (std::size_t i = 0; i < area->count; i++) {
        std::uintptr_t virt = area->address + i * PAGE_SIZE;
        auto res = m_pageTable.physical_of(virt);
        if (!res)
          return std::unexpected<page_table::error_code>(res.error());

        if (!page_allocator::free(*res, 1))
          return std::unexpected<page_table::error_code>(
              page_table::error_code::bad_address);
      }

      auto res = m_pageTable.unmap(area->address, area->count);
      if (!res)
        return std::unexpected<page_table::error_code>(res.error());
    }

    area->flags.set(vma::vma_flags::mapped, false);
    bool a = m_vmaTree.free({area->address, area->count, area->protect,
                             area->flags.test(vma::vma_flags::bypass_wxorx),
                             area->flags.test(vma::vma_flags::mapped)});
    if (!a) {
      pr_warn("failed to free vma [0x%p, 0x%p] back to tree", area->address,
              area->address + area->count * PAGE_SIZE);
      return std::unexpected<page_table::error_code>(
          page_table::error_code::tree_error);
    }

    return {};
  }
};

using user_address_space = address_space<user_vma_tree_t>;
using kernel_address_space = address_space<kernel_vma_tree_t>;
} // namespace mm
