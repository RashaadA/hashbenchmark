# Cayley Hash: Performance and Avalanche Diffusion Analysis

## 1. Overview

This repository contains an implementation of the Cayley hash function and a collection of programs designed to evaluate its computational performance and diffusion properties. The experiments compare the following four hash functions:

- SHA-256
- SHA3-256
- BLAKE3
- Cayley Hash

The performance experiment measures execution time and throughput across different input sizes. The avalanche diffusion experiment evaluates how changing individual input bits affects the resulting hash digest.

## 2. Repository Structure

```text
Repository/
├── cayleyhash/
│   ├── cayleyhash.cpp
│   └── cayleyhash.h
├── cayley_hash/
│   └── cayley_hash.vcxproj
├── hashbenchmark/
│   ├── hashbenchmark.cpp
│   └── hashbenchmark.vcxproj
├── avalanchediffusion/
│   ├── avalanche_diffusion.cpp
│   ├── avalanchediffusion.vcxproj
│   └── plot_avalanche_diffusion.py
├── .gitignore
└── README.md
```

| Project | Description |
|---|---|
| `cayley_hash` | Static library containing the Cayley hash and BLAKE3 implementations. |
| `hashbenchmark` | Measures hash function execution time and throughput. |
| `avalanchediffusion` | Evaluates the avalanche effect and diffusion properties of each hash function. |

## 3. System Requirements

The provided project files are configured for compilation on Windows using Microsoft Visual Studio.

The following software is required:

- Windows 10 or Windows 11
- Microsoft Visual Studio with the Desktop development with C++ workload
- C++20 support
- Boost
- OpenSSL
- BLAKE3
- Python 3

A 64-bit Windows installation is recommended.

## 4. Library Versions

The following library versions are used by the project.

| Dependency | Version |
|---|---|
| Boost | 1.90.0 |
| BLAKE3 | 1.8.7 |
| OpenSSL | 4.1.1 |
| C++ language standard | C++20 |
| Python | Python 3 |
| NumPy | Not specified |
| Pandas | Not specified |
| Matplotlib | Not specified |

OpenSSL provides the implementations of SHA-256 and SHA3-256. BLAKE3 is compiled directly from its C source files. Boost.Multiprecision provides the extended-precision arithmetic required by the Cayley hash implementation.

Python and its associated libraries are used for processing experimental data and generating graphs.

## 5. Installing Dependencies

### 5.1 Microsoft Visual Studio

Download and install Visual Studio from:

https://visualstudio.microsoft.com/downloads/

During installation, select the **Desktop development with C++** workload. Ensure that the necessary C++ build tools and Windows SDK are installed.

### 5.2 Boost 1.90.0

Download Boost version 1.90.0 from:

https://www.boost.org/releases/1.90.0/

Extract the downloaded archive to a directory of your choice. For example:

```text
C:\Libraries\boost_1_90_0
```

The Boost root directory should contain the following header:

```text
boost\multiprecision\cpp_int.hpp
```

Boost.Multiprecision is header-only for the functionality used in this project. A separate Boost compilation step is therefore not required.

### 5.3 BLAKE3 1.8.7

Download BLAKE3 version 1.8.7 from:

https://github.com/BLAKE3-team/BLAKE3/releases/tag/1.8.7

Extract the downloaded archive to a directory such as:

```text
C:\Libraries\BLAKE3-1.8.7
```

The BLAKE3 root directory should contain the following files:

```text
c\blake3.h
c\blake3_impl.h
c\blake3.c
c\blake3_dispatch.c
c\blake3_portable.c
```

The BLAKE3 source files are compiled as part of the `cayley_hash` static library project. A separate BLAKE3 compilation or installation is therefore not required.

#### Hardware Acceleration

BLAKE3 provides several hardware-accelerated implementations, including SSE2, SSE4.1, AVX2, and AVX512.

The provided Visual Studio project lists the corresponding assembly files but does not explicitly configure them for assembly.

If unresolved external symbol errors occur, configure the appropriate assembly build rules or use a portable-only BLAKE3 configuration.

For a portable-only configuration, add the following preprocessor definitions to the `cayley_hash` project:

```text
BLAKE3_NO_SSE2
BLAKE3_NO_SSE41
BLAKE3_NO_AVX2
BLAKE3_NO_AVX512
```

The selected hardware acceleration configuration should remain consistent throughout the experiments, as it can significantly affect performance measurements.

### 5.4 OpenSSL 4.1.1

OpenSSL version 4.1.1 is used for the SHA-256 and SHA3-256 implementations.

OpenSSL source code and release information are available at:

https://openssl-library.org/source/

Windows binary distributions are also available through third-party providers:

https://slproweb.com/products/Win32OpenSSL.html

Install a compatible OpenSSL development distribution containing the required header and library files.

An example installation directory is:

```text
C:\Program Files\OpenSSL-Win64
```

Verify that the installation contains the following header files:

```text
include\openssl\sha.h
include\openssl\evp.h
```

The installation must also provide the following library files:

```text
libssl.lib
libcrypto.lib
```

The OpenSSL libraries must match the architecture and runtime configuration of the Visual Studio projects.

### 5.5 Python Dependencies

Python is required for processing experimental results and generating graphs.

Download Python from:

https://www.python.org/downloads/

Install the following Python packages:

```text
numpy
pandas
matplotlib
```

These packages provide numerical analysis, data processing, and visualization functionality.

## 6. Configuring Environment Variables

The Visual Studio project files use configurable environment variables instead of machine-specific absolute paths. This allows the repository to be compiled on different computers without modifying the project files.

The following environment variables must be defined:

| Variable | Description |
|---|---|
| `BOOST_ROOT` | Root directory of the Boost installation. |
| `BLAKE3_ROOT` | Root directory of the BLAKE3 source repository. |
| `OPENSSL_ROOT` | Root directory of the OpenSSL installation. |
| `OPENSSL_LIB_DIR` | Directory containing the OpenSSL library binaries. |

### 6.1 Setting Environment Variables in Windows

1. Open the Windows Start menu.
2. Search for **Edit the system environment variables**.
3. Select **Environment Variables**.
4. Under User Variables, select **New**.
5. Create each of the four environment variables using the corresponding installation directory.
6. Save the changes and restart Visual Studio.

An example configuration is shown below.

| Variable | Example value |
|---|---|
| `BOOST_ROOT` | `C:\Libraries\boost_1_90_0` |
| `BLAKE3_ROOT` | `C:\Libraries\BLAKE3-1.8.7` |
| `OPENSSL_ROOT` | `C:\Program Files\OpenSSL-Win64` |
| `OPENSSL_LIB_DIR` | `C:\Program Files\OpenSSL-Win64\lib\VC\x64\MD` |

These paths are examples and should be replaced with the actual installation directories.

The OpenSSL library directory depends on the selected build configuration.

| Build configuration | Example library subdirectory |
|---|---|
| Debug x64 | `VC\x64\MDd` |
| Release x64 | `VC\x64\MD` |

The actual directory structure may vary between OpenSSL distributions.

### 6.2 Project Dependencies

The following table summarizes the dependencies used by each Visual Studio project.

| Dependency | hashbenchmark | avalanchediffusion | cayley_hash |
|---|:---:|:---:|:---:|
| Boost | Yes | Yes | Yes |
| BLAKE3 | Yes | Yes | Yes |
| OpenSSL | Yes | Yes | No |
| Cayley hash static library | Yes | Yes | N/A |

The project files automatically resolve the environment variables during compilation. No machine-specific paths need to be added directly to the project files.

## 7. Build Settings

The projects are configured with the following build settings:

| Setting | Value |
|---|---|
| Language standard | C++20 |
| Warning level | Level 3 |
| Conformance mode | Enabled |
| SDL checks | Enabled |
| Character set | Unicode |
| Supported architectures | Win32 and x64 |
| Release whole-program optimization | Enabled |
| Release function-level linking | Enabled |
| Release intrinsic functions | Enabled |
| Cayley hash project type | Static library |
| Benchmark project type | Console application |
| Avalanche diffusion project type | Console application |

Release x64 is recommended for performance benchmarking because Debug builds may introduce additional execution overhead.

All algorithms should be evaluated using the same build configuration.

## 8. Compiling the Programs

### 8.1 Building with Visual Studio

1. Clone or download the repository.
2. Install all required libraries.
3. Configure the environment variables described in Section 6.
4. Open the Visual Studio solution, if provided.
5. Select **Release** as the build configuration.
6. Select **x64** as the target architecture.
7. Verify that both executable projects reference the `cayley_hash` static library project.
8. Select **Build > Build Solution** or press `Ctrl + Shift + B`.

If a solution file is not provided, create an empty Visual Studio solution and add the three existing `.vcxproj` files.

Visual Studio should compile the static library before compiling and linking the executable projects.

### 8.2 Compilation Outputs

Successful compilation produces a static library and two executable programs:

```text
cayley_hash.lib
hashbenchmark.exe
avalanchediffusion.exe
```

The executable filenames and output directories depend on the project configuration.

If OpenSSL DLLs are required at runtime, ensure that the OpenSSL binary directory is included in the Windows PATH environment variable or that the required DLLs are available alongside the executables.

## 9. Reproducing the Performance Benchmark

### 9.1 Experimental Objective

The performance benchmark compares the execution time and throughput of Cayley Hash, SHA-256, SHA3-256, and BLAKE3 across different input sizes.

Each algorithm processes identical input data to maintain consistency between measurements.

### 9.2 Experimental Configuration

The performance experiment consists of 20 independent program executions. Each execution evaluates all four hash functions using the input sizes and iteration counts defined in `hashbenchmark.cpp`.

The random seed, Cayley hash modulus, input sizes, and iteration counts should remain unchanged when reproducing the experiment.

The revised benchmark uses two iterations for the 100 MiB input size rather than the five iterations used in an earlier implementation.

### 9.3 Running the Benchmark

1. Open the repository in Visual Studio.
2. Set `hashbenchmark` as the startup project.
3. Select the desired build configuration and architecture.
4. Build the project.
5. Select **Debug > Start Without Debugging** or press `Ctrl + F5`.
6. Save the output of the program.
7. Repeat the experiment 20 times.

Store the results using a consistent naming convention:

```text
benchmark_results/
├── run_01.txt
├── run_02.txt
├── run_03.txt
├── ...
└── run_20.txt
```

Each output file should contain the measurements for every algorithm and input size.

### 9.4 Performance Metrics

Record the following information for each timing measurement:

- Execution number
- Hash algorithm
- Input size in bytes
- Number of iterations
- Batch execution time in milliseconds
- Throughput in MiB/s
- Average execution time per hash in microseconds
- Hash digest

The average execution time per hash is calculated as:

```text
Average time (µs/hash) = 1000 × Batch time (ms) / Iterations
```

Throughput is calculated as:

```text
Total data (MiB) = Input bytes × Iterations / 1048576

Elapsed time (s) = Batch time (ms) / 1000

Throughput (MiB/s) = Total data (MiB) / Elapsed time (s)
```

The throughput reported directly by the benchmark program should be retained and checked against the calculated value.

### 9.5 Statistical Analysis

Group the measurements by hash algorithm and input size.

For each group of 20 observations, calculate the following statistics:

- Median execution time
- First quartile (Q1)
- Third quartile (Q3)
- Interquartile range (IQR)
- Median throughput

The interquartile range is calculated as:

```text
IQR = Q3 - Q1
```

The results can be visualized using two primary graphs:

1. Median execution time per hash versus input size.
2. Median throughput versus input size.

Logarithmic scales may be used to accommodate the large range of input sizes and performance measurements.

Quartiles may be included as error bars or shaded intervals to represent measurement variability.

## 10. Reproducing the Avalanche Diffusion Experiment

### 10.1 Experimental Objective

The avalanche diffusion experiment evaluates how changes to individual input bits affect the resulting hash digest.

For an ideal 256-bit hash function, changing a single input bit should change approximately half of the output bits on average.

The experiment generates base messages, flips individual input bits, computes the resulting hash digests, and measures the Hamming distance between the original and modified digests.

### 10.2 Experimental Procedure

The experiment follows the procedure below:

1. Generate a pseudorandom base message.
2. Compute the original hash digest.
3. Modify a single bit of the base message.
4. Compute the hash digest of the modified message.
5. Calculate the Hamming distance between the original and modified digests.
6. Record the number and positions of changed output bits.
7. Repeat the procedure for the remaining input bits and base messages.
8. Perform the same experiment for all four hash functions.

The number of base messages, message lengths, random seeds, and experimental stages are defined in `avalanche_diffusion.cpp`.

These parameters should remain unchanged when reproducing the original experiment.

### 10.3 Running the Experiment

1. Open the repository in Visual Studio.
2. Set `avalanchediffusion` as the startup project.
3. Select the desired build configuration and architecture.
4. Build the project.
5. Select **Debug > Start Without Debugging** or press `Ctrl + F5`.
6. Allow the experiment to complete.
7. Locate and preserve the generated CSV files.

The experimental data should be stored separately from the source code and preserved before repeating the experiment.

### 10.4 Avalanche Metrics

The Hamming distance between two digests is the number of bit positions at which they differ.

For a 256-bit digest:

```text
Avalanche ratio = Hamming distance / 256

Avalanche percentage = (Hamming distance / 256) × 100
```

The theoretical expected values for an ideal hash function are:

| Metric | Expected value |
|---|---:|
| Mean Hamming distance | 128 bits |
| Mean avalanche ratio | 0.5 |
| Mean avalanche percentage | 50% |
| Hamming distance standard deviation | 8 bits |
| Individual output-bit flip probability | 0.5 |

The theoretical standard deviation assumes independent output-bit changes with a probability of 0.5.

A mean avalanche percentage close to 50% indicates desirable diffusion behavior. However, avalanche performance alone does not establish the cryptographic security of a hash function.

### 10.5 Generating Graphs

The `plot_avalanche_diffusion.py` script processes the experimental data and generates visualizations.

To reproduce the graphs:

1. Install Python and the required Python packages.
2. Complete the avalanche diffusion experiment.
3. Locate the generated CSV files.
4. Place the CSV files in the input directory expected by the plotting script.
5. Open `plot_avalanche_diffusion.py` in a Python development environment.
6. Execute the script.
7. Locate the generated figures in the configured output directory.

Depending on the script configuration, the visualizations may include:

- Hamming distance distributions.
- Avalanche percentage distributions.
- Output-bit flip probabilities.
- Diffusion heatmaps.
- Comparisons between hash algorithms.

## 11. Experimental Reproducibility

Hash function performance is influenced by hardware, operating system, build settings, and library implementations.

To improve reproducibility, record the following information for each experiment:

| Parameter | Information to record |
|---|---|
| Processor | CPU model and architecture |
| Memory | Installed RAM |
| Operating system | Windows version |
| Build configuration | Debug or Release |
| Target architecture | x64 or Win32 |
| Language standard | C++20 |
| Boost version | 1.90.0 |
| BLAKE3 version | 1.8.7 |
| OpenSSL version | 4.1.1 |
| BLAKE3 acceleration | Portable or hardware-accelerated |
| Python version | Installed version |
| Python package versions | Installed versions |
| Random seeds | Seeds specified in the source code |
| Code revision | Git commit identifier |
| Independent benchmark executions | 20 |

### Benchmarking Guidelines

To reduce measurement variability:

- Use the same build configuration for all algorithms.
- Use identical input data for each algorithm.
- Close unnecessary background applications.
- Maintain consistent system power settings.
- Avoid running multiple benchmark instances simultaneously.
- Use the same library versions throughout the experiment.
- Maintain consistent hardware acceleration settings.
- Preserve the original output files.
- Report the median and interquartile range rather than relying on a single measurement.

Performance measurements obtained on different hardware or software configurations may differ from the original results.

## 12. References

- Boost C++ Libraries: https://www.boost.org/
- BLAKE3: https://github.com/BLAKE3-team/BLAKE3
- OpenSSL: https://openssl-library.org/
- Microsoft Visual Studio: https://visualstudio.microsoft.com/
- Python: https://www.python.org/
- NumPy: https://numpy.org/
- Pandas: https://pandas.pydata.org/
- Matplotlib: https://matplotlib.org/
