// MT25022
/*
 * =====================================================================================
 *
 *       Filename:  MT25022_Part_A_common.h
 *
 *    Description:  Common header file for Part A implementations.
 *                  Contains shared structures, includes, and utility functions.
 *
 * =====================================================================================
 */

/*
 * =====================================================================================
 *
 *       AI USAGE DECLARATION
 *
 *   This file was created with the assistance of an AI tool.
 *   The AI was used for the following purposes:
 *   1.  To generate the basic structure of the header file.
 *   2.  To define the data_message struct as per the assignment requirements.
 *   3.  To provide a standard 'die' utility function for error handling.
 *
 *   Prompt for AI:
 *   "Create a common C header file for a multithreaded client-server application.
 *    The file should include standard libraries for socket programming, pthreads,
 *    and I/O. It needs to define a struct 'data_message' containing 8 character
 *    pointers (char *field1, *field2, ...). Also, include a 'die(char *s)'
 *    function that prints an error message and exits."
 *
 * =====================================================================================
 */

#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>      // printf, perror
#include <stdlib.h>     // malloc, free, atoi, exit
#include <string.h>     // memset, memcpy
#include <unistd.h>     // close
#include <sys/socket.h> // socket APIs
#include <netinet/in.h> // sockaddr_in, htons/ntohs
#include <arpa/inet.h>  // inet_pton, inet_ntoa
#include <pthread.h>    // pthreads
#include <time.h>       // clock_gettime
#include <errno.h>      // errno
#include <sys/uio.h>    // struct iovec
#include <signal.h>     // signal, SIGPIPE

/*
 * SILENT_MODE: When defined at compile time (-DSILENT_MODE), suppress all
 * debug output except the SUMMARY line which is required for parsing.
 */
#ifdef SILENT_MODE
    #define LOG_PRINT(...)       ((void)0)
    #define LOG_PERROR(s)        ((void)0)
#else
    #define LOG_PRINT(...)       printf(__VA_ARGS__)
    #define LOG_PERROR(s)        perror(s)
#endif

// SUMMARY_PRINT always prints (required for experiment script parsing).
#define SUMMARY_PRINT(...)   printf(__VA_ARGS__)

// A simple utility function to handle errors and exit the program.
static inline void die(const char *s) {
    perror(s);  // Print the error associated with errno
    exit(1);    // Terminate the program with a non-zero status
}

// Send exactly 'len' bytes on a TCP socket (handles partial sends and EINTR).
static inline ssize_t send_all(int sock, const void *buf, size_t len) {
    size_t total = 0;                       // Total bytes sent so far
    const char *p = (const char *)buf;      // Byte pointer for arithmetic
    while (total < len) {                   // Loop until we send everything
        ssize_t n = send(sock, p + total, len - total, MSG_NOSIGNAL);
        if (n < 0) {                        // Error path
            if (errno == EINTR) continue;   // Retry on interrupt
            return -1;                      // Caller handles error
        }
        if (n == 0) {                       // Connection closed unexpectedly
            return 0;
        }
        total += (size_t)n;                 // Advance sent counter
    }
    return (ssize_t)total;                  // Return total bytes sent
}

// Receive exactly 'len' bytes from a TCP socket (handles partial reads and EINTR).
static inline ssize_t recv_all(int sock, void *buf, size_t len) {
    size_t total = 0;                       // Total bytes received so far
    char *p = (char *)buf;                  // Byte pointer for arithmetic
    while (total < len) {                   // Loop until we receive everything
        ssize_t n = recv(sock, p + total, len - total, 0);
        if (n < 0) {                        // Error path
            if (errno == EINTR) continue;   // Retry on interrupt
            return -1;                      // Caller handles error
        }
        if (n == 0) {                       // Peer closed connection
            return 0;
        }
        total += (size_t)n;                 // Advance received counter
    }
    return (ssize_t)total;                  // Return total bytes received
}

// Send all data described by an iovec array using sendmsg (handles partial sends).
static inline ssize_t sendmsg_all(int sock, struct iovec *iov, int iovcnt, int flags) {
    ssize_t total = 0;                      // Total bytes sent so far
    int i = 0;                              // Current iovec index
    size_t offset = 0;                      // Offset into current iovec

    while (i < iovcnt) {                    // Continue until all iovecs are sent
        if (offset > 0) {                   // If we had a partial send
            iov[i].iov_base = (char *)iov[i].iov_base + offset;
            iov[i].iov_len -= offset;
            offset = 0;
        }

        struct msghdr msg = {0};            // Message header for sendmsg
        msg.msg_iov = &iov[i];              // Point to remaining iovecs
        msg.msg_iovlen = (size_t)(iovcnt - i);

        ssize_t n = sendmsg(sock, &msg, flags | MSG_NOSIGNAL);
        if (n < 0) {                        // Error path
            if (errno == EINTR) continue;   // Retry on interrupt
            return -1;                      // Caller handles error
        }
        if (n == 0) {                       // Connection closed unexpectedly
            return 0;
        }

        total += n;                         // Accumulate total bytes sent

        ssize_t remaining = n;              // Advance through iovecs by 'n'
        while (remaining > 0 && i < iovcnt) {
            if ((size_t)remaining >= iov[i].iov_len) {
                remaining -= (ssize_t)iov[i].iov_len;
                i++;                        // Move to next iovec
            } else {
                offset = (size_t)remaining; // Partial progress in current iovec
                remaining = 0;
            }
        }
    }
    return total;                           // Return total bytes sent
}

// The message structure with 8 dynamically allocated string fields.
// The total size of the data in these fields will equal the message size.
typedef struct {
    char *field1;
    char *field2;
    char *field3;
    char *field4;
    char *field5;
    char *field6;
    char *field7;
    char *field8;
} data_message;

// Aggregate stats collected across all client threads.
typedef struct client_agg_stats {
    pthread_mutex_t lock;      // Protects shared counters below
    long long total_bytes;     // Total bytes received across all threads
    long long total_msgs;      // Total messages received across all threads
    double max_duration;       // Longest thread duration (seconds)
} client_agg_stats;

// Structure to pass arguments to client threads.
typedef struct {
    char *server_ip;
    int port;
    int message_size;
    int duration;
    client_agg_stats *stats;   // Pointer to shared aggregate stats
} client_thread_args;


#endif // COMMON_H
