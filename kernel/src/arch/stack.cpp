#include <arch/stack.hpp>
#include <mm/common.hpp>
#include <mm/stl.hpp>
#include <mm/address_space.hpp>

namespace arch {

void stack::enter(std::function<void()> fn) const {
  // pr_info("entering 0x%p", top());
  stack_enter(
      top(),
      [](void *arg) {
        auto *func = static_cast<std::function<void()> *>(arg);
        if (func && *func)
          (*func)();
      },
      &fn);
}

stack::stack(std::uintptr_t t) : m_top(t) {}

stack stack::new_kernel() {
  namespace kmm = ::mm;

  auto &kspace = kmm::kernel_address_space::kernel();
  auto res = kspace.allocate_virtual(
      KERNEL_STACK_PAGES * kmm::PAGE_SIZE,
      kmm::protection::kernel | kmm::protection::write | kmm::protection::read,
      true, false);

  assert(res && "failure to allocate a kernel stack");

  std::uintptr_t ptr = reinterpret_cast<std::uintptr_t>(*res);
  return stack(ptr + KERNEL_STACK_PAGES * ::mm::PAGE_SIZE);
}

} // namespace arch
