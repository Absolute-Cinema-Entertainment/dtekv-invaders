#include "profile.h"

#ifdef PROFILE
#include "../lib/time4riscv/dtekv-lib.h"

#include <stdint.h>

// If profiling has not yet completed.
bool profiling = false;

// The number of frames profiled.
static uint16_t profiled_frames = 0;

// Sums of performance counters during profiling.
static uint64_t mcycle = 0;
static uint64_t minstret = 0;
static uint64_t mhpmcounter3 = 0;
static uint64_t mhpmcounter4 = 0;
static uint64_t mhpmcounter5 = 0;
static uint64_t mhpmcounter6 = 0;
static uint64_t mhpmcounter7 = 0;
static uint64_t mhpmcounter8 = 0;
static uint64_t mhpmcounter9 = 0;

// Concatenate `high` and `low` into one integer
// with its high 32 bits from `high` and low 32 bits from `low`.
static uint64_t concat(const uint32_t high, const uint32_t low) {
  return ((uint64_t)high << 32U) | (uint64_t)low;
}

// Print `v` split up into its high and low bits in hexadecimal,
// as well as the low bits in decimal, to the host.
static void print_hex64(const uint64_t v) {
  const uint32_t high = v >> 32U;
  const uint32_t low = (uint32_t)(v & 0xffffffffU);

  print_hex32(high);
  printc(' ');
  print_hex32(low);
  printc(' ');
  print_dec(low);
}

// Reset all relevant hardware counters.
void begin_profile() {
  asm volatile("csrw mcycle, x0");
  asm volatile("csrw mcycleh, x0");
  asm volatile("csrw minstret, x0");
  asm volatile("csrw minstreth, x0");
  asm volatile("csrw mhpmcounter3, x0");
  asm volatile("csrw mhpmcounter3h, x0");
  asm volatile("csrw mhpmcounter4, x0");
  asm volatile("csrw mhpmcounter4h, x0");
  asm volatile("csrw mhpmcounter5, x0");
  asm volatile("csrw mhpmcounter5h, x0");
  asm volatile("csrw mhpmcounter6, x0");
  asm volatile("csrw mhpmcounter6h, x0");
  asm volatile("csrw mhpmcounter7, x0");
  asm volatile("csrw mhpmcounter7h, x0");
  asm volatile("csrw mhpmcounter8, x0");
  asm volatile("csrw mhpmcounter8h, x0");
  asm volatile("csrw mhpmcounter9, x0");
  asm volatile("csrw mhpmcounter9h, x0");
}

// Read all relevant hardware counters and add their values to the sums,
// printing the sums to the host if the profiling is now done.
//
// Based on "DTEK-V Hardware Counter Introduction".
void finish_profile() {
  if (profiling) {
    profiled_frames++;

    uint32_t mcycle_l;
    asm("csrr %0, mcycle" : "=r"(mcycle_l));
    uint32_t mcycle_h;
    asm("csrr %0, mcycleh" : "=r"(mcycle_h));

    uint32_t minstret_l;
    asm("csrr %0, minstret" : "=r"(minstret_l));
    uint32_t minstret_h;
    asm("csrr %0, minstreth" : "=r"(minstret_h));

    uint32_t mhpmcounter3_l;
    asm("csrr %0, mhpmcounter3" : "=r"(mhpmcounter3_l));
    uint32_t mhpmcounter3_h;
    asm("csrr %0, mhpmcounter3h" : "=r"(mhpmcounter3_h));

    uint32_t mhpmcounter4_l;
    asm("csrr %0, mhpmcounter4" : "=r"(mhpmcounter4_l));
    uint32_t mhpmcounter4_h;
    asm("csrr %0, mhpmcounter4h" : "=r"(mhpmcounter4_h));

    uint32_t mhpmcounter5_l;
    asm("csrr %0, mhpmcounter5" : "=r"(mhpmcounter5_l));
    uint32_t mhpmcounter5_h;
    asm("csrr %0, mhpmcounter5h" : "=r"(mhpmcounter5_h));

    uint32_t mhpmcounter6_l;
    asm("csrr %0, mhpmcounter6" : "=r"(mhpmcounter6_l));
    uint32_t mhpmcounter6_h;
    asm("csrr %0, mhpmcounter6h" : "=r"(mhpmcounter6_h));

    uint32_t mhpmcounter7_l;
    asm("csrr %0, mhpmcounter7" : "=r"(mhpmcounter7_l));
    uint32_t mhpmcounter7_h;
    asm("csrr %0, mhpmcounter7h" : "=r"(mhpmcounter7_h));

    uint32_t mhpmcounter8_l;
    asm("csrr %0, mhpmcounter8" : "=r"(mhpmcounter8_l));
    uint32_t mhpmcounter8_h;
    asm("csrr %0, mhpmcounter8h" : "=r"(mhpmcounter8_h));

    uint32_t mhpmcounter9_l;
    asm("csrr %0, mhpmcounter9" : "=r"(mhpmcounter9_l));
    uint32_t mhpmcounter9_h;
    asm("csrr %0, mhpmcounter9h" : "=r"(mhpmcounter9_h));

    mcycle += concat(mcycle_h, mcycle_l);
    minstret += concat(minstret_h, minstret_l);
    mhpmcounter3 += concat(mhpmcounter3_h, mhpmcounter3_l);
    mhpmcounter4 += concat(mhpmcounter4_h, mhpmcounter4_l);
    mhpmcounter5 += concat(mhpmcounter5_h, mhpmcounter5_l);
    mhpmcounter6 += concat(mhpmcounter6_h, mhpmcounter6_l);
    mhpmcounter7 += concat(mhpmcounter7_h, mhpmcounter7_l);
    mhpmcounter8 += concat(mhpmcounter8_h, mhpmcounter8_l);
    mhpmcounter9 += concat(mhpmcounter9_h, mhpmcounter9_l);

    if (profiled_frames >= PROFILE_FRAMES) {
      profiling = false;

      print("Clock Cycle Counter (mcycle): ");
      print_hex64(mcycle);
      print("\n Instruction Counter (minstret): ");
      print_hex64(minstret);
      print("\n Memory Instruction Counter (mhpmcounter3): ");
      print_hex64(mhpmcounter3);
      print("\n I-Cache Miss Counter (mhpmcounter4): ");
      print_hex64(mhpmcounter4);
      print("\n D-Cache Miss Counter (mhpmcounter5): ");
      print_hex64(mhpmcounter5);
      print("\n I-Cache Stall Counter (mhpmcounter6): ");
      print_hex64(mhpmcounter6);
      print("\n D-Cache Stall Counter (mhpmcounter7): ");
      print_hex64(mhpmcounter7);
      print("\n Data Hazard Stall Counter (mhpmcounter8): ");
      print_hex64(mhpmcounter8);
      print("\n ALU Stall Counter (mhpmcounter9): ");
      print_hex64(mhpmcounter9);
    }
  }
}
#endif
