// prefetchi_test.c
// build: clang -march=graniterapids -m64 -no-pie -fno-plt -mprefetchi prefetch_test.c utils.c -o prefetch_test
// check: objdump -dr -Mintel prefetch_test
#define _GNU_SOURCE
#include <stdio.h>
#include <x86intrin.h>
#include <immintrin.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include "utils.h"



static inline void spin_loop_10000_cycles(void) {
    // Spin loop for approximately 1000 cycles using a tight loop
    // Each iteration takes approximately 1 cycle on modern CPUs
    asm volatile(
        "mov $10000, %%eax\n\t"
        "1:\n\t"
        "dec %%eax\n\t"
        "jnz 1b\n\t"
        :
        :
        : "eax", "memory"
    );
}

static inline void nop_delay_256(void) {
    // Insert exactly 256 NOPs for prefetch delay
    asm volatile(
        ".rept 1024\n\t"
        "nop\n\t"
        ".endr"
        ::: "memory"
    );
}

// Dummy functions with actual instructions (no complex control flow)
__attribute__((section(".text.dummy4"), aligned(4096)))
int dummy_4_instructions(int x) {
    x += 42;      // add
    x ^= 0x5A;    // xor
    x *= 3;       // mul
    return x;     // ret
}

__attribute__((section(".text.dummy8"), aligned(4096)))
int dummy_8_instructions(int x) {
    x += 42;      // 1
    x ^= 0x5A;    // 2
    x *= 3;       // 3
    x -= 17;      // 4
    x |= 0x0F;    // 5
    x <<= 2;      // 6
    x &= 0xFF;    // 7
    return x;     // 8
}

__attribute__((section(".text.dummy16"), aligned(4096)))
int dummy_16_instructions(int x) {
    x += 42;      // 1
    x ^= 0x5A;    // 2
    x *= 3;       // 3
    x -= 17;      // 4
    x |= 0x0F;    // 5
    x <<= 2;      // 6
    x &= 0xFF;    // 7
    x += 100;     // 8
    x ^= 0xAA;    // 9
    x *= 5;       // 10
    x -= 33;      // 11
    x |= 0xF0;    // 12
    x >>= 1;      // 13
    x &= 0x7F;    // 14
    x += 7;       // 15
    return x;     // 16
}

__attribute__((section(".text.dummy32"), aligned(4096)))
int dummy_32_instructions(int x) {
    x += 42; x ^= 0x5A; x *= 3; x -= 17;           // 1-4
    x |= 0x0F; x <<= 2; x &= 0xFF; x += 100;       // 5-8
    x ^= 0xAA; x *= 5; x -= 33; x |= 0xF0;         // 9-12
    x >>= 1; x &= 0x7F; x += 7; x ^= 0x33;         // 13-16
    x *= 2; x -= 11; x |= 0x08; x <<= 1;           // 17-20
    x &= 0x1FF; x += 55; x ^= 0x99; x *= 7;        // 21-24
    x -= 22; x |= 0x04; x >>= 2; x &= 0x3F;        // 25-28
    x += 13; x ^= 0x77; x *= 4; return x;          // 29-32
}

__attribute__((section(".text.dummy64"), aligned(4096)))
int dummy_64_instructions(int x) {
    // Block 1 (1-16)
    x += 42; x ^= 0x5A; x *= 3; x -= 17;
    x |= 0x0F; x <<= 2; x &= 0xFF; x += 100;
    x ^= 0xAA; x *= 5; x -= 33; x |= 0xF0;
    x >>= 1; x &= 0x7F; x += 7; x ^= 0x33;

    // Block 2 (17-32)
    x *= 2; x -= 11; x |= 0x08; x <<= 1;
    x &= 0x1FF; x += 55; x ^= 0x99; x *= 7;
    x -= 22; x |= 0x04; x >>= 2; x &= 0x3F;
    x += 13; x ^= 0x77; x *= 4; x -= 44;

    // Block 3 (33-48)
    x |= 0x02; x <<= 3; x &= 0x7FF; x += 88;
    x ^= 0xBB; x *= 6; x -= 66; x |= 0x01;
    x >>= 3; x &= 0x1F; x += 25; x ^= 0xCC;
    x *= 8; x -= 99; x |= 0x80; x <<= 1;

    // Block 4 (49-64)
    x &= 0x3FF; x += 77; x ^= 0xDD; x *= 9;
    x -= 111; x |= 0x40; x >>= 4; x &= 0x0F;
    x += 39; x ^= 0xEE; x *= 11; x -= 123;
    x |= 0x20; x <<= 2; x &= 0xFF; return x;
}

__attribute__((section(".text.dummy128"), aligned(4096)))
int dummy_128_instructions(int x) {
    // Blocks 1-4 (1-64) - same as dummy_64_instructions
    x += 42; x ^= 0x5A; x *= 3; x -= 17;
    x |= 0x0F; x <<= 2; x &= 0xFF; x += 100;
    x ^= 0xAA; x *= 5; x -= 33; x |= 0xF0;
    x >>= 1; x &= 0x7F; x += 7; x ^= 0x33;
    x *= 2; x -= 11; x |= 0x08; x <<= 1;
    x &= 0x1FF; x += 55; x ^= 0x99; x *= 7;
    x -= 22; x |= 0x04; x >>= 2; x &= 0x3F;
    x += 13; x ^= 0x77; x *= 4; x -= 44;
    x |= 0x02; x <<= 3; x &= 0x7FF; x += 88;
    x ^= 0xBB; x *= 6; x -= 66; x |= 0x01;
    x >>= 3; x &= 0x1F; x += 25; x ^= 0xCC;
    x *= 8; x -= 99; x |= 0x80; x <<= 1;
    x &= 0x3FF; x += 77; x ^= 0xDD; x *= 9;
    x -= 111; x |= 0x40; x >>= 4; x &= 0x0F;
    x += 39; x ^= 0xEE; x *= 11; x -= 123;
    x |= 0x20; x <<= 2; x &= 0xFF; x += 200;

    // Blocks 5-8 (65-128)
    x ^= 0x11; x *= 12; x -= 200; x |= 0x10;
    x <<= 1; x &= 0x7FF; x += 150; x ^= 0x22;
    x *= 13; x -= 175; x |= 0x08; x >>= 1;
    x &= 0x3FF; x += 125; x ^= 0x44; x *= 14;
    x -= 225; x |= 0x04; x <<= 2; x &= 0x1FF;
    x += 175; x ^= 0x88; x *= 15; x -= 250;
    x |= 0x02; x >>= 2; x &= 0xFF; x += 225;
    x ^= 0x55; x *= 16; x -= 300; x |= 0x01;
    x <<= 3; x &= 0x7FF; x += 275; x ^= 0x66;
    x *= 17; x -= 350; x |= 0x80; x >>= 3;
    x &= 0x3FF; x += 325; x ^= 0x99; x *= 18;
    x -= 400; x |= 0x40; x <<= 1; x &= 0x1FF;
    x += 375; x ^= 0xAA; x *= 19; x -= 450;
    x |= 0x20; x >>= 1; x &= 0xFF; x += 425;
    x ^= 0xBB; x *= 20; x -= 500; x |= 0x10;
    x <<= 2; x &= 0x7FF; x += 475; return x;
}

__attribute__((section(".text.dummy256"), aligned(4096)))
int dummy_256_instructions(int x) {
    // First 128 instructions (same as dummy_128_instructions)
    x += 42; x ^= 0x5A; x *= 3; x -= 17;
    x |= 0x0F; x <<= 2; x &= 0xFF; x += 100;
    x ^= 0xAA; x *= 5; x -= 33; x |= 0xF0;
    x >>= 1; x &= 0x7F; x += 7; x ^= 0x33;
    x *= 2; x -= 11; x |= 0x08; x <<= 1;
    x &= 0x1FF; x += 55; x ^= 0x99; x *= 7;
    x -= 22; x |= 0x04; x >>= 2; x &= 0x3F;
    x += 13; x ^= 0x77; x *= 4; x -= 44;
    x |= 0x02; x <<= 3; x &= 0x7FF; x += 88;
    x ^= 0xBB; x *= 6; x -= 66; x |= 0x01;
    x >>= 3; x &= 0x1F; x += 25; x ^= 0xCC;
    x *= 8; x -= 99; x |= 0x80; x <<= 1;
    x &= 0x3FF; x += 77; x ^= 0xDD; x *= 9;
    x -= 111; x |= 0x40; x >>= 4; x &= 0x0F;
    x += 39; x ^= 0xEE; x *= 11; x -= 123;
    x |= 0x20; x <<= 2; x &= 0xFF; x += 200;
    x ^= 0x11; x *= 12; x -= 200; x |= 0x10;
    x <<= 1; x &= 0x7FF; x += 150; x ^= 0x22;
    x *= 13; x -= 175; x |= 0x08; x >>= 1;
    x &= 0x3FF; x += 125; x ^= 0x44; x *= 14;
    x -= 225; x |= 0x04; x <<= 2; x &= 0x1FF;
    x += 175; x ^= 0x88; x *= 15; x -= 250;
    x |= 0x02; x >>= 2; x &= 0xFF; x += 225;
    x ^= 0x55; x *= 16; x -= 300; x |= 0x01;
    x <<= 3; x &= 0x7FF; x += 275; x ^= 0x66;
    x *= 17; x -= 350; x |= 0x80; x >>= 3;
    x &= 0x3FF; x += 325; x ^= 0x99; x *= 18;
    x -= 400; x |= 0x40; x <<= 1; x &= 0x1FF;
    x += 375; x ^= 0xAA; x *= 19; x -= 450;
    x |= 0x20; x >>= 1; x &= 0xFF; x += 425;
    x ^= 0xBB; x *= 20; x -= 500; x |= 0x10;
    x <<= 2; x &= 0x7FF; x += 475; x ^= 0xCC;

    // Second 128 instructions (129-256)
    x *= 21; x -= 550; x |= 0x08; x >>= 2;
    x &= 0x3FF; x += 525; x ^= 0xDD; x *= 22;
    x -= 600; x |= 0x04; x <<= 3; x &= 0x1FF;
    x += 575; x ^= 0xEE; x *= 23; x -= 650;
    x |= 0x02; x >>= 3; x &= 0xFF; x += 625;
    x ^= 0x77; x *= 24; x -= 700; x |= 0x01;
    x <<= 1; x &= 0x7FF; x += 675; x ^= 0x88;
    x *= 25; x -= 750; x |= 0x80; x >>= 1;
    x &= 0x3FF; x += 725; x ^= 0x99; x *= 26;
    x -= 800; x |= 0x40; x <<= 2; x &= 0x1FF;
    x += 775; x ^= 0x11; x *= 27; x -= 850;
    x |= 0x20; x >>= 2; x &= 0xFF; x += 825;
    x ^= 0x22; x *= 28; x -= 900; x |= 0x10;
    x <<= 3; x &= 0x7FF; x += 875; x ^= 0x33;
    x *= 29; x -= 950; x |= 0x08; x >>= 3;
    x &= 0x3FF; x += 925; x ^= 0x44; x *= 30;
    x -= 1000; x |= 0x04; x <<= 1; x &= 0x1FF;
    x += 975; x ^= 0x55; x *= 31; x -= 1050;
    x |= 0x02; x >>= 1; x &= 0xFF; x += 1025;
    x ^= 0x66; x *= 32; x -= 1100; x |= 0x01;
    x <<= 2; x &= 0x7FF; x += 1075; x ^= 0x77;
    x *= 33; x -= 1150; x |= 0x80; x >>= 2;
    x &= 0x3FF; x += 1125; x ^= 0x88; x *= 34;
    x -= 1200; x |= 0x40; x <<= 3; x &= 0x1FF;
    x += 1175; x ^= 0x99; x *= 35; x -= 1250;
    x |= 0x20; x >>= 3; x &= 0xFF; x += 1225;
    x ^= 0xAA; x *= 36; x -= 1300; x |= 0x10;
    x <<= 1; x &= 0x7FF; x += 1275; x ^= 0xBB;
    x *= 37; x -= 1350; x |= 0x08; x >>= 1;
    x &= 0x3FF; x += 1325; x ^= 0xCC; x *= 38;
    x -= 1400; x |= 0x04; x <<= 2; x &= 0x1FF;
    x += 1375; x ^= 0xDD; x *= 39; return x;
}

// Macro to generate test functions with unique sections and alignment
#define GENERATE_TEST_FUNC(n) \
    __attribute__((section(".text.test" #n), aligned(4096))) \
    int test##n(int a) { \
        return a + n + (a * n) % 7; \
    }

// Generate 64 test functions
GENERATE_TEST_FUNC(0)   GENERATE_TEST_FUNC(1)   GENERATE_TEST_FUNC(2)   GENERATE_TEST_FUNC(3)
GENERATE_TEST_FUNC(4)   GENERATE_TEST_FUNC(5)   GENERATE_TEST_FUNC(6)   GENERATE_TEST_FUNC(7)
GENERATE_TEST_FUNC(8)   GENERATE_TEST_FUNC(9)   GENERATE_TEST_FUNC(10)  GENERATE_TEST_FUNC(11)
GENERATE_TEST_FUNC(12)  GENERATE_TEST_FUNC(13)  GENERATE_TEST_FUNC(14)  GENERATE_TEST_FUNC(15)
GENERATE_TEST_FUNC(16)  GENERATE_TEST_FUNC(17)  GENERATE_TEST_FUNC(18)  GENERATE_TEST_FUNC(19)
GENERATE_TEST_FUNC(20)  GENERATE_TEST_FUNC(21)  GENERATE_TEST_FUNC(22)  GENERATE_TEST_FUNC(23)
GENERATE_TEST_FUNC(24)  GENERATE_TEST_FUNC(25)  GENERATE_TEST_FUNC(26)  GENERATE_TEST_FUNC(27)
GENERATE_TEST_FUNC(28)  GENERATE_TEST_FUNC(29)  GENERATE_TEST_FUNC(30)  GENERATE_TEST_FUNC(31)
GENERATE_TEST_FUNC(32)  GENERATE_TEST_FUNC(33)  GENERATE_TEST_FUNC(34)  GENERATE_TEST_FUNC(35)
GENERATE_TEST_FUNC(36)  GENERATE_TEST_FUNC(37)  GENERATE_TEST_FUNC(38)  GENERATE_TEST_FUNC(39)
GENERATE_TEST_FUNC(40)  GENERATE_TEST_FUNC(41)  GENERATE_TEST_FUNC(42)  GENERATE_TEST_FUNC(43)
GENERATE_TEST_FUNC(44)  GENERATE_TEST_FUNC(45)  GENERATE_TEST_FUNC(46)  GENERATE_TEST_FUNC(47)
GENERATE_TEST_FUNC(48)  GENERATE_TEST_FUNC(49)  GENERATE_TEST_FUNC(50)  GENERATE_TEST_FUNC(51)
GENERATE_TEST_FUNC(52)  GENERATE_TEST_FUNC(53)  GENERATE_TEST_FUNC(54)  GENERATE_TEST_FUNC(55)
GENERATE_TEST_FUNC(56)  GENERATE_TEST_FUNC(57)  GENERATE_TEST_FUNC(58)  GENERATE_TEST_FUNC(59)
GENERATE_TEST_FUNC(60)  GENERATE_TEST_FUNC(61)  GENERATE_TEST_FUNC(62)  GENERATE_TEST_FUNC(63)

// Keep the original functions for backward compatibility
__attribute__((section(".text.bar"), aligned(4096)))
int bar(int a) {
  return a + 1;
}

__attribute__((section(".text.foo"), aligned(4096)))
int foo(int a) {
  return a + 1;
}

__attribute__((section(".text.baz"), aligned(4096)))
int baz(int a) {
  return a + 1;
}

// Complex control flow function for realistic instruction cache behavior
__attribute__((section(".text.complex"), aligned(4096)))
int complex_function(int input) {
    int result = input;

    // Multiple nested branches
    if (result > 100) {
        for (int i = 0; i < 10; i++) {
            if (i % 2 == 0) {
                result += i * 3;
                if (result > 200) {
                    result -= 50;
                    switch (result % 4) {
                        case 0: result *= 2; break;
                        case 1: result += 7; break;
                        case 2: result -= 3; break;
                        default: result /= 2; break;
                    }
                }
            } else {
                result *= 2;
                if (result < 500) {
                    result += 25;
                } else {
                    result -= 75;
                }
            }
        }
    } else if (result > 50) {
        // Another branch with different control flow
        int temp = result;
        while (temp > 0) {
            temp -= 7;
            result += temp % 3;
            if (temp % 5 == 0) {
                result ^= 0x55;
            }
        }

        // Nested loops with conditions
        for (int j = 0; j < 5; j++) {
            for (int k = 0; k < 3; k++) {
                if ((j + k) % 2) {
                    result += j * k;
                } else {
                    result -= j + k;
                }
            }
        }
    } else {
        // Third major branch
        result *= 3;
        if (result & 1) {
            result <<= 2;
            result += 0xAA;
        } else {
            result >>= 1;
            result ^= 0x33;
        }

        // Function calls within branches
        result += bar(result % 10);
        result += foo(result % 20);
    }

    // Final complex computation
    if (result % 2) {
        result = (result * 17) % 1000;
    } else {
        result = (result * 23) % 1000;
    }

    return result;
}

// Pipeline flushing function with frequent mispredicted branches
__attribute__((section(".text.frontend_stress"), aligned(4096)))
int frontend_stress_function(int seed) {
    volatile int result = seed;

    // Multiple layers of unpredictable branches to cause frequent pipeline flushes
    for (int outer = 0; outer < 12; outer++) {
        // Hash the result to create unpredictable branch patterns
        result = (result * 1103515245 + 12345) ^ (result >> 16);

        // First level: Highly unpredictable branch based on hash
        if ((result * 0x9E3779B9) & 0x80000000) {
            result += 0x12345;

            // Nested branch 1
            if ((result ^ 0xAAAAAAAA) & 0x40000000) {
                result *= 3;

                // Deep nested branch 1.1
                if ((result + 0x55555555) & 0x20000000) {
                    result ^= 0xCCCCCCCC;

                    // Very deep branch 1.1.1
                    if ((result * 17) & 0x10000000) {
                        result += 777;
                    } else {
                        result -= 333;
                    }
                } else {
                    result <<= 1;

                    // Very deep branch 1.1.2
                    if ((result ^ 0x33333333) & 0x08000000) {
                        result |= 0x0F0F0F0F;
                    } else {
                        result &= 0xF0F0F0F0;
                    }
                }
            } else {
                result -= 0x98765;

                // Deep nested branch 1.2
                if ((result * 0x41C64E6D) & 0x04000000) {
                    result ^= 0x12345678;

                    // Very deep branch 1.2.1
                    if ((result + outer) & 0x02000000) {
                        result *= 7;
                    } else {
                        result /= 3;
                    }
                } else {
                    result >>= 2;

                    // Very deep branch 1.2.2
                    if ((result - 0x11111111) & 0x01000000) {
                        result += outer * 13;
                    } else {
                        result -= outer * 7;
                    }
                }
            }
        } else {
            result ^= 0x87654321;

            // Nested branch 2
            if ((result * 0x6C078965) & 0x40000000) {
                result += 0xABCDEF;

                // Deep nested branch 2.1
                if ((result ^ outer) & 0x20000000) {
                    result *= 5;

                    // Very deep branch 2.1.1
                    if ((result + 0x99999999) & 0x10000000) {
                        result ^= 0x55AA55AA;
                    } else {
                        result |= 0xAA55AA55;
                    }
                } else {
                    result <<= 3;

                    // Very deep branch 2.1.2
                    if ((result * 23) & 0x08000000) {
                        result &= 0x0F0F0F0F;
                    } else {
                        result ^= 0xF0F0F0F0;
                    }
                }
            } else {
                result -= 0xFEDCBA;

                // Deep nested branch 2.2
                if ((result + 0x77777777) & 0x04000000) {
                    result ^= 0x87654321;

                    // Very deep branch 2.2.1
                    if ((result * outer) & 0x02000000) {
                        result += 555;
                    } else {
                        result -= 111;
                    }
                } else {
                    result >>= 1;

                    // Very deep branch 2.2.2
                    if ((result ^ 0x44444444) & 0x01000000) {
                        result *= 11;
                    } else {
                        result /= 7;
                    }
                }
            }
        }

        // Additional unpredictable branches based on computed value
        if ((result & 0x1) != ((result >> 1) & 0x1)) {
            if ((result & 0x2) != ((result >> 2) & 0x2)) {
                if ((result & 0x4) != ((result >> 3) & 0x4)) {
                    result ^= 0x13579BDF;
                } else {
                    result += 0x2468ACE0;
                }
            } else {
                if ((result & 0x8) != ((result >> 4) & 0x8)) {
                    result *= 19;
                } else {
                    result += outer * 29;
                }
            }
        } else {
            if ((result & 0x10) != ((result >> 5) & 0x10)) {
                if ((result & 0x20) != ((result >> 6) & 0x20)) {
                    result -= 0x369CF258;
                } else {
                    result ^= 0xC963A507;
                }
            } else {
                if ((result & 0x40) != ((result >> 7) & 0x40)) {
                    result /= 13;
                } else {
                    result *= 31;
                }
            }
        }

        // Final set of unpredictable branches
        if (((result * 0x9E3779B9) ^ (result * 0x85EBCA6B)) & 0x80000000) {
            if (((result + outer) * 41) & 0x40000000) {
                result ^= 0xDEADBEEF;
            } else {
                result += 0xCAFEBABE;
            }
        } else {
            if (((result - outer) * 43) & 0x20000000) {
                result *= 37;
            } else {
                result /= 17;
            }
        }
    }

    return result & 0x7FFFFFFF;  // Ensure positive result
}

// Array of function pointers for all 64 test functions
int (*test_functions[64])(int) = {
    test0,  test1,  test2,  test3,  test4,  test5,  test6,  test7,
    test8,  test9,  test10, test11, test12, test13, test14, test15,
    test16, test17, test18, test19, test20, test21, test22, test23,
    test24, test25, test26, test27, test28, test29, test30, test31,
    test32, test33, test34, test35, test36, test37, test38, test39,
    test40, test41, test42, test43, test44, test45, test46, test47,
    test48, test49, test50, test51, test52, test53, test54, test55,
    test56, test57, test58, test59, test60, test61, test62, test63
};

static inline void prefetch_by_id(int id) {
    if (id >= 0 && id < 64) {
        __builtin_ia32_prefetchi(test_functions[id], 3);
    }
}

// void t0(void);
// void t1(void);
// void t2(void);

// static void prefetch_t0(void){ __builtin_ia32_prefetchi(t0, 3); }
// static void prefetch_t1(void){ __builtin_ia32_prefetchi(t1, 3); }
// static void prefetch_t2(void){ __builtin_ia32_prefetchi(t2, 3); }

// int (* const kAllTasks[])(int) = { bar, bar+1, bar+2 };

// void run_prefetch() {
//   for (int i = 0; i < 50; ++i) {
//     __builtin_ia32_prefetchi(kAllTasks[i%3], 3);
//   }
// }

int main() {
  // System setup: pin to CPU 10, disable kernel preemption, lock memory
  pin_to_cpu(10);
  elevate_realtime(80);
  lock_and_prefault(8ull * 1024 * 1024);


  // Prefetch multiple test functions using PREFETCHI instruction
  _mm_prefetch(test0, _MM_HINT_T1);
  _mm_prefetch(test1, _MM_HINT_T1);
  _mm_prefetch(test2, _MM_HINT_T1);
  _mm_prefetch(test3, _MM_HINT_T1);
  _mm_prefetch(test4, _MM_HINT_T1);
  _mm_prefetch(test5, _MM_HINT_T1);
  _mm_prefetch(test6, _MM_HINT_T1);
  _mm_prefetch(test7, _MM_HINT_T1);
  _mm_prefetch(test8, _MM_HINT_T1);
  _mm_prefetch(test9, _MM_HINT_T1);
  _mm_prefetch(test10, _MM_HINT_T1);
  _mm_prefetch(test11, _MM_HINT_T1);
  _mm_prefetch(test12, _MM_HINT_T1);
  _mm_prefetch(test13, _MM_HINT_T1);
  _mm_prefetch(test14, _MM_HINT_T1);
  _mm_prefetch(test15, _MM_HINT_T1);
  _mm_prefetch(test16, _MM_HINT_T1);
//   for (int i = 0; i < 16; i++) {
//     test_functions[i](i + 1);
//   }

  // Execute some complex function to create instruction cache pressure
  dummy_256_instructions(1);
  complex_function(1);
//   frontend_stress_function(1);
//   frontend_stress_function(2);
//   frontend_stress_function(3);

  // 256 NOPs to allow prefetch to complete before monitoring starts
//   nop_delay_256();
//   spin_loop_10000_cycles();
//   usleep(100);

  asm volatile("cpuid" ::: "rax","rbx","rcx","rdx","memory");
  // Setup perf monitoring (but don't enable yet)
  pid_t main_tid = gettid();
  PerfGroup pg = perf_group_open(main_tid, 10);
  if (pg.leader >= 0) {
    perf_group_enable_all(&pg);  // Enable all counters including independent OCR events
  }

  // TSC timing measurement for bar(1) - should cause TLB miss without prefetch
  unsigned lo_start, hi_start, lo_end, hi_end;
  asm volatile("cpuid" ::: "rax","rbx","rcx","rdx","memory");
  asm volatile("rdtsc" : "=a"(lo_start), "=d"(hi_start) :: "memory");

  for (int i = 0; i < 16; i++) {
    test_functions[i](i + 1);
  }

  asm volatile("rdtscp" : "=a"(lo_end), "=d"(hi_end) :: "rcx","memory");
  asm volatile("cpuid" ::: "rax","rbx","rcx","rdx","memory");
  uint64_t tsc_start = ((uint64_t)hi_start << 32) | lo_start;
  uint64_t tsc_end = ((uint64_t)hi_end << 32) | lo_end;
  uint64_t bar_cycles = tsc_end - tsc_start;

  // =================ROI end====================

  uint64_t l1i_miss_val = 0, itlb_miss_val = 0, l2_lines_in_val = 0, l2_miss_val = 0, insn_val = 0;
  perf_group_read(&pg, &l1i_miss_val, &itlb_miss_val, &l2_lines_in_val, &l2_miss_val, &insn_val);


  // Report results
  if (pg.l1i_miss >= 0) {
    double mpki = (insn_val ? (double)l1i_miss_val * 1000.0 / (double)insn_val : 0.0);
    double miss_rate = (insn_val > 0) ? (double)l1i_miss_val / (double)insn_val : 0.0;
    printf("L1I-load-misses: %llu  (MPKI=%.3f, Miss-Rate=%.4f%%)\n",
           (unsigned long long)l1i_miss_val, mpki, miss_rate * 100.0);
  } else {
    printf("L1I-load-misses: N/A\n");
  }

  if (pg.itlb_miss >= 0) {
    double mpki = (insn_val ? (double)itlb_miss_val * 1000.0 / (double)insn_val : 0.0);
    double miss_rate = (insn_val > 0) ? (double)itlb_miss_val / (double)insn_val : 0.0;
    printf("iTLB-load-misses: %llu  (MPKI=%.3f, Miss-Rate=%.4f%%)\n",
           (unsigned long long)itlb_miss_val, mpki, miss_rate * 100.0);
  } else {
    printf("iTLB-load-misses: N/A\n");
  }

  if (pg.l2_lines_in >= 0) {
    printf("L2-lines-in.all: %llu\n",
           (unsigned long long)l2_lines_in_val);
  } else {
    printf("L2-lines-in.all: N/A\n");
  }

  // L2 instruction misses are always calculated from OCR counters (if available)
  if (pg.ocr_ifetch_l3_hit >= 0 || pg.ocr_ifetch_local_dram >= 0) {
    double mpki = (insn_val ? (double)l2_miss_val * 1000.0 / (double)insn_val : 0.0);
    double miss_rate = (insn_val > 0) ? (double)l2_miss_val / (double)insn_val : 0.0;
    printf("L2-imisses: %llu  (MPKI=%.3f, Miss-Rate=%.4f%%)\n",
           (unsigned long long)l2_miss_val, mpki, miss_rate * 100.0);
  } else {
    printf("L2-imisses: N/A\n");
  }

  if (pg.leader >= 0) {
    printf("Instructions: %llu\n", (unsigned long long)insn_val);
    if (insn_val == 0) {
      printf("WARNING: Instruction count is zero - measurement may not be working\n");
    }
  }

  // Report timing
  printf("test functions execution time: %llu cycles\n", (unsigned long long)bar_cycles);

  // Cleanup
  perf_group_close(&pg);

  return 0;
}


    // static void* next_target = NULL;
//works
  // __builtin_ia32_prefetchi (p, 3);   //don't work
  // next_target = (void*)bar;
  // __builtin_ia32_prefetchi (next_target, 3);   //don't work