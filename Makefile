# MT25022

# Compiler and Flags
CC = gcc
CFLAGS = -Wall -Wextra -g -pthread
LDFLAGS = -pthread

# For silent mode (production builds), add -DSILENT_MODE
SILENT_CFLAGS = $(CFLAGS) -DSILENT_MODE

# Source files
A1_SERVER_SRC = MT25022_Part_A1_Server.c
A1_CLIENT_SRC = MT25022_Part_A1_Client.c
A2_SERVER_SRC = MT25022_Part_A2_Server.c
A2_CLIENT_SRC = MT25022_Part_A2_Client.c
A3_SERVER_SRC = MT25022_Part_A3_Server.c
A3_CLIENT_SRC = MT25022_Part_A3_Client.c

# Executables
A1_SERVER_BIN = MT25022_Part_A1_Server
A1_CLIENT_BIN = MT25022_Part_A1_Client
A2_SERVER_BIN = MT25022_Part_A2_Server
A2_CLIENT_BIN = MT25022_Part_A2_Client
A3_SERVER_BIN = MT25022_Part_A3_Server
A3_CLIENT_BIN = MT25022_Part_A3_Client

# Default target (verbose mode for debugging)
all: two_copy one_copy zero_copy

# Silent mode target (for experiments - no debug output)
silent: CFLAGS := $(SILENT_CFLAGS)
silent: clean all

# Target for Two-Copy implementation
two_copy: $(A1_SERVER_BIN) $(A1_CLIENT_BIN)

$(A1_SERVER_BIN): $(A1_SERVER_SRC) MT25022_Part_A_common.h
	$(CC) $(CFLAGS) -o $@ $<

$(A1_CLIENT_BIN): $(A1_CLIENT_SRC) MT25022_Part_A_common.h
	$(CC) $(CFLAGS) -o $@ $<

# Target for One-Copy implementation
one_copy: $(A2_SERVER_BIN) $(A2_CLIENT_BIN)

$(A2_SERVER_BIN): $(A2_SERVER_SRC) MT25022_Part_A_common.h
	$(CC) $(CFLAGS) -o $@ $<

$(A2_CLIENT_BIN): $(A2_CLIENT_SRC) MT25022_Part_A_common.h
	$(CC) $(CFLAGS) -o $@ $<

# Target for Zero-Copy implementation
zero_copy: $(A3_SERVER_BIN) $(A3_CLIENT_BIN)

$(A3_SERVER_BIN): $(A3_SERVER_SRC) MT25022_Part_A_common.h
	$(CC) $(CFLAGS) -o $@ $<

$(A3_CLIENT_BIN): $(A3_CLIENT_SRC) MT25022_Part_A_common.h
	$(CC) $(CFLAGS) -o $@ $<

# Clean target (binaries only)
clean:
	rm -f $(A1_SERVER_BIN) $(A1_CLIENT_BIN) \
	      $(A2_SERVER_BIN) $(A2_CLIENT_BIN) \
	      $(A3_SERVER_BIN) $(A3_CLIENT_BIN)

# Clean all generated files (binaries, CSVs, logs, plots, perf records)
cleanall: clean
	rm -f MT25022_Part_C_*.csv MT25022_Part_C_*.log
	rm -f MT25022_Part_D_*.png
	rm -f *_perf.txt

# Run automated experiments (requires sudo for namespaces)
run:
	sudo ./MT25022_Part_C_Experiment.sh

# Help target
help:
	@echo "MT25022 PA02 Build System"
	@echo "-------------------------"
	@echo "make all      : Build all client/server pairs"
	@echo "make silent   : Build silent binaries for experiments"
	@echo "make run      : Run automated experiments (sudo)"
	@echo "make clean    : Remove binaries"
	@echo "make cleanall : Remove all generated results/plots"

.PHONY: all silent clean cleanall two_copy one_copy zero_copy run help
