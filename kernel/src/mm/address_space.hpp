#pragma once

#include <mm/virtual/vma_tree.hpp>
#include <mm/virtual/page_table.hpp>
#include <mm/virtual/aslr.hpp>

namespace mm {
using user_vma_tree_t = vma_tree<>;

template <typename T_vma> class address_space;

using user_address_space = address_space<user_vma_tree_t>;
using kernel_address_space = address_space<kernel_vma_tree_t>;

struct base_address_space {
  static kernel_address_space s_kernelSpace;
};

// address space for a userland process
// c++ has a weird inheritance rule so we inherit
// base_address_space because we need the static variable
// to be initialized only once
template <typename T_vma> class address_space : base_address_space {
private:
  std::pair<std::uintptr_t, std::uintptr_t> m_bounds{};

  T_vma m_vmaTree;
  page_table m_pageTable{};

public:
  void initialize()
    requires std::same_as<T_vma, kernel_vma_tree_t>
  {
    m_bounds = aslr_manager::generate_kernel();
    m_vmaTree.initialize(m_bounds);
    m_pageTable.initialize();
  }
  void initialize()
    requires std::same_as<T_vma, user_vma_tree_t>
  {
    m_bounds = aslr_manager::generate_user();
    m_vmaTree.initialize(m_bounds);
    m_pageTable.initialize();
  }

  static kernel_address_space &kernel() { return s_kernelSpace; }

  static void initialize_kernel() { s_kernelSpace.initialize(); }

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
      auto res2 = m_pageTable.map_vma(*res, prot, bypass_wxorx);
      if (!res2)
        return std::unexpected<page_table::error_code>(res2.error());
    }

    res->flags.set(vma::vma_flags::bypass_wxorx, bypass_wxorx);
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

    bool mapped = area->flags.test(vma::vma_flags::mapped);
    if (mapped) {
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
    bool a = m_vmaTree.free(
        {area->address, area->count, area->protect, area->flags});
    if (!a) {
      pr_warn("failed to free vma [0x%p, 0x%p] back to tree", area->address,
              area->address + area->count * PAGE_SIZE);
      return std::unexpected<page_table::error_code>(
          page_table::error_code::tree_error);
    }

    return {};
  }
};

} // namespace mm
