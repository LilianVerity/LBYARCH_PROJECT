# Dot Product Kernel: C vs x86-64 Assembly (Scalar SIMD)

Computes the dot product of two double-precision vectors:

```text
sdot = A[1]*B[1] + A[2]*B[2] + ... + A[n]*B[n]
```

The kernel is implemented twice: once in **C** and once in **x86-64 assembly** using **scalar SIMD registers (`xmm0`, `xmm1`)** and **scalar SIMD floating-point instructions (`movsd`, `mulsd`, `addsd`)**.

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
   git clone [https://github.com/LilianVerity/LBYARCH_PROJECT.git](https://github.com/LilianVerity/LBYARCH_PROJECT.git)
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

The deterministic sanity tests (top of each run) both passed:

![Sanity tests](screenshots/release_c_results.png)

### Screenshot: C Version Output with Correctness Check

**Debug**

![C Debug output](screenshots/debug_c_results.png)

**Release**

![C Release output](screenshots/release_c_results.png)

### Screenshot: x86-64 Version Output with Correctness Check

**Debug**

![x86-64 Debug output](screenshots/debug_c_x86-64_results.png)

**Release**

![x86-64 Release output](screenshots/release_x86-64_results.png)

## Comparative Execution Time

TODO: Using the screenshots, add in here the results of both DEBUG and RELEASE

Average of 20 runs per kernel (in milliseconds).

Machine: AMD Ryzen 5 5500U (2.10 GHz), 8 GB RAM (7.34 GB usable), Windows 11 (64-bit), Visual Studio 2026.

### Debug Mode

| n | C avg (ms) | x86-64 avg (ms) | Speedup | Correctness |
|---|-----------|-----------------|---------|-------------|
| 2^20 | 3.593420 | 1.116020 | 3.220x | PASSED |
| 2^24 | 56.103480 | 18.119430 | 3.096x | PASSED |
| 2^30 (or reduced: 2^28) | 1212.057045 | 279.627510 | 4.335x | PASSED |

### Release Mode

| n | C avg (ms) | x86-64 avg (ms) | Speedup | Correctness |
|---|-----------|-----------------|---------|-------------|
| 2^20 | 1.125140 | 1.109795 | 1.014x | PASSED |
| 2^24 | 17.015500 | 16.864695 | 1.009x | PASSED |
| 2^30 (or reduced: 2^28) | 811.902775 | 277.838580 | 2.922x | PASSED |

## Analysis of Results

**Correctness:** Found in both the Debug and Release builds, the x86-64 kernel matched the C kernel for every vector size (PASSED), and both of the deterministic sanity tests passed. The outputs were also close to the expected value (roughly n/4), since the average product of 2 uniform random values in [0,1) is 0.25. Both of the kernels accumulate in the same left-to-right order, using the same double-precision operations. This is to ensure that the results are expected to agree very closely.

**Debug Mode:** In Debug mode, the compiler applies no optimization. So, the C loop keeps its variables in memory and reloads them each iteration. The assembly kernel keeps the running sum in xmm0 and the index in rax for the whole loop. And at n=2^20, the C kernel averaged 3.593420 ms and the assembly kernel 1.116020 ms, a speedup of 3.220x. At 2^24 it was 56.103480 ms versus 18.119430 ms (3.096x), and at 2^28 it was 1212.057045 ms versus 279.627510 ms (4.335x). The assembly kernel was therefore about 3 to 4 times faster than the unoptimized C code. In per-element terms, the assembly kernel takes roughly 1.0 to 1.1 ns per element, while the Debug C kernel takes roughly 3.3 to 3.4 ns at the two smaller sizes, because of the extra loads and stores in its loop.

**Release mode:** In Release mode, the compiler optimizes the C loop, and the gap almost disappears. At n=2^20, C averaged 1.125140 ms versus 1.109795 ms for assembly (1.014x), and at 2^24 it was 17.015500 ms versus 16.864695 ms (1.009x). The two kernels are within about 1% of each other. Floating-point addition is not associative, so under the default floating-point settings the compiler is not allowed to reorder the additions. It therefore cannot vectorize the loop or split the sum across several accumulators, and the optimized C loop keeps the same serial dependency chain as the hand-written assembly. The assembly kernel is also nearly unchanged between builds (1.116020 ms in Debug versus 1.109795 ms in Release at 2^20), since the compiler setting only affects the C code. In other words, the Debug speedup mostly measures how slow unoptimized C is, rather than how fast the assembly is.

The 2.922x Release speedup at 2^28 (811.902775 ms for C versus 277.838580 ms for assembly) should be read with caution. The C kernel's time per element jumps from about 1.0 ns at 2^24 to about 3.0 ns at 2^28, while the assembly stays at about 1.0 ns. Since the two kernels are equal at the smaller sizes, this does not look like a difference in code quality. A likely cause is the machine's limited memory: the two vectors take about 4 GB on a machine with 7.34 GB usable RAM. The program times the C kernel first (right after initialization) and the assembly kernel second, so the C kernel may have absorbed a one-time cost such as paging or memory compression in its first run, which then gets averaged into its 20 runs. The Debug C time also rises at this size (about 4.5 ns per element versus 3.3 to 3.4 ns before), which is consistent with this. This was not tested separately (for example, by swapping the kernel order or discarding a warm-up run), so it remains a likely explanation rather than a confirmed one.

**Effect of Vector Size:** The time grows roughly in proportion to n. From 2^20 to 2^24 is a 16x increase in elements, and the time rose by about 15.6x (C) and 16.2x (assembly) in Debug, and by about 15.1x (C) and 15.2x (assembly) in Release. From 2^24 to 2^28 (another 16x), the assembly kernel's time rose by about 15.4x in Debug and 16.5x in Release, which is again almost linear. The C kernel rose by about 21.6x in Debug and 47.7x in Release, which is the unusual jump discussed above. The time per element of the assembly kernel stays at about 1.0 to 1.1 ns across all three sizes, even though the 2 vectors (2*8 bytes * n = 16 MB, 256 MB, and 4 GB) are larger than a typical laptop CPU's cache at every size, so the kernel is streaming from main memory throughout. At 2^28, the assembly kernel reads about 4 GB in 0.278 s, or about 15.5 GB/s, which suggests the memory system keeps up with the loop, and that the serial chain of dependent additions is more likely the limiting factor than memory bandwidth.

**Scalar Loop Limitation:** Both kernels use a single accumulator, so each addsd must wait for the previous one to finish (a loop-carried dependency). Neither kernel uses wider SIMD (SSE2 packed or AVX) or unrolling with multiple accumulators. This is why neither approaches the machine's peak floating-point throughput. Possible improvements are unrolling with several accumulators, or using packed instructions such as mulpd/addpd or AVX vfmadd231pd.

**Vector Size used for the Largest Test:** 2^28 (268,435,456 elements, about 4 GB for the two vectors). The requested 2^30 was reduced because it needs about 16 GB, which exceeds the available RAM (7.34 GB usable).

**Conclusion:** The assembly kernel was about 3.1x to 4.3x faster than the unoptimized C kernel in Debug mode, and essentially equal to the optimized C kernel in Release mode (about 1.01x at 2^20 and 2^24). The larger Release speedup at 2^28 is probably a memory or measurement effect rather than a real advantage of the assembly code. For this kernel, a good optimizing compiler produces code that is competitive with hand-written scalar assembly, and the real gains would come from restructuring the loop (multiple accumulators, packed SSE2, or AVX) rather than from writing the same scalar loop by hand.

## Video Demonstration

https://drive.google.com/file/d/13zVVDv8t5EPjsnGVvbY5cjx35wewqACg/view?usp=sharing
