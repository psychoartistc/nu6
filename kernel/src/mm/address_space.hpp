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
};

using user_address_space = address_space<user_vma_tree_t>;
using kernel_address_space = address_space<kernel_vma_tree_t>;
} // namespace mm
