#pragma once

#include <arch/smp/core.hpp>
#include <std/vendor/plf_queue.hpp>
#include <proc/task.hpp>

namespace proc {
class run_queue {
private:
  std::queue<std::shared_ptr<task>> m_tasks;
  arch::smp::core *m_core;

public:
  std::shared_ptr<task> next_task();

  void initialize();

  // next_task() switcher loop
  void run();
};
} // namespace proc
