#include <proc/task.hpp>
#include <mm/common.hpp>

namespace proc {

std::uintptr_t task::initialize_stack() {
  m_stack = arch::stack::new_kernel();
  std::uintptr_t top =
      (m_stack.top() + arch::stack::KERNEL_STACK_PAGES * mm::PAGE_SIZE) &
      ~0xFULL;

  std::uintptr_t *sp = reinterpret_cast<std::uintptr_t *>(top);

  *--sp = reinterpret_cast<std::uintptr_t>(task_trampoline); // return
  *--sp = 0;                                                 // rbp
  *--sp = 0;                                                 // rbx
  *--sp = reinterpret_cast<std::uintptr_t>(m_taskFnPtr);     // r12
  *--sp = reinterpret_cast<std::uintptr_t>(m_taskArg);       // r13
  *--sp = 0;                                                 // r14
  *--sp = 0;                                                 // r15

  return reinterpret_cast<std::uintptr_t>(sp);
}

std::shared_ptr<task> task::s_current = nullptr;

void task::set_current(std::shared_ptr<task> t) { s_current = t; }

std::shared_ptr<task> task::current() { return s_current; }

task::task(std::function<void()> fn, std::int8_t nice, bool kernel)
    : m_taskFn(fn), m_nice(nice), m_bIsKernel(kernel) {
  m_taskArg = &m_taskFn;
  m_taskFnPtr = [](void *arg) {
    std::function<void()> *ptr = reinterpret_cast<std::function<void()> *>(arg);
    (*ptr)();
  };

  m_rsp = initialize_stack();
}
} // namespace proc
