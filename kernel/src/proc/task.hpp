#pragma once

#include <array>
#include <arch/stack.hpp>
#include <bitset>
#include <cstdint>
#include <cstddef>

extern "C" {
extern void task_switch(std::uint64_t *old, std::uint64_t newRsp);
extern void task_trampoline(void);
void task_first_run(void);
void task_exit(void);
}
