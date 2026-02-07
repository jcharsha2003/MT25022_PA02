# MT25022
"""
=====================================================================================

Filename:  MT25022_Part_D_Plotting.py

Description: Unified matplotlib plotting script for PA02 Part D.
             Generates all 4 required plots from hardcoded values.
             NOTE: Values must be hardcoded per assignment instruction.

=====================================================================================

AI USAGE DECLARATION

This file was created with the assistance of an AI tool.
The AI was used to:
1) Consolidate 4 separate plotting scripts into one unified file.
2) Provide a plotting template that uses matplotlib with hardcoded arrays.
3) Ensure labels, legends, and system configuration text are included.
4) Generate 4 PNG plot files for embedding in the LaTeX report.

Prompt for AI:
"Create a single unified matplotlib script that generates all 4 required plots
 (throughput vs message size, latency vs thread count, cache misses vs message
 size, CPU cycles per byte) using hardcoded arrays. Save each plot as a PNG file.
 Include labeled axes, legend, and system configuration note in each plot."

=====================================================================================
"""

import matplotlib.pyplot as plt
import subprocess
import platform

def get_system_config():
    """Get system configuration string for plot annotations."""
    try:
        # Get CPU model
        with open('/proc/cpuinfo', 'r') as f:
            for line in f:
                if 'model name' in line:
                    cpu_model = line.split(':')[1].strip()
                    break
            else:
                cpu_model = "Unknown CPU"
        
        # Get RAM size
        with open('/proc/meminfo', 'r') as f:
            for line in f:
                if 'MemTotal' in line:
                    mem_kb = int(line.split()[1])
                    ram_gb = round(mem_kb / 1024 / 1024, 1)
                    break
            else:
                ram_gb = "Unknown"
        
        # Get kernel version
        kernel = platform.release()
        
        return f"CPU: {cpu_model[:40]}..., RAM: {ram_gb}GB, Kernel: {kernel}"
    except Exception:
        return "System: Linux (details unavailable)"

# =====================================================================================
# HARDCODED DATA VALUES (Replace with your measured values from CSV)
# =====================================================================================

# Message sizes and thread counts used in experiments
message_sizes = [64, 256, 1024, 4096]  # bytes
thread_counts = [1, 2, 4, 8]           # threads

# ----------- Plot 1: Throughput vs Message Size (thread_count = 1) -----------
throughput_a1 = [1.178360, 2.518738, 4.458741, 10.258274]  # Gbps (Two-Copy)
throughput_a2 = [0.741952, 2.072553, 3.873164, 9.921822]   # Gbps (One-Copy)
throughput_a3 = [0.067503, 0.270695, 1.082272, 7.343146]   # Gbps (Zero-Copy)

# ----------- Plot 2: Latency vs Thread Count (message_size = 1024) -----------
latency_a1 = [1.837290, 0.946838, 0.492391, 0.340427]      # microseconds (Two-Copy)
latency_a2 = [2.115067, 1.056771, 0.588075, 0.428355]      # microseconds (One-Copy)
latency_a3 = [7.569263, 4.031889, 2.296198, 1.449907]      # microseconds (Zero-Copy)

# ----------- Plot 3: Cache Misses vs Message Size (thread_count = 1) -----------
# L1 data cache load misses
l1_misses_a1 = [70656560, 124030804, 168087452, 240802780] # L1 misses (Two-Copy)
l1_misses_a2 = [77468767, 125767738, 156050156, 247436270] # L1 misses (One-Copy)
l1_misses_a3 = [124136524, 111299280, 133267986, 119398566] # L1 misses (Zero-Copy)

# LLC (Last Level Cache) load misses
llc_misses_a1 = [239608, 23235, 143683, 529197]            # LLC misses (Two-Copy)
llc_misses_a2 = [200811, 105024, 126719, 91759]            # LLC misses (One-Copy)
llc_misses_a3 = [24386, 18952, 17212, 14715]               # LLC misses (Zero-Copy)

# ----------- Plot 4: CPU Cycles per Byte (thread_count = 1) -----------
# CPU cycles from perf stat
cycles_a1 = [3.42896e+10, 3.46575e+10, 3.09514e+10, 3.03874e+10] # cycles (Two-Copy)
cycles_a2 = [2.98823e+10, 2.99931e+10, 2.6984e+10, 2.98251e+10]  # cycles (One-Copy)
cycles_a3 = [1.56521e+10, 1.53763e+10, 1.56483e+10, 1.59846e+10] # cycles (Zero-Copy)

# Total bytes transferred
bytes_a1 = [736474944, 1574211584, 2786714624, 6411440128] # bytes (Two-Copy)
bytes_a2 = [463720512, 1295347200, 2420728832, 6201139200] # bytes (One-Copy)
bytes_a3 = [42189696, 169184768, 676420608, 4589469696]     # bytes (Zero-Copy)

# =====================================================================================
# PLOT GENERATION FUNCTIONS
# =====================================================================================

def plot_throughput_vs_message_size(system_config):
    """Plot 1: Throughput (Gbps) vs Message Size (bytes)"""
    plt.figure(figsize=(10, 6))
    
    plt.plot(message_sizes, throughput_a1, marker='o', linewidth=2, markersize=8,
             label='A1 Two-Copy (send/recv)', color='#2ecc71')
    plt.plot(message_sizes, throughput_a2, marker='s', linewidth=2, markersize=8,
             label='A2 One-Copy (sendmsg+iovec)', color='#3498db')
    plt.plot(message_sizes, throughput_a3, marker='^', linewidth=2, markersize=8,
             label='A3 Zero-Copy (MSG_ZEROCOPY)', color='#e74c3c')
    
    plt.title('Throughput vs Message Size', fontsize=14, fontweight='bold')
    plt.xlabel('Message Size (bytes)', fontsize=12)
    plt.ylabel('Throughput (Gbps)', fontsize=12)
    plt.xscale('log', base=2)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper left', fontsize=10)
    plt.xticks(message_sizes, [str(s) for s in message_sizes])
    
    plt.figtext(0.5, 0.01, system_config, ha='center', fontsize=8, style='italic')
    plt.tight_layout(rect=[0, 0.03, 1, 1])
    plt.savefig('MT25022_Part_D_Throughput_vs_MessageSize.png', dpi=150, bbox_inches='tight')
    plt.close()
    print("Generated: MT25022_Part_D_Throughput_vs_MessageSize.png")

def plot_latency_vs_thread_count(system_config):
    """Plot 2: Average Latency (microseconds) vs Thread Count"""
    plt.figure(figsize=(10, 6))
    
    plt.plot(thread_counts, latency_a1, marker='o', linewidth=2, markersize=8,
             label='A1 Two-Copy (send/recv)', color='#2ecc71')
    plt.plot(thread_counts, latency_a2, marker='s', linewidth=2, markersize=8,
             label='A2 One-Copy (sendmsg+iovec)', color='#3498db')
    plt.plot(thread_counts, latency_a3, marker='^', linewidth=2, markersize=8,
             label='A3 Zero-Copy (MSG_ZEROCOPY)', color='#e74c3c')
    
    plt.title('Latency vs Thread Count (Message Size = 1024 bytes)', fontsize=14, fontweight='bold')
    plt.xlabel('Thread Count', fontsize=12)
    plt.ylabel('Average Latency (microseconds)', fontsize=12)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper right', fontsize=10)
    plt.xticks(thread_counts)
    
    plt.figtext(0.5, 0.01, system_config, ha='center', fontsize=8, style='italic')
    plt.tight_layout(rect=[0, 0.03, 1, 1])
    plt.savefig('MT25022_Part_D_Latency_vs_ThreadCount.png', dpi=150, bbox_inches='tight')
    plt.close()
    print("Generated: MT25022_Part_D_Latency_vs_ThreadCount.png")

def plot_cache_misses_vs_message_size(system_config):
    """Plot 3: Cache Misses vs Message Size"""
    plt.figure(figsize=(10, 6))
    
    # L1 Cache Misses (solid lines)
    plt.plot(message_sizes, l1_misses_a1, marker='o', linewidth=2, markersize=8,
             label='A1 L1 Misses', color='#2ecc71', linestyle='-')
    plt.plot(message_sizes, l1_misses_a2, marker='s', linewidth=2, markersize=8,
             label='A2 L1 Misses', color='#3498db', linestyle='-')
    plt.plot(message_sizes, l1_misses_a3, marker='^', linewidth=2, markersize=8,
             label='A3 L1 Misses', color='#e74c3c', linestyle='-')
    
    # LLC Misses (dashed lines)
    plt.plot(message_sizes, llc_misses_a1, marker='o', linewidth=2, markersize=8,
             label='A1 LLC Misses', color='#2ecc71', linestyle='--')
    plt.plot(message_sizes, llc_misses_a2, marker='s', linewidth=2, markersize=8,
             label='A2 LLC Misses', color='#3498db', linestyle='--')
    plt.plot(message_sizes, llc_misses_a3, marker='^', linewidth=2, markersize=8,
             label='A3 LLC Misses', color='#e74c3c', linestyle='--')
    
    plt.title('Cache Misses vs Message Size (Thread Count = 1)', fontsize=14, fontweight='bold')
    plt.xlabel('Message Size (bytes)', fontsize=12)
    plt.ylabel('Cache Misses', fontsize=12)
    plt.xscale('log', base=2)
    plt.yscale('log')
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper left', fontsize=9, ncol=2)
    plt.xticks(message_sizes, [str(s) for s in message_sizes])
    
    plt.figtext(0.5, 0.01, system_config, ha='center', fontsize=8, style='italic')
    plt.tight_layout(rect=[0, 0.03, 1, 1])
    plt.savefig('MT25022_Part_D_CacheMisses_vs_MessageSize.png', dpi=150, bbox_inches='tight')
    plt.close()
    print("Generated: MT25022_Part_D_CacheMisses_vs_MessageSize.png")

def plot_cycles_per_byte(system_config):
    """Plot 4: CPU Cycles per Byte Transferred vs Message Size"""
    # Calculate cycles per byte
    cpb_a1 = [c / b if b > 0 else 0 for c, b in zip(cycles_a1, bytes_a1)]
    cpb_a2 = [c / b if b > 0 else 0 for c, b in zip(cycles_a2, bytes_a2)]
    cpb_a3 = [c / b if b > 0 else 0 for c, b in zip(cycles_a3, bytes_a3)]
    
    plt.figure(figsize=(10, 6))
    
    plt.plot(message_sizes, cpb_a1, marker='o', linewidth=2, markersize=8,
             label='A1 Two-Copy (send/recv)', color='#2ecc71')
    plt.plot(message_sizes, cpb_a2, marker='s', linewidth=2, markersize=8,
             label='A2 One-Copy (sendmsg+iovec)', color='#3498db')
    plt.plot(message_sizes, cpb_a3, marker='^', linewidth=2, markersize=8,
             label='A3 Zero-Copy (MSG_ZEROCOPY)', color='#e74c3c')
    
    plt.title('CPU Cycles per Byte vs Message Size (Thread Count = 1)', fontsize=14, fontweight='bold')
    plt.xlabel('Message Size (bytes)', fontsize=12)
    plt.ylabel('Cycles per Byte', fontsize=12)
    plt.xscale('log', base=2)
    plt.grid(True, linestyle='--', alpha=0.6)
    plt.legend(loc='upper right', fontsize=10)
    plt.xticks(message_sizes, [str(s) for s in message_sizes])
    
    plt.figtext(0.5, 0.01, system_config, ha='center', fontsize=8, style='italic')
    plt.tight_layout(rect=[0, 0.03, 1, 1])
    plt.savefig('MT25022_Part_D_CyclesPerByte.png', dpi=150, bbox_inches='tight')
    plt.close()
    print("Generated: MT25022_Part_D_CyclesPerByte.png")

# =====================================================================================
# MAIN EXECUTION
# =====================================================================================

if __name__ == "__main__":
    print("=" * 60)
    print("MT25022 Part D: Generating Plots")
    print("=" * 60)
    
    # Get system configuration for annotations
    system_config = get_system_config()
    print(f"System: {system_config}")
    print()
    
    # Generate all 4 plots
    plot_throughput_vs_message_size(system_config)
    plot_latency_vs_thread_count(system_config)
    plot_cache_misses_vs_message_size(system_config)
    plot_cycles_per_byte(system_config)
    
    print()
    print("=" * 60)
    print("All plots generated successfully!")
    print("=" * 60)
