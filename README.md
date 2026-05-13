# UART Communication Program
## RISC-V ACT Framework Enablement and M-Mode Firmware Validation Challenge

This is a comprehensive C program that demonstrates **UART interface initialization and configuration** on Linux using the `termios` API. The program serves as a practical example of hardware interfacing, system programming, and robust error handling.

---

## Overview

The UART (Universal Asynchronous Receiver-Transmitter) is a fundamental communication interface used in embedded systems, microcontrollers, and RISC-V boards. This program shows how to:

1. **Configure UART Parameters** - Set baud rate, data bits, parity, and stop bits
2. **Transmit Data** - Send test messages over the serial interface
3. **Receive Data** - Read incoming data with timeout-based non-blocking I/O
4. **Handle Errors** - Gracefully manage device, permission, and I/O failures
5. **Interact Interactively** - Provide a command-line interface for real-time communication

---

## Technical Features

### 1. UART Configuration Using termios API

The `configure_uart()` function demonstrates proper UART initialization:

```c
/* Key Configuration Elements */
- Set baud rate (input/output): cfsetispeed(), cfsetospeed()
- Configure data bits: CS5, CS6, CS7, CS8
- Set parity: PARENB, PARODD for parity control
- Configure stop bits: CSTOPB for 1 or 2 stop bits
- Enable receiver: CREAD flag
- Disable echo: ECHO, ECHOE flags
- Raw mode: ICANON disabled
```

**Supported Baud Rates:**
- Standard: 9600, 19200, 38400, 57600, 115200
- Extended: 230400, 460800, 921600 (system-dependent)

### 2. Non-Blocking I/O with Timeout

The `receive_data_with_timeout()` function uses **`select()`** for efficient timeout-based reading:

```c
/* select() Benefits for UART Communication */
- No blocking on read if no data available
- Implements timeout mechanism
- More efficient than busy-waiting
- Portable across Unix systems
- Can monitor multiple file descriptors simultaneously
```

**The select() workflow:**
1. Initialize file descriptor set with UART fd
2. Set timeout value (5 seconds in this example)
3. Call select() to wait for data
4. If data available: read it
5. If timeout: gracefully handle

### 3. Comprehensive Error Handling

The program demonstrates robust error handling for:

| Error Type | Handling |
|-----------|----------|
| Device not found | Suggests alternative devices (/dev/ttyS*, /dev/ttyUSB*) |
| Permission denied | Instructs user to use `sudo` |
| Open failure | Provides errno-based diagnostics |
| Read/Write errors | Checks EAGAIN, EWOULDBLOCK, and other errno values |
| Configuration errors | Validates data bits, parity, stop bits |
| Timeouts | Graceful timeout handling with user feedback |

### 4. Clear Code Comments

All critical sections are marked with:
- **RECURSION/ITERATION** markers (where applicable)
- **STEP** numbers for multi-step processes
- **Parameter descriptions** for each function
- **Return value documentation**
- **Error handling logic** explanations

---

## Program Structure

### Main Components

1. **`uart_comm.c`** - Main program with:
   - `configure_uart()` - UART parameter configuration
   - `transmit_data()` - Send data with flush
   - `receive_data_with_timeout()` - Receive with select()
   - `print_uart_config()` - Display current settings
   - `main()` - Program entry and test flow

2. **`uart_utils.h`** - Utility functions:
   - `get_baud_rate()` - Convert numeric to termios constants

3. **`Makefile`** - Build automation

---

## Building the Program

### Prerequisites

**Linux Development Tools:**
```bash
# On Ubuntu/Debian
sudo apt-get install build-essential

# On Fedora/RHEL
sudo dnf install gcc make
```

**UART Device (one of):**
- `/dev/ttyS0` - Built-in serial port
- `/dev/ttyUSB0` - USB-to-Serial adapter
- `/dev/ttyACM0` - USB serial device

### Compilation

```bash
# Navigate to uart_communication directory
cd uart_communication

# Build with make
make

# Or compile directly with gcc
gcc -Wall -Wextra -std=c99 -O2 -g -o uart_comm uart_comm.c

# View help
make help
```

### Build Output

```
Compiling uart_comm.c...
Linking uart_comm...
✓ Build successful: uart_comm
```

---

## Running the Program

### Basic Usage

```bash
# Run with default device (/dev/ttyS0) and baud rate (115200)
sudo ./uart_comm

# Specify UART device
sudo ./uart_comm /dev/ttyS0 115200

# Use USB-to-Serial adapter
sudo ./uart_comm /dev/ttyUSB0 9600
```

### Why sudo?

UART devices require elevated permissions. Without `sudo`, you'll get:
```
Error: Permission denied. Try: sudo ./uart_comm /dev/ttyS0 115200
```

### Alternatively, Add User to dialout Group

```bash
# Add current user to dialout group (permanent solution)
sudo usermod -a -G dialout $USER

# Apply group changes (or log out and back in)
newgrp dialout

# Run without sudo
./uart_comm /dev/ttyS0 115200
```

---

## Program Output Example

### Successful Connection (with loopback device)

```
Opening UART device: /dev/ttyS0
✓ Device opened successfully (fd=3)

✓ UART configured successfully

========== UART Configuration ==========
Device:    /dev/ttyS0
Baud Rate: 115200 bps
Data Bits: 8
Parity:    None
Stop Bits: 1
=========================================

Transmitting test message...
✓ Transmitted: RISC-V UART Test - Hello from Linux!

Waiting for response (timeout: 5 seconds)...
[TIMEOUT] No data received within 5 seconds

========== Interactive Mode ==========
Enter text to transmit (or 'quit' to exit):
>
```

### Device Not Found Error

```
Opening UART device: /dev/ttyS99
Error: Device not found: /dev/ttyS99
Available UART devices: /dev/ttyS* or /dev/ttyUSB*
```

### Permission Error

```
Opening UART device: /dev/ttyS0
Error: Permission denied. Try: sudo ./uart_comm /dev/ttyS0 115200
```

---

## Testing Strategies

### 1. Loopback Testing (No Hardware Required)

Connect RX and TX pins together on your UART device:

```bash
# Terminal 1: Run program in loopback mode
sudo ./uart_comm /dev/ttyS0 115200

# At the prompt, type text
> Hello UART
  Sent: Hello UART
  Echo: Hello UART
```

### 2. Terminal Emulator Pairing

```bash
# Terminal 1: Run the UART program
sudo ./uart_comm /dev/ttyS0 115200

# Terminal 2: Connect with minicom or picocom
sudo minicom -D /dev/ttyS0 -b 115200

# Data sent in Terminal 1 appears in Terminal 2
```

### 3. Testing with Virtual Serial Ports

```bash
# Create virtual serial port pair (socat)
socat -d -d pty,raw,echo=0 pty,raw,echo=0
# This creates /dev/pts/X and /dev/pts/Y

# Terminal 1: Connect to first port
sudo ./uart_comm /dev/pts/1 115200

# Terminal 2: Connect to second port
sudo minicom -D /dev/pts/2 -b 115200
```

---

## Code Highlights - Recursion & Iteration

### Iteration in Error Handling

The program uses **iteration** when validating multiple UART parameters:

```c
/* ITERATION PATTERN: Validate each configuration parameter */
switch (data_bits) {
    case 5: tio.c_cflag |= CS5; break;
    case 6: tio.c_cflag |= CS6; break;
    case 7: tio.c_cflag |= CS7; break;
    case 8: tio.c_cflag |= CS8; break;
    default: return -1;  /* Iteration terminator */
}
```

### Non-Blocking I/O Loop

The interactive mode uses **iteration** to repeatedly read user input:

```c
/* ITERATION PATTERN: Main event loop */
while (1) {
    printf("> ");
    if (fgets(tx_buffer, sizeof(tx_buffer), stdin) == NULL) {
        break;  /* Iteration terminator */
    }
    
    if (strncmp(tx_buffer, "quit", 4) == 0) {
        break;  /* Iteration terminator */
    }
    
    /* ... transmit and receive ... */
}
```

---

## System Calls Used

| System Call | Purpose |
|------------|---------|
| `open()` | Open UART device file |
| `close()` | Close UART device |
| `read()` | Read data from UART |
| `write()` | Write data to UART |
| `tcgetattr()` | Get terminal attributes |
| `tcsetattr()` | Set terminal attributes |
| `cfsetispeed()` | Set input baud rate |
| `cfsetospeed()` | Set output baud rate |
| `tcflush()` | Flush UART buffers |
| `tcdrain()` | Wait for transmission complete |
| `select()` | Wait for I/O with timeout |
| `perror()` | Print error messages |

---

## Common Issues and Solutions

### Issue: Device Not Found

```bash
# Check available UART devices
ls -l /dev/tty*

# Common devices:
# /dev/ttyS0, /dev/ttyS1 - Built-in serial ports
# /dev/ttyUSB0, /dev/ttyUSB1 - USB-to-Serial adapters
# /dev/ttyACM0 - Arduino and similar devices
```

### Issue: Permission Denied

```bash
# Solution 1: Use sudo
sudo ./uart_comm /dev/ttyS0 115200

# Solution 2: Add user to dialout group
sudo usermod -a -G dialout $USER
newgrp dialout
```

### Issue: Timeout - No Response

**Possible causes:**
- Device not configured correctly
- No data being transmitted
- Baud rate mismatch
- RX/TX wires not connected

**Solution:**
1. Verify loopback connection (TX to RX)
2. Check baud rate matches device
3. Use terminal emulator to verify device

### Issue: Garbage Characters in Output

**Possible causes:**
- Baud rate mismatch between devices
- Parity mismatch
- Data bits configuration error

**Solution:**
1. Verify both devices use same baud rate
2. Check parity setting (None by default)
3. Ensure 8 data bits (default)

---

## Learning Outcomes

After studying and running this program, you'll understand:

1. **Terminal I/O Control** - How the termios API controls serial devices
2. **UART Configuration** - Baud rates, parity, stop bits, and data bits
3. **Non-Blocking I/O** - Using select() for efficient I/O multiplexing
4. **Error Handling** - Robust error detection and user-friendly messages
5. **System Programming** - Low-level device file operations in Linux
6. **Embedded Communication** - Practical serial communication in firmware

---

## RISC-V M-Mode Firmware Context

This program is relevant for RISC-V development because:

- **M-Mode Firmware** often uses UART for debugging and console I/O
- **Bootloaders** need to configure UART for output
- **RISC-V Boards** (like SiFive HiFive) communicate via UART
- **Hardware Validation** requires reliable serial communication
- **Embedded Linux** on RISC-V platforms use UART for console

This example demonstrates the Linux side of UART communication, complementing M-Mode firmware development.

---

## GitHub Repository

This project is available at:
**https://github.com/sadat12323r5/RISC-V_High_Precision_Code_Base_broadening_challenge**

### Push to GitHub

```bash
cd uart_communication
git add .
git commit -m "Add UART communication program with termios configuration"
git push origin main
```

---

## References

- **POSIX Termios API**: `man termios`
- **Serial Programming Guide**: https://tldp.org/HOWTO/Serial-Programming-HOWTO/
- **Linux Device Files**: `man tty`
- **select() System Call**: `man select`
- **UART Fundamentals**: https://en.wikipedia.org/wiki/Universal_asynchronous_receiver-transmitter

---

## License & Attribution

This code is provided as an educational example for the RISC-V High Precision Code Base project.

**Author**: RISC-V Code Base  
**Date**: May 2026  
**Challenge**: RISC-V ACT Framework Enablement and M-Mode Firmware Validation

---

## Summary

This UART communication program demonstrates:

✓ **Proper UART Configuration** using termios API  
✓ **Non-Blocking I/O** with select() timeout  
✓ **Comprehensive Error Handling** for device and I/O errors  
✓ **Clear Code Comments** explaining each section  
✓ **Build and Run Instructions** with troubleshooting  
✓ **Interactive Communication Mode** for testing  
✓ **System Programming Concepts** applicable to embedded development  

It serves as both a practical tool and a learning resource for Linux system programming and embedded hardware communication.
