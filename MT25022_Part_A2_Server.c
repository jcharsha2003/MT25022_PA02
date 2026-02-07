// MT25022
/*
 * =====================================================================================
 *
 *       Filename:  MT25022_Part_A2_Server.c
 *
 *    Description:  One-Copy TCP Server Implementation.
 *                  This server uses sendmsg() with iovec to avoid a user-space copy.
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
 *   1.  To adapt the Two-Copy server code into a One-Copy version.
 *   2.  To implement the sending logic using scatter/gather I/O, specifically
 *       by setting up an array of 'struct iovec' and using 'sendmsg()'.
 *   3.  This technique avoids the manual consolidation of data into a single
 *       buffer in user-space, thereby eliminating one copy.
 *
 *   Prompt for AI:
 *   "Modify the previous two-copy C server code to create a one-copy version.
 *    Instead of using memcpy to create a single buffer, use 'sendmsg' with an
 *    'iovec' array (scatter/gather I/O). The server should still create a message
 *    struct with 8 dynamic fields, but the 'iovec' array should point directly
 *    to these fields, and 'sendmsg' should be used to send the data. Explain
 *    how this eliminates the user-space copy."
 *
 * =====================================================================================
 */

#include "MT25022_Part_A_common.h"

// Thread function to handle a single client.
void *handle_client(void *arg) {
    int client_sock = *(int *)arg;          // Extract socket from heap pointer
    free(arg);                              // Free the malloc'd socket wrapper

    int message_size = 0;                   // Size of the fixed message (bytes)
    if (recv_all(client_sock, &message_size, sizeof(message_size)) <= 0) {
        LOG_PRINT("Failed to receive message size from client.\n");
        close(client_sock);                 // Close socket on failure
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
        // 1. Create and populate the message structure.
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
        memset(msg.field1, 'B', (size_t)field_size);
        memset(msg.field2, 'B', (size_t)field_size);
        memset(msg.field3, 'B', (size_t)field_size);
        memset(msg.field4, 'B', (size_t)field_size);
        memset(msg.field5, 'B', (size_t)field_size);
        memset(msg.field6, 'B', (size_t)field_size);
        memset(msg.field7, 'B', (size_t)field_size);
        memset(msg.field8, 'B', (size_t)last_field_size);

        // 2. Set up scatter/gather array (iovec) - NO user-space copy.
        // The iovec structure points directly to our 8 allocated fields.
        struct iovec iov[8];
        iov[0].iov_base = msg.field1; iov[0].iov_len = (size_t)field_size;
        iov[1].iov_base = msg.field2; iov[1].iov_len = (size_t)field_size;
        iov[2].iov_base = msg.field3; iov[2].iov_len = (size_t)field_size;
        iov[3].iov_base = msg.field4; iov[3].iov_len = (size_t)field_size;
        iov[4].iov_base = msg.field5; iov[4].iov_len = (size_t)field_size;
        iov[5].iov_base = msg.field6; iov[5].iov_len = (size_t)field_size;
        iov[6].iov_base = msg.field7; iov[6].iov_len = (size_t)field_size;
        iov[7].iov_base = msg.field8; iov[7].iov_len = (size_t)last_field_size;

        // 3. One Copy (Kernel-space): Kernel gathers data from iovec buffers
        // and copies it into its single kernel-space socket buffer.
        if (sendmsg_all(client_sock, iov, 8, 0) <= 0) {
            should_break = 1;               // Client disconnected or error
            goto loop_cleanup;
        }

        // 4. Free the dynamically allocated fields.
loop_cleanup:
        free(msg.field1);
        free(msg.field2);
        free(msg.field3);
        free(msg.field4);
        free(msg.field5);
        free(msg.field6);
        free(msg.field7);
        free(msg.field8);

        if (should_break) break;            // Exit loop if send failed
    }

    // Cleanup.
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
    LOG_PRINT("One-Copy Server listening on port %d...\n", port);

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
