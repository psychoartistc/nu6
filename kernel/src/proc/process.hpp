#pragma once

#include <optional>
#include <std/vendor/veque.hpp>
#include <mm/address_space.hpp>
#include <memory>

namespace proc {
class process : public std::enable_shared_from_this<process> {
public:
  using pointer = std::shared_ptr<process>;

private:
  // if this is null that means we are in kernel space
private:
  mm::user_address_space m_addressSpace;
  std::vector<pointer> m_children;
  int m_pid{0};

  static pointer s_pCurrent;

public:
  process();

  void set_current();

  void on_exception(std::uint64_t int_no);

  mm::user_address_space &address_space();

  int pid() const { return m_pid; }

  static pointer current();
  static void enter_kernel();
};
} // namespace proc
