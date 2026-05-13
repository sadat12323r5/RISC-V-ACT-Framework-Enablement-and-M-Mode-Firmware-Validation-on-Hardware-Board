/*
 * ============================================================================
 * UART Communication Program - RISC-V M-Mode Firmware Validation Challenge
 * ============================================================================
 * 
 * Description:
 *   This program demonstrates UART interface initialization and configuration
 *   on Linux using the termios API. It provides a complete example of:
 *   - UART parameter configuration (baud rate, parity, stop bits, etc.)
 *   - Non-blocking I/O with timeout-based reception using select()
 *   - Robust error handling for hardware and system errors
 *   - Test transmission and echo functionality
 * 
 * Usage:
 *   ./uart_comm [device] [baud_rate]
 *   ./uart_comm /dev/ttyS0 115200
 *   ./uart_comm /dev/ttyUSB0 9600
 * 
 * Author: RISC-V Code Base
 * Date: May 2026
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/time.h>

/* Maximum buffer size for UART communication */
#define BUFFER_SIZE 256

/* Timeout value for select() in seconds */
#define RX_TIMEOUT 5

/*
 * ==========================================================================
 * UTILITY: get_baud_rate
 * ==========================================================================
 * Purpose: Convert numeric baud rate to termios speed_t constant
 * 
 * Parameters:
 *   baud - Numeric baud rate (e.g., 9600, 115200)
 * 
 * Returns: Corresponding speed_t constant (B9600, B115200, etc.)
 *          or (speed_t)-1 if baud rate is not supported
 * ==========================================================================
 */
static speed_t get_baud_rate(int baud)
{
    switch (baud) {
        case 9600:
            return B9600;
        case 19200:
            return B19200;
        case 38400:
            return B38400;
        case 57600:
            return B57600;
        case 115200:
            return B115200;
#ifdef B230400
        case 230400:
            return B230400;
#endif
#ifdef B460800
        case 460800:
            return B460800;
#endif
#ifdef B921600
        case 921600:
            return B921600;
#endif
        default:
            return (speed_t)-1;
    }
}

/*
 * ==========================================================================
 * FUNCTION: configure_uart
 * ==========================================================================
 * Purpose: Configure UART port with specified parameters
 * 
 * Parameters:
 *   fd           - File descriptor of the UART device
 *   baud_rate    - Desired baud rate (e.g., B9600, B115200)
 *   data_bits    - Number of data bits (5, 6, 7, or 8)
 *   parity       - Parity setting (0=none, 1=odd, 2=even)
 *   stop_bits    - Number of stop bits (1 or 2)
 * 
 * Returns: 0 on success, -1 on error
 * 
 * Configuration Steps:
 *   1. Get current terminal settings
 *   2. Configure input/output flags
 *   3. Set baud rate (input and output)
 *   4. Set data bits, parity, and stop bits
 *   5. Apply settings to UART device
 * ==========================================================================
 */
int configure_uart(int fd, speed_t baud_rate, int data_bits, int parity, int stop_bits)
{
    struct termios tio;
    
    /* ===== STEP 1: Get current terminal settings ===== */
    if (tcgetattr(fd, &tio) < 0) {
        perror("tcgetattr failed");
        return -1;
    }
    
    /* ===== STEP 2: Configure input/output flags ===== */
    /* 
     * CLOCAL   - Ignore modem control lines
     * CREAD    - Enable receiver
     * ICANON   - Disable canonical mode (raw mode)
     * ECHO/ECHOE - Disable echo
     */
    tio.c_cflag |= (CLOCAL | CREAD);
    tio.c_cflag &= ~PARENB;  /* Clear parity bit initially */
    tio.c_lflag &= ~(ICANON | ECHO | ECHOE);
    tio.c_iflag &= ~(IXON | IXOFF);  /* Disable software flow control */
    
    /* ===== STEP 3: Set baud rate ===== */
    if (cfsetispeed(&tio, baud_rate) < 0) {
        perror("cfsetispeed failed");
        return -1;
    }
    if (cfsetospeed(&tio, baud_rate) < 0) {
        perror("cfsetospeed failed");
        return -1;
    }
    
    /* ===== STEP 4: Configure data bits ===== */
    tio.c_cflag &= ~CSIZE;  /* Clear data bits field */
    switch (data_bits) {
        case 5:
            tio.c_cflag |= CS5;
            break;
        case 6:
            tio.c_cflag |= CS6;
            break;
        case 7:
            tio.c_cflag |= CS7;
            break;
        case 8:
            tio.c_cflag |= CS8;
            break;
        default:
            fprintf(stderr, "Invalid data bits: %d (must be 5-8)\n", data_bits);
            return -1;
    }
    
    /* ===== STEP 5: Configure parity ===== */
    switch (parity) {
        case 0:  /* No parity */
            tio.c_cflag &= ~PARENB;
            break;
        case 1:  /* Odd parity */
            tio.c_cflag |= PARENB;
            tio.c_cflag |= PARODD;
            break;
        case 2:  /* Even parity */
            tio.c_cflag |= PARENB;
            tio.c_cflag &= ~PARODD;
            break;
        default:
            fprintf(stderr, "Invalid parity: %d (0=none, 1=odd, 2=even)\n", parity);
            return -1;
    }
    
    /* ===== STEP 6: Configure stop bits ===== */
    if (stop_bits == 1) {
        tio.c_cflag &= ~CSTOPB;  /* 1 stop bit */
    } else if (stop_bits == 2) {
        tio.c_cflag |= CSTOPB;   /* 2 stop bits */
    } else {
        fprintf(stderr, "Invalid stop bits: %d (must be 1 or 2)\n", stop_bits);
        return -1;
    }
    
    /* ===== STEP 7: Set timeouts for non-blocking read ===== */
    tio.c_cc[VMIN]  = 0;     /* Non-blocking read */
    tio.c_cc[VTIME] = 0;     /* No timeout for individual characters */
    
    /* ===== STEP 8: Apply settings to UART device ===== */
    if (tcsetattr(fd, TCSANOW, &tio) < 0) {
        perror("tcsetattr failed");
        return -1;
    }
    
    /* Flush any pending data */
    if (tcflush(fd, TCIOFLUSH) < 0) {
        perror("tcflush failed");
        return -1;
    }
    
    return 0;
}

/*
 * ==========================================================================
 * FUNCTION: transmit_data
 * ==========================================================================
 * Purpose: Transmit data over UART with error checking
 * 
 * Parameters:
 *   fd   - File descriptor of UART device
 *   data - Pointer to data buffer
 *   len  - Number of bytes to transmit
 * 
 * Returns: Number of bytes written, -1 on error
 * ==========================================================================
 */
int transmit_data(int fd, const char *data, size_t len)
{
    ssize_t bytes_written = write(fd, data, len);
    
    if (bytes_written < 0) {
        perror("write failed");
        return -1;
    }
    
    /* Flush output buffer to ensure data is sent */
    if (tcdrain(fd) < 0) {
        perror("tcdrain failed");
        return -1;
    }
    
    return bytes_written;
}

/*
 * ==========================================================================
 * FUNCTION: receive_data_with_timeout
 * ==========================================================================
 * Purpose: Receive data from UART with timeout using select()
 * 
 * This function demonstrates non-blocking I/O by using select() to wait
 * for data with a timeout. This is more efficient than blocking reads
 * for real-time applications.
 * 
 * Parameters:
 *   fd       - File descriptor of UART device
 *   buffer   - Buffer to store received data
 *   buf_size - Maximum number of bytes to read
 *   timeout  - Timeout in seconds
 * 
 * Returns: Number of bytes read (0 if timeout), -1 on error
 * 
 * The select() function:
 *   - Monitors file descriptor for readability
 *   - Returns when data is available or timeout occurs
 *   - Allows checking multiple file descriptors
 *   - More portable than poll() across Unix systems
 * ==========================================================================
 */
int receive_data_with_timeout(int fd, char *buffer, size_t buf_size, int timeout)
{
    fd_set readfds;
    struct timeval tv;
    int select_result;
    ssize_t bytes_read;
    
    /* ===== Initialize file descriptor set ===== */
    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);
    
    /* ===== Set timeout value ===== */
    tv.tv_sec = timeout;
    tv.tv_usec = 0;
    
    /* 
     * ===== Call select() to wait for data ===== 
     * select() returns:
     *   > 0 : Number of ready file descriptors (data available)
     *   = 0 : Timeout occurred, no data available
     *   < 0 : Error occurred
     */
    select_result = select(fd + 1, &readfds, NULL, NULL, &tv);
    
    if (select_result < 0) {
        perror("select failed");
        return -1;
    }
    
    if (select_result == 0) {
        /* Timeout occurred, no data received */
        printf("[TIMEOUT] No data received within %d seconds\n", timeout);
        return 0;
    }
    
    /* ===== Data is available, read it ===== */
    bytes_read = read(fd, buffer, buf_size - 1);
    
    if (bytes_read < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            /* No data available (shouldn't happen after select) */
            return 0;
        }
        perror("read failed");
        return -1;
    }
    
    /* Null-terminate the received data */
    buffer[bytes_read] = '\0';
    
    return bytes_read;
}

/*
 * ==========================================================================
 * FUNCTION: print_uart_config
 * ==========================================================================
 * Purpose: Display current UART configuration parameters
 * 
 * Parameters:
 *   fd        - File descriptor of UART device
 *   device    - Device path name
 *   baud_rate - Configured baud rate
 * ==========================================================================
 */
void print_uart_config(int fd, const char *device, speed_t baud_rate)
{
    struct termios tio;
    const char *baud_str = "Unknown";
    const char *bits_str = "Unknown";
    const char *parity_str = "Unknown";
    const char *stop_str = "Unknown";
    
    if (tcgetattr(fd, &tio) < 0) {
        return;
    }
    
    /* Determine baud rate string */
    switch (baud_rate) {
        case B9600:   baud_str = "9600"; break;
        case B19200:  baud_str = "19200"; break;
        case B38400:  baud_str = "38400"; break;
        case B57600:  baud_str = "57600"; break;
        case B115200: baud_str = "115200"; break;
        default: break;
    }
    
    /* Determine data bits */
    switch (tio.c_cflag & CSIZE) {
        case CS5: bits_str = "5"; break;
        case CS6: bits_str = "6"; break;
        case CS7: bits_str = "7"; break;
        case CS8: bits_str = "8"; break;
        default: break;
    }
    
    /* Determine parity */
    if ((tio.c_cflag & PARENB) == 0) {
        parity_str = "None";
    } else if (tio.c_cflag & PARODD) {
        parity_str = "Odd";
    } else {
        parity_str = "Even";
    }
    
    /* Determine stop bits */
    stop_str = (tio.c_cflag & CSTOPB) ? "2" : "1";
    
    printf("\n========== UART Configuration ==========\n");
    printf("Device:    %s\n", device);
    printf("Baud Rate: %s bps\n", baud_str);
    printf("Data Bits: %s\n", bits_str);
    printf("Parity:    %s\n", parity_str);
    printf("Stop Bits: %s\n", stop_str);
    printf("=========================================\n\n");
}

/*
 * ==========================================================================
 * FUNCTION: main
 * ==========================================================================
 * Main program entry point demonstrating UART communication
 * ==========================================================================
 */
int main(int argc, char *argv[])
{
    const char *device = "/dev/ttyS0";  /* Default UART device */
    speed_t baud_rate = B115200;        /* Default baud rate */
    int fd;
    char tx_buffer[BUFFER_SIZE];
    char rx_buffer[BUFFER_SIZE];
    int bytes_rx;
    
    /* ===== Parse command-line arguments ===== */
    if (argc > 1) {
        device = argv[1];
    }
    
    if (argc > 2) {
        int requested_baud = atoi(argv[2]);
        baud_rate = get_baud_rate(requested_baud);
        if (baud_rate == (speed_t)-1) {
            fprintf(stderr, "Error: Unsupported baud rate: %d\n", requested_baud);
            return EXIT_FAILURE;
        }
    }
    
    /* ===== Open UART device ===== */
    printf("Opening UART device: %s\n", device);
    fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    
    if (fd < 0) {
        /* Provide helpful error messages based on errno */
        if (errno == EACCES) {
            fprintf(stderr, "Error: Permission denied. Try: sudo %s %s %s\n", 
                    argv[0], device, argc > 2 ? argv[2] : "115200");
        } else if (errno == ENOENT) {
            fprintf(stderr, "Error: Device not found: %s\n", device);
            fprintf(stderr, "Available UART devices: /dev/ttyS* or /dev/ttyUSB*\n");
        } else {
            perror("open failed");
        }
        return EXIT_FAILURE;
    }
    
    printf("✓ Device opened successfully (fd=%d)\n\n", fd);
    
    /* ===== Configure UART parameters ===== */
    if (configure_uart(fd, baud_rate, 8, 0, 1) < 0) {
        fprintf(stderr, "Failed to configure UART\n");
        close(fd);
        return EXIT_FAILURE;
    }
    
    printf("✓ UART configured successfully\n");
    print_uart_config(fd, device, baud_rate);
    
    /* ===== Test transmission ===== */
    printf("Transmitting test message...\n");
    snprintf(tx_buffer, sizeof(tx_buffer), 
             "RISC-V UART Test - Hello from Linux!\r\n");
    
    if (transmit_data(fd, tx_buffer, strlen(tx_buffer)) < 0) {
        fprintf(stderr, "Failed to transmit data\n");
        close(fd);
        return EXIT_FAILURE;
    }
    
    printf("✓ Transmitted: %s\n", tx_buffer);
    
    /* ===== Wait for response with timeout ===== */
    printf("\nWaiting for response (timeout: %d seconds)...\n", RX_TIMEOUT);
    bytes_rx = receive_data_with_timeout(fd, rx_buffer, sizeof(rx_buffer), RX_TIMEOUT);
    
    if (bytes_rx > 0) {
        printf("✓ Data received (%d bytes):\n", bytes_rx);
        printf("   [%s]\n", rx_buffer);
    } else if (bytes_rx == 0) {
        printf("⚠ No response received (timeout)\n");
    } else {
        fprintf(stderr, "Error receiving data\n");
    }
    
    /* ===== Interactive mode ===== */
    printf("\n========== Interactive Mode ==========\n");
    printf("Enter text to transmit (or 'quit' to exit):\n");
    
    while (1) {
        printf("> ");
        if (fgets(tx_buffer, sizeof(tx_buffer), stdin) == NULL) {
            break;
        }
        
        /* Check for exit command */
        if (strncmp(tx_buffer, "quit", 4) == 0) {
            break;
        }
        
        /* Replace newline with carriage return + linefeed */
        size_t len = strlen(tx_buffer);
        if (len > 0 && tx_buffer[len - 1] == '\n') {
            tx_buffer[len - 1] = '\r';
            tx_buffer[len] = '\n';
            tx_buffer[len + 1] = '\0';
        }
        
        /* Transmit data */
        if (transmit_data(fd, tx_buffer, strlen(tx_buffer)) > 0) {
            printf("  Sent: %s", tx_buffer);
            
            /* Try to receive echo */
            bytes_rx = receive_data_with_timeout(fd, rx_buffer, sizeof(rx_buffer), 1);
            if (bytes_rx > 0) {
                printf("  Echo: %s\n", rx_buffer);
            }
        }
    }
    
    /* ===== Cleanup ===== */
    printf("\nClosing UART device...\n");
    if (close(fd) < 0) {
        perror("close failed");
        return EXIT_FAILURE;
    }
    
    printf("✓ Program completed successfully\n");
    return EXIT_SUCCESS;
}
