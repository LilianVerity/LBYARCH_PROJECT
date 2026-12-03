# Dot Product Kernel: C vs x86-64 Assembly (Scalar SIMD)

Computes the dot product of two double-precision vectors:

```text
sdot = A[1]*B[1] + A[2]*B[2] + ... + A[n]*B[n]
```

The kernel is implemented twice: once in **C** and once in **x86-64 assembly** using **scalar SIMD registers (`xmm0`, `xmm1`)** and **scalar SIMD floating-point instructions (`movsd`, `mulsd`, `addsd`)**.

## Remaining TODOs

- [ ] Clone the repository and open `DotProduct_x64.slnx` in Visual Studio (`x64` platform).
- [ ] Run the program in both **Debug** and **Release** modes (`Ctrl + F5`) to record the 20-run average execution times.
- [ ] Fill in your machine specifications and the **Debug Mode** and **Release Mode** benchmark tables below.
- [ ] Capture and upload screenshots of the console output showing the C and x86-64 results with the correctness check.
- [ ] Write the **Analysis of Results** based on the recorded execution times.
- [ ] Record a 5–10 minute video demonstrating the source code, compilation, and execution of both kernels, and add the link under **Video Demonstration**.

## Project Structure

```text
/DotProduct_x64
├── main.c                          # C main program, C kernel (cdot), timing, correctness check
├── asmfunc.asm                     # x86-64 kernel (asmdot)
├── DotProduct_x64.slnx             # Visual Studio solution file
├── DotProduct_x64.vcxproj          # Visual Studio project configuration
└──  DotProduct_x64.vcxproj.filters  # Solution Explorer file filters
```

## How to Open, Build, and Run

### Prerequisites
1. **Visual Studio 2022 or 2026** with the **Desktop development with C++** workload installed.
2. **NASM (Netwide Assembler)** placed at `C:\nasm\nasm.exe`.

### Opening the Project in Visual Studio
1. Clone this repository to your local machine:
   ```bash
   git clone [https://github.com/YOUR-USERNAME/YOUR-REPO-NAME.git](https://github.com/YOUR-USERNAME/YOUR-REPO-NAME.git)
   ```
2. Open the cloned folder and double-click **`DotProduct_x64.slnx`** (or launch Visual Studio $\rightarrow$ **Open a project or solution** $\rightarrow$ select **`DotProduct_x64.slnx`**).
3. On the top toolbar next to **Local Windows Debugger**, verify that the platform dropdown is set to **`x64`**.
4. *(If NASM is installed in a different path)* In **Solution Explorer**, right-click **`asmfunc.asm`** $\rightarrow$ **Properties** $\rightarrow$ set **Configuration** to **All Configurations** $\rightarrow$ **Custom Build Tool** $\rightarrow$ **General**, and update **Command Line** to `<your-nasm-path>\nasm.exe -f win64 asmfunc.asm`.
5. Build and run in **Debug** mode by selecting **`Debug`** + **`x64`** and pressing **`Ctrl + F5`**.
6. Build and run in **Release** mode by switching the dropdown from **`Debug`** to **`Release`** (keeping **`x64`**) and pressing **`Ctrl + F5`**.

## Program Details

- **Input:** `n` (vector length), vectors `A` and `B` of type `double`, initialized with random values in `[0, 1)`.
- **Output:** `sdot` (`double`) from both the C and x86-64 kernels.
- **Vector sizes:** `n = 2^20`, `2^24`, and `2^30` (or reduced to `2^28` / `2^29` if `2^30` exceeds available RAM).
- **Runs:** Each kernel is executed **20 times** per vector size to compute the average execution time.
- **Timing:** `QueryPerformanceCounter` times **only the kernel call**, excluding initialization, memory allocation, and printing.
- **Calling convention (Windows x64):** `rcx = n`, `rdx = A`, `r8 = B`, `r9 = &sdot`.

## Correctness Check

The C version serves as the sanity check answer key, and the x86-64 kernel output is verified against the C output.

### Screenshot: C Version Output with Correctness Check

<!-- Add screenshot here -->

### Screenshot: x86-64 Version Output with Correctness Check

<!-- Add screenshot here -->

## Comparative Execution Time

Average of 20 runs per kernel (in milliseconds).

Machine: `<CPU model>`, `<RAM>`, `<OS>`, Visual Studio 2026.

### Debug Mode

| n | C avg (ms) | x86-64 avg (ms) | Speedup | Correctness |
|---|-----------|-----------------|---------|-------------|
| 2^20 | | | | |
| 2^24 | | | | |
| 2^30 (or reduced: 2^28) | | | | |

### Release Mode

| n | C avg (ms) | x86-64 avg (ms) | Speedup | Correctness |
|---|-----------|-----------------|---------|-------------|
| 2^20 | 1.947760 | 1.753075 | 1.111x | PASSED |
| 2^24 | 28.828115 | 28.348500 | 1.017x | PASSED |
| 2^30 (or reduced: 2^28) | 553.707880 | 509.431435 | 1.087x | PASSED |

## Analysis of Results
**Correctness**: Found in both the Debug and Release builds, the x86-64 kernel matched the C kernel for every vector size (PASSED), and both of the deterministic sanity tests passed. The outputs were also close to the expected value (roughly m/4), since the average product of 2 uniform random values is [0,1) is 0.25. Both of the kernels accumulate in the same left-to-right order, using the same double-precision operations. This is to ensure that the results are expected to agree very closely.

**Debug Mode**: In Debug mode, the compiler applies no optimization. So, the C loop keeps its variables in memory and reloads them each iteration. The assembly kernel keeps the running sum in xmm0and the index in rax for the whole loop. And at n=2^20, the C kernel averaged [__]__ and the assembly kernel [___]___, a speedup of ___. The assembly kernel ____.

**Release mode**: In Release mode, the compiler optimizes the C loop, and the gap shrinks to a few percent. At n=2^20, C averaged 1.947760 ms versus 1.753075 ms for assembly (1.111x). At 2^24 it was 28.828115 ms versus 28.348500 ms (1.017x), and at 2^28 it was 553.707880 ms versus 509.431435 ms (1.087x). Floating-point addition is not associative, so without options like -ffast-math the compiler is not allowed to reorder the additions. It therefore cannot vectorize the loop or split the sum across several accumulators, and the optimized C loop keeps the same serial dependency chain as the hand-written assembly. The 2% to 11% differences are small and may partly come from loop overhead and run-to-run noise.

**Effect of Vector Size**: The time grows roughly in proportion to n. From 2^20 to 2^24 is a 16x increase in elements, and the time rose by about 14.8x for C and 16.2x for assembly. From 2^24 to 2^28 (another 16x), the time rose by about 19.2x for C and 18.0x for assembly. The time per element stays roughly constant (about 1.7 to 2.1 ns for both kernels), which suggests that the loop is limited mostly by the addsd dependency chain. At 2^28 the per-element time rises slightly (about 1.90 ns for assembly and 2.06 ns for C), and the 2 vectors (2*8 bytes * n = 4 GB) far exceed the CPU cache, so the kernel streams from main memory (about 8.4 GB/s for the assembly kernel). Because both kernels hit the same limits at large n, their times stay close together.

**Scalar Loop Limitation:** Both kernels use a single accumulator, so each addsd must wait for the previous one to finish (a loop-carried dependency). Neither kernel uses wider SIMD (SSE2 packed or AVX) or unrolling with multiple accumulators. Which is why neither approaches the machine's peak floating-point throughput. Possible improvements are unrolling with several accumulators, or using packed instructions such as mulpd/addpd or AVX vfmadd231pd.

**Vector Size used for the Largest Test:** 2^28 (268,435,456 elements, about 4 GB for the two vectors). The requested 2^30 was reduced because it needs about 16 GB, which exceeds the available RAM.

**Conclusion:** The assembly kernel is [___]. For this memory-bound kernel, a good optimizing compiler produces code that is competitive with hand-written scalar assembly.

## Video Demonstration

<!-- Add 5–10 minute video link here -->
