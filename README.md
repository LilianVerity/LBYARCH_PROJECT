# Dot Product Kernel: C vs x86-64 Assembly (Scalar SIMD)

Computes the dot product of two double-precision vectors:

```text
sdot = A[1]*B[1] + A[2]*B[2] + ... + A[n]*B[n]
```

The kernel is implemented twice: once in **C** and once in **x86-64 assembly** using **scalar SIMD registers (`xmm0`, `xmm1`)** and **scalar SIMD floating-point instructions (`movsd`, `mulsd`, `addsd`)**.

## Project Structure

```text
/DotProduct_x64
├── main.c                           # C main program, C kernel (cdot), timing, correctness check
├── asmfunc.asm                      # x86-64 kernel (asmdot)
├── DotProduct_x64.slnx              # Visual Studio solution file
├── DotProduct_x64.vcxproj           # Visual Studio project configuration
└── DotProduct_x64.vcxproj.filters   # Solution Explorer file filters
```

## How to Open, Build, and Run

### Prerequisites
1. **Visual Studio 2022 or 2026** with the **Desktop development with C++** workload installed.
2. **NASM (Netwide Assembler)** placed at `C:\nasm\nasm.exe`.

### Opening the Project in Visual Studio
1. Clone this repository to your local machine:
   ```bash
   git clone https://github.com/LilianVerity/LBYARCH_PROJECT.git
   ```
2. Open the cloned folder and double-click **`DotProduct_x64.slnx`** (or launch Visual Studio > **Open a project or solution** > select **`DotProduct_x64.slnx`**).
3. On the top toolbar next to **Local Windows Debugger**, verify that the platform dropdown is set to **`x64`**.
4. *(If NASM is installed in a different path)* In **Solution Explorer**, right-click **`asmfunc.asm`** > **Properties** > set **Configuration** to **All Configurations** > **Custom Build Tool** > **General**, and update **Command Line** to `<your-nasm-path>\nasm.exe -f win64 asmfunc.asm`.
5. Build and run in **Debug** mode by selecting **`Debug`** + **`x64`** and pressing **`Ctrl + F5`**.
6. Build and run in **Release** mode by switching the dropdown from **`Debug`** to **`Release`** (keeping **`x64`**) and pressing **`Ctrl + F5`**.

## Program Details

- **Input:** `n` (vector length), vectors `A` and `B` of type `double`, initialized with random values in `[0, 1)`.
- **Output:** `sdot` (`double`) from both the C and x86-64 kernels.
- **Vector sizes:** `n = 2^20`, `2^24`, and `2^28`. The largest size was reduced from `2^30` to `2^28` (allowed by the specs) because `2^30` doubles is 8 GB per vector (16 GB for both), which is not practical on our machine (`<RAM>` GB RAM): initialization and the 20 timed runs took too long. At `2^28`, each vector is 2 GB (4 GB total).
- **Runs:** Each kernel is executed **20 times** per vector size to compute the average execution time.
- **Timing:** `QueryPerformanceCounter` times **only the kernel call**, excluding initialization, memory allocation, and printing.
- **Calling convention (Windows x64):** `rcx = n`, `rdx = A`, `r8 = B`, `r9 = &sdot`.

## Correctness Check

The C version serves as the sanity check answer key, and the x86-64 kernel output is verified against the C output (relative tolerance of `1e-9`). Before the large tests, two deterministic tests with known answers are run on both kernels:

| Test | Input | Expected | C | x86-64 |
|------|-------|----------|---|--------|
| 1 | A = {1,2,3,4}, B = {5,6,7,8} | 70.0 | 70.0 (PASSED) | 70.0 (PASSED) |
| 2 | A = all 1.0, B = all 2.0, n = 1000 | 2000.0 | 2000.0 (PASSED) | 2000.0 (PASSED) |

For random values in [0, 1), the expected result is about `n / 4`.

### Screenshot: C Version Output with Correctness Check

TODO: Add screenshot of the highlighted C results in both DEBUG and RELEASE screenshots (Remove this TODO after accomplishing)

<!-- Replace with your screenshot -->
![C output](screenshots/c_output.png)

### Screenshot: x86-64 Version Output with Correctness Check

TODO: Add screenshot of the highlighted x86-64 results in both DEBUG and RELEASE screenshots (Remove this TODO after accomplishing)

<!-- Replace with your screenshot -->
![x86-64 output](screenshots/x86_64_output.png)

## Comparative Execution Time

TODO: Add the results of both DEBUG and RELEASE here from the screenshots (for consistency)

Average of 20 runs per kernel (in milliseconds). Speedup = C time / x86-64 time.

Machine: AMD Ryzen 5 5500U (2.10 GHz), 8 GB RAM (7.34 GB usable), Windows 11 (64-bit), Visual Studio 2026.

### Debug Mode

| n | C avg (ms) | x86-64 avg (ms) | Speedup | Correctness |
|---|-----------|-----------------|---------|-------------|
| 2^20 | 3.593420 | 1.116020 | 3.220x | PASSED |
| 2^24 | 56.103480 | 18.119430 | 3.096x | PASSED |
| 2^28 (reduced from 2^30) | 1212.057045 | 279.627510 | 4.335x | PASSED |

Outputs (Debug):

| n | C output | x86-64 output | Absolute difference |
|---|----------|---------------|---------------------|
| 2^20 | 262059.5904439986 | 262059.5904439986 | 0 |
| 2^24 | 4194028.3721833229 | 4194028.3721833229 | 0 |
| 2^28 | 67102460.7131681293 | 67102460.7131681293 | 0 |

### Release Mode

| n | C avg (ms) | x86-64 avg (ms) | Speedup | Correctness |
|---|-----------|-----------------|---------|-------------|
| 2^20 | | | | |
| 2^24 | | | | |
| 2^28 (reduced from 2^30) | | | | |

## Analysis of Results

**Correctness:** In the Debug build, the x86-64 kernel matched the C kernel for every vector size (PASSED) with an absolute difference of exactly 0, and both deterministic sanity tests passed. The outputs were also close to the expected value of roughly n/4 (for example, 262,059.59 versus 262,144 at n = 2^20), since the average product of two uniform random values in [0, 1) is 0.25. The small gap from n/4 is normal random variation. Both kernels accumulate in the same left-to-right order using the same double-precision operations, so their results agree exactly. *(Update this paragraph if the Release results also match.)*

**Debug Mode:** In Debug mode, the compiler applies no optimization, so the C loop keeps its variables in memory and reloads and stores them on every iteration. The assembly kernel keeps the running sum in `xmm0` and the index in `rax` for the whole loop. At n = 2^20, the C kernel averaged 3.593 ms and the assembly kernel 1.116 ms, a speedup of 3.22x. The speedup stayed similar at 2^24 (3.10x) and grew to 4.34x at 2^28. The assembly kernel was consistently about 3 to 4 times faster than the unoptimized C kernel in Debug.

**Release Mode:** In Release mode, the compiler optimizes the C loop, and the gap `[___]`. At n = 2^20, C averaged `[___]` ms versus `[___]` ms for assembly, a speedup of `[___]`. `[___]`

**Effect of Vector Size:** Time grows roughly in proportion to n. From 2^20 to 2^24 is a 16x increase in elements, and in Debug the time rose by about 15.6x for C (3.59 to 56.10 ms) and 16.2x for assembly (1.12 to 18.12 ms). From 2^24 to 2^28 (another 16x), the time rose by about 21.6x for C (56.10 to 1212.06 ms) and 15.4x for assembly (18.12 to 279.63 ms). At the larger sizes, the two vectors (2 * 8 bytes * n) far exceed the CPU cache, so the kernel streams from main memory and is increasingly limited by memory bandwidth rather than by arithmetic. For Release mode, `[___]`.

**Scalar Loop Limitation:** Both kernels use a single accumulator, so each `addsd` must wait for the previous one to finish (a loop-carried dependency). Neither kernel uses wider SIMD (SSE2 packed or AVX) or unrolling with multiple accumulators, which is why neither approaches the machine's peak floating-point throughput. Possible improvements are unrolling with several accumulators, or using packed instructions such as `mulpd`/`addpd` or AVX `vfmadd231pd`.

**Vector Size Used for the Largest Test:** 2^28 (268,435,456 elements, 2 GB per vector), reduced from 2^30 because 2^30 (8 GB per vector) was not practical on our machine.

**Conclusion:** In Debug mode, the assembly kernel was about 3.1x to 4.3x faster than the C kernel, and both produced identical results at every size. `[Add the Release conclusion here.]` For this memory-bound kernel, a good optimizing compiler produces code that is competitive with hand-written scalar assembly.

## Video Demonstration

<!-- Add 5-10 minute video link here -->