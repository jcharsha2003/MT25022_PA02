// MT25022
/*
 * =====================================================================================
 *
 *       Filename:  MT25022_Part_A3_Server.c
 *
 *    Description:  Zero-Copy TCP Server Implementation.
 *                  This server uses sendmsg() with MSG_ZEROCOPY.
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
 *   1.  To adapt the One-Copy server into a Zero-Copy version.
 *   2.  To implement the zero-copy sending logic by adding the 'MSG_ZEROCOPY'
 *       flag to the 'sendmsg()' call.
 *   3.  To implement the completion notification mechanism, which is required
 *       for safe buffer reuse with MSG_ZEROCOPY. This involves polling the
 *       socket's error queue using 'recvmsg()' with 'MSG_ERRQUEUE'.
 *
 *   Prompt for AI:
 *   "Modify the one-copy C server to create a zero-copy version. Use the same
 *    'sendmsg' with 'iovec' setup, but add the 'MSG_ZEROCOPY' flag to the call.
 *    Crucially, after sending, implement the required completion notification
 *    logic. This should be a loop that calls 'recvmsg' on the socket with the
 *    'MSG_ERRQUEUE' flag to wait for the kernel to signal that it has finished
 *    using the buffer. Explain why this notification step is necessary."
 *
 * =====================================================================================
 */
#define _GNU_SOURCE
#include "MT25022_Part_A_common.h"
#include <linux/errqueue.h>
#include <poll.h>

// Wait for a zero-copy completion notification from the socket error queue.
// Returns 0 on success, -1 on error.
static int wait_for_zerocopy_completion(int sock) {
    struct pollfd pfd;                                         // poll() structure
    pfd.fd = sock;                                             // Socket to poll
    pfd.events = POLLERR;                                      // Error queue readiness

    while (1) {
        int pr = poll(&pfd, 1, -1);                            // Block until POLLERR
        if (pr < 0) {
            if (errno == EINTR) continue;                      // Retry on interrupt
            return -1;                                         // Fatal poll error
        }

        if (!(pfd.revents & POLLERR)) {                        // Spurious wakeup
            continue;
        }

        struct msghdr completion_msg = {0};                    // Error queue message
        char control[CMSG_SPACE(sizeof(struct sock_extended_err))];
        memset(control, 0, sizeof(control));                   // Clear control buffer
        completion_msg.msg_control = control;                  // Attach control buffer
        completion_msg.msg_controllen = sizeof(control);

        int ret = recvmsg(sock, &completion_msg, MSG_ERRQUEUE);
        if (ret < 0) {
            if (errno == EAGAIN || errno == EINTR) continue;   // Retry if not ready
            return -1;                                         // Fatal recvmsg error
        }

        // Parse control messages for zero-copy completion.
        for (struct cmsghdr *cm = CMSG_FIRSTHDR(&completion_msg);
             cm != NULL;
             cm = CMSG_NXTHDR(&completion_msg, cm)) {
            if (cm->cmsg_level == SOL_IP && cm->cmsg_type == IP_RECVERR) {
                struct sock_extended_err *err = (struct sock_extended_err *)CMSG_DATA(cm);
                if (err && err->ee_errno == 0 &&
                    err->ee_origin == SO_EE_ORIGIN_ZEROCOPY) {
                    return 0;                                  // Completion received
                }
            }
        }
        // If we didn't get a zero-copy completion, keep waiting.
    }
}

// Thread function to handle a single client.
void *handle_client(void *arg) {
    int client_sock = *(int *)arg;          // Extract socket from heap pointer
    free(arg);                              // Free the malloc'd socket wrapper

    // Enable MSG_ZEROCOPY on the socket (best-effort).
    int zc_opt = 1;
    int zerocopy_enabled = 1;               // Flag to track zero-copy support
    if (setsockopt(client_sock, SOL_SOCKET, SO_ZEROCOPY, &zc_opt, sizeof(zc_opt)) < 0) {
        LOG_PERROR("setsockopt SO_ZEROCOPY failed");
        zerocopy_enabled = 0;               // Fallback to one-copy behavior
    }

    int message_size = 0;                   // Size of the fixed message (bytes)
    if (recv_all(client_sock, &message_size, sizeof(message_size)) <= 0) {
        LOG_PRINT("Failed to receive message size from client.\n");
        close(client_sock);
        return NULL;
    }
    message_size = ntohl(message_size);     // Convert from network byte order

    // Validate message size before proceeding.
    if (message_size <= 0) {
        LOG_PRINT("Invalid message size received: %d\n", message_size);
        close(client_sock);
        return NULL;
    }

    int field_size = message_size / 8;      // Base size for fields 1..7
    int last_field_size = message_size - (7 * field_size); // Remainder for field8
    if (field_size == 0) {
        LOG_PRINT("Message size too small to split into 8 fields.\n");
        close(client_sock);
        return NULL;
    }

    // Loop to continuously send fixed-size messages.
    while (1) {
        data_message msg = {0};             // Zero-initialize pointers
        int should_break = 0;               // Control flag for exiting loop

        // Allocate each dynamic field on the heap.
        msg.field1 = (char *)malloc((size_t)field_size);
        msg.field2 = (char *)malloc((size_t)field_size);
        msg.field3 = (char *)malloc((size_t)field_size);
        msg.field4 = (char *)malloc((size_t)field_size);
        msg.field5 = (char *)malloc((size_t)field_size);
        msg.field6 = (char *)malloc((size_t)field_size);
        msg.field7 = (char *)malloc((size_t)field_size);
        msg.field8 = (char *)malloc((size_t)last_field_size);

        // Validate allocations.
        if (!msg.field1 || !msg.field2 || !msg.field3 || !msg.field4 ||
            !msg.field5 || !msg.field6 || !msg.field7 || !msg.field8) {
            LOG_PRINT("Memory allocation failed for message fields.\n");
            should_break = 1;
            goto loop_cleanup;
        }

        // Fill fields with data (same byte pattern for simplicity).
        memset(msg.field1, 'C', (size_t)field_size);
        memset(msg.field2, 'C', (size_t)field_size);
        memset(msg.field3, 'C', (size_t)field_size);
        memset(msg.field4, 'C', (size_t)field_size);
        memset(msg.field5, 'C', (size_t)field_size);
        memset(msg.field6, 'C', (size_t)field_size);
        memset(msg.field7, 'C', (size_t)field_size);
        memset(msg.field8, 'C', (size_t)last_field_size);

        // Set up scatter/gather array (iovec) - NO user-space copy.
        struct iovec iov[8];
        iov[0].iov_base = msg.field1; iov[0].iov_len = (size_t)field_size;
        iov[1].iov_base = msg.field2; iov[1].iov_len = (size_t)field_size;
        iov[2].iov_base = msg.field3; iov[2].iov_len = (size_t)field_size;
        iov[3].iov_base = msg.field4; iov[3].iov_len = (size_t)field_size;
        iov[4].iov_base = msg.field5; iov[4].iov_len = (size_t)field_size;
        iov[5].iov_base = msg.field6; iov[5].iov_len = (size_t)field_size;
        iov[6].iov_base = msg.field7; iov[6].iov_len = (size_t)field_size;
        iov[7].iov_base = msg.field8; iov[7].iov_len = (size_t)last_field_size;

        // Zero-Copy Send: Pass buffer references to the kernel.
        int flags = zerocopy_enabled ? MSG_ZEROCOPY : 0;
        if (sendmsg_all(client_sock, iov, 8, flags) <= 0) {
            // If zero-copy isn't supported, fall back to one-copy sendmsg.
            if (zerocopy_enabled &&
                (errno == EOPNOTSUPP || errno == ENOTSUP || errno == EINVAL || errno == ENOSYS)) {
                zerocopy_enabled = 0;
                LOG_PRINT("MSG_ZEROCOPY not supported, falling back to one-copy sendmsg.\n");

                // Rebuild iovec (sendmsg_all may have modified it).
                iov[0].iov_base = msg.field1; iov[0].iov_len = (size_t)field_size;
                iov[1].iov_base = msg.field2; iov[1].iov_len = (size_t)field_size;
                iov[2].iov_base = msg.field3; iov[2].iov_len = (size_t)field_size;
                iov[3].iov_base = msg.field4; iov[3].iov_len = (size_t)field_size;
                iov[4].iov_base = msg.field5; iov[4].iov_len = (size_t)field_size;
                iov[5].iov_base = msg.field6; iov[5].iov_len = (size_t)field_size;
                iov[6].iov_base = msg.field7; iov[6].iov_len = (size_t)field_size;
                iov[7].iov_base = msg.field8; iov[7].iov_len = (size_t)last_field_size;

                if (sendmsg_all(client_sock, iov, 8, 0) <= 0) {
                    should_break = 1;
                    goto loop_cleanup;
                }
            } else {
                should_break = 1;
                goto loop_cleanup;
            }
        }

        // Completion Notification: Wait for kernel to finish using the buffer.
        if (zerocopy_enabled) {
            if (wait_for_zerocopy_completion(client_sock) < 0) {
                should_break = 1;
                goto loop_cleanup;
            }
        }

        // Cleanup is now safe.
loop_cleanup:
        free(msg.field1); free(msg.field2); free(msg.field3); free(msg.field4);
        free(msg.field5); free(msg.field6); free(msg.field7); free(msg.field8);

        if (should_break) break;
    }

    close(client_sock);                     // Close socket
    LOG_PRINT("Client disconnected.\n");
    return NULL;
}


int main(int argc, char *argv[]) {
    if (argc != 2) {                                        // Expect exactly one argument
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    int port = atoi(argv[1]);                               // Convert port string to int
    int server_sock, client_sock;                           // Server and client sockets
    struct sockaddr_in server_addr, client_addr;            // Address structures
    socklen_t client_len = sizeof(client_addr);             // Length of client address

    server_sock = socket(AF_INET, SOCK_STREAM, 0);           // Create TCP socket
    if (server_sock < 0) die("socket creation failed");

    int opt = 1;                                             // Enable address reuse
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        die("setsockopt failed");
    }

    server_addr.sin_family = AF_INET;                       // IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY;               // Bind to all interfaces
    server_addr.sin_port = htons(port);                     // Port in network byte order

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        die("bind failed");
    }

    listen(server_sock, 5);                                 // Start listening
    LOG_PRINT("Zero-Copy Server listening on port %d...\n", port);

    while (1) {                                              // Accept clients forever
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
        if (client_sock < 0) {
            LOG_PERROR("accept failed");
            continue;
        }

        LOG_PRINT("Connection accepted from %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        pthread_t thread_id;                                 // Thread identifier
        int *new_sock = malloc(sizeof(int));                 // Heap-allocate socket copy
        if (!new_sock) {
            LOG_PERROR("malloc failed");
            close(client_sock);
            continue;
        }
        *new_sock = client_sock;                             // Store the client socket

        if (pthread_create(&thread_id, NULL, handle_client, (void *)new_sock) < 0) {
            LOG_PERROR("could not create thread");
            free(new_sock);
        }
        pthread_detach(thread_id);                           // Detach thread (no join needed)
    }

    close(server_sock);                                      // Close server socket (unreachable)
    return 0;
}
