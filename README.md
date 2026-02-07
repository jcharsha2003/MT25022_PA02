<!-- MT25022 -->
# GRS PA02 - Analysis of Network I/O Primitives (MT25022)

This folder contains implementations for analyzing network I/O data movement costs:
- **Part A**: Two-copy, One-copy, and Zero-copy TCP client/server implementations
- **Part C**: Automated experiment script with namespace support
- **Part D**: Unified matplotlib plotting script

## Quick Start

```bash
# Compile all implementations
make all

# Run full experiment suite (requires sudo for namespaces)
sudo ./MT25022_Part_C_Experiment.sh
```

## File Structure

| File | Description |
|------|-------------|
| `MT25022_Part_A_common.h` | Common header with utilities and SILENT_MODE support |
| `MT25022_Part_A1_Server.c` | Two-Copy server (send/recv) |
| `MT25022_Part_A1_Client.c` | Two-Copy client |
| `MT25022_Part_A2_Server.c` | One-Copy server (sendmsg + iovec) |
| `MT25022_Part_A2_Client.c` | One-Copy client |
| `MT25022_Part_A3_Server.c` | Zero-Copy server (MSG_ZEROCOPY) |
| `MT25022_Part_A3_Client.c` | Zero-Copy client |
| `MT25022_Part_C_Experiment.sh` | Automated experiment runner |
| `MT25022_Part_D_Plotting.py` | Unified plotting script (all 4 plots) |
| `MT25022_Part_E_Report.tex` | LaTeX report template |
| `Makefile` | Build system with silent mode support |

## Build Options

```bash
# Standard build (with debug output)
make all

# Silent build (suppresses debug output, for experiments)
make silent

# Clean binaries
make clean

# Clean all generated files (binaries, CSVs, logs, plots)
make cleanall
```

## Manual Testing

```bash
# Terminal 1: Start A1 server
./MT25022_Part_A1_Server 9000

# Terminal 2: Run A1 client
./MT25022_Part_A1_Client 127.0.0.1 9000 1024 2 5
# Arguments: <server_ip> <port> <msg_size> <threads> <duration_sec>
```

## Automated Experiments

The experiment script handles everything:
1. Compiles binaries in silent mode
2. Sets up network namespaces (if root)
3. Runs experiments across message sizes and thread counts
4. Collects perf stats and application metrics
5. Generates CSV results
6. Creates matplotlib plots
7. Compiles LaTeX PDF report

```bash
# Full automation (requires sudo for namespaces)
sudo ./MT25022_Part_C_Experiment.sh

# Without namespaces (localhost mode)
./MT25022_Part_C_Experiment.sh
```

## Prerequisites

```bash
# Required packages
sudo apt update
sudo apt install -y gcc make python3 python3-matplotlib texlive-latex-base

# For perf counters (optional but recommended)
sudo apt install -y linux-tools-$(uname -r) linux-tools-generic
```

## Output Files

After running the experiment:
- `MT25022_Part_C_results.csv` - Combined experiment results
- `MT25022_Part_D_*.png` - Generated plots (4 files)
- `MT25022_Part_E_Report.pdf` - Final PDF report

## Important Notes

1. **Namespaces**: For proper network isolation, run with `sudo`. Falls back to localhost if not root.
2. **perf**: If perf counters show "NA", install proper kernel tools.
3. **Plots in Report**: PNG files should NOT be in the zip submission; they are embedded in the PDF report only.
4. **No Binaries**: Remove all compiled binaries before submission.

## AI Usage

AI assistance was used for code generation. Each file contains an AI USAGE DECLARATION block with details and prompts used.

## GitHub Repository

**URL**: https://github.com/jcharsha2003/MT25022_PA02

(Replace with your actual repository URL)
