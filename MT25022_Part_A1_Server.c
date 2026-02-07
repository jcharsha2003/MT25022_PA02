// MT25022
/*
 * =====================================================================================
 *
 *       Filename:  MT25022_Part_A1_Server.c
 *
 *    Description:  Two-Copy (Baseline) TCP Server Implementation.
 *                  This server uses standard send() for communication.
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
 *   1.  To generate the boilerplate code for a multithreaded TCP server.
 *   2.  To implement the client handling logic in a separate thread.
 *   3.  To structure the data sending loop.
 *   4.  To implement the two-copy mechanism by first serializing data into a
 *       user-space buffer and then calling send().
 *
 *   Prompt for AI:
 *   "Create a multithreaded C TCP server. It should accept a port number from the
 *    command line. For each client, it should spawn a new pthread. In the thread,
 *    repeatedly send a message to the client. The message is a struct with 8
 *    dynamically allocated fields. The total size of the message is a parameter.
 *    To send, first, copy the 8 fields into a single large buffer (user-space copy),
 *    and then use the standard 'send()' call (kernel-space copy). The server
 *    should handle multiple clients concurrently."
 *
 * =====================================================================================
 */

#include "MT25022_Part_A_common.h"

// Thread function to handle a single client.
void *handle_client(void *arg) {
    int client_sock = *(int *)arg;          // Extract socket from heap pointer
    free(arg);                              // Free the malloc'd socket wrapper

    // Message size is received from the client upon connection.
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

    // Calculate the size of each of the 8 fields.
    int field_size = message_size / 8;      // Base size for fields 1..7
    int last_field_size = message_size - (7 * field_size); // Remainder for field8
    if (field_size == 0) {
        LOG_PRINT("Message size too small to split into 8 fields.\n");
        close(client_sock);
        return NULL;
    }
    if (message_size % 8 != 0) {
        // To ensure total size is exactly message_size.
        LOG_PRINT("Warning: message size is not perfectly divisible by 8.\n");
    }

    // Allocate the single buffer for user-space copy (first copy).
    char *send_buffer = (char *)malloc((size_t)message_size);
    if (!send_buffer) die("malloc for send_buffer failed");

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
            should_break = 1;               // Exit on allocation failure
            goto loop_cleanup;              // Free any allocated fields
        }

        // Fill fields with data (same byte pattern for simplicity).
        memset(msg.field1, 'A', (size_t)field_size);
        memset(msg.field2, 'A', (size_t)field_size);
        memset(msg.field3, 'A', (size_t)field_size);
        memset(msg.field4, 'A', (size_t)field_size);
        memset(msg.field5, 'A', (size_t)field_size);
        memset(msg.field6, 'A', (size_t)field_size);
        memset(msg.field7, 'A', (size_t)field_size);
        memset(msg.field8, 'A', (size_t)last_field_size);

        // 2. First Copy (User-space): Consolidate scattered data into one buffer.
        char *p = send_buffer;              // Write pointer into send_buffer
        memcpy(p, msg.field1, (size_t)field_size); p += field_size;
        memcpy(p, msg.field2, (size_t)field_size); p += field_size;
        memcpy(p, msg.field3, (size_t)field_size); p += field_size;
        memcpy(p, msg.field4, (size_t)field_size); p += field_size;
        memcpy(p, msg.field5, (size_t)field_size); p += field_size;
        memcpy(p, msg.field6, (size_t)field_size); p += field_size;
        memcpy(p, msg.field7, (size_t)field_size); p += field_size;
        memcpy(p, msg.field8, (size_t)last_field_size);

        // 3. Second Copy (Kernel-space): Kernel copies data from user buffer to socket buffer.
        if (send_all(client_sock, send_buffer, (size_t)message_size) <= 0) {
            // Client likely disconnected or error occurred.
            should_break = 1;
            goto loop_cleanup;
        }

        // 4. Free the dynamically allocated fields (one message worth of data).
loop_cleanup:
        free(msg.field1);
        free(msg.field2);
        free(msg.field3);
        free(msg.field4);
        free(msg.field5);
        free(msg.field6);
        free(msg.field7);
        free(msg.field8);

        // Exit loop if send failed.
        if (should_break) break;
    }

    // Cleanup for this client.
    close(client_sock);                     // Close socket
    LOG_PRINT("Client disconnected.\n");
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {                                          // Expect exactly one argument
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);        // Print proper usage
        exit(1);                                               // Exit with error code
    }

    int port = atoi(argv[1]);                                 // Convert port string to int
    int server_sock, client_sock;                             // Server and client sockets
    struct sockaddr_in server_addr, client_addr;              // Address structures
    socklen_t client_len = sizeof(client_addr);               // Length of client address

    // Create a TCP socket.
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) die("socket creation failed");

    // Allow quick reuse of the same port.
    int opt = 1;
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        die("setsockopt failed");
    }

    // Prepare the sockaddr_in structure.
    server_addr.sin_family = AF_INET;                         // IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY;                 // Bind to all interfaces
    server_addr.sin_port = htons(port);                       // Port in network byte order

    // Bind the socket to the chosen port.
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        die("bind failed");
    }

    // Start listening for incoming connections.
    listen(server_sock, 5);
    LOG_PRINT("Server listening on port %d...\n", port);

    while (1) {                                                // Accept clients forever
        // Accept a new client connection.
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
        if (client_sock < 0) {
            LOG_PERROR("accept failed");
            continue;                                          // Keep accepting other clients
        }

        LOG_PRINT("Connection accepted from %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        // Create a new thread for each client.
        pthread_t thread_id;                                   // Thread identifier
        int *new_sock = malloc(sizeof(int));                   // Heap-allocate socket copy
        if (!new_sock) {
            LOG_PERROR("malloc failed");
            close(client_sock);
            continue;
        }
        *new_sock = client_sock;                               // Store the client socket

        if (pthread_create(&thread_id, NULL, handle_client, (void *)new_sock) < 0) {
            LOG_PERROR("could not create thread");
            free(new_sock);
        }

        // Detach the thread so we don't need to join it later.
        pthread_detach(thread_id);
    }

    close(server_sock);                                        // Close server socket (unreachable)
    return 0;
}
