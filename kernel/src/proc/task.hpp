#pragma once

#include <array>
#include <arch/stack.hpp>
#include <bitset>
#include <cstdint>
#include <cstddef>
#include <memory>

extern "C" {
extern void task_switch(std::uint64_t *old, std::uint64_t newRsp);
extern void task_trampoline(void);
void task_first_run(void);
void task_exit(void);
}

namespace proc {
class task : public std::enable_shared_from_this<task> {
public:
  using task_fn_t = void (*)(void *arg);

private:
  static std::shared_ptr<task> s_current;

private:
  arch::stack m_stack{0x0};

  std::uintptr_t m_rsp = 0x0;
  std::function<void()> m_taskFn;
  task_fn_t m_taskFnPtr = nullptr;
  void *m_taskArg = nullptr;

  std::int8_t m_nice = 0;

  // doesnt do anything yet
  bool m_bIsKernel = false;

private:
  std::uintptr_t initialize_stack();

public:
  task(std::function<void()> fn, std::int8_t nice, bool kernel = true);

  static void set_current(std::shared_ptr<task>);
  static std::shared_ptr<task> current();

  bool is_kernel() const { return m_bIsKernel; }
  std::int8_t nice() const { return m_nice; }
};
} // namespace proc
