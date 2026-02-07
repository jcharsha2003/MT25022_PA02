// MT25022
/*
 * =====================================================================================
 *
 *       Filename:  MT25022_Part_A3_Client.c
 *
 *    Description:  Zero-Copy TCP Client Implementation.
 *                  (Note: The client-side code is identical to the Two-Copy client
 *                  as the optimization is on the server's sending logic.)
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
 *   1.  To generate the boilerplate code for a multithreaded TCP client.
 *   2.  To implement the thread function that connects to the server and
 *       receives data for a fixed duration.
 *   3.  To calculate and print basic throughput metrics.
 *
 *   Prompt for AI:
 *   "Create a multithreaded C TCP client. It should take command-line arguments:
 *    server IP, port, message size, thread count, and duration. It should spawn
 *    the specified number of threads. Each thread should connect to the server,
 *    then enter a loop to receive data for the specified duration. After the
 *    loop, each thread should calculate the total bytes received and the throughput,
 *    then print the results."
 *
 * =====================================================================================
 */

#include "MT25022_Part_A_common.h"

// Thread function for a single client instance.
void *client_thread(void *arg) {
    client_thread_args *args = (client_thread_args *)arg;     // Thread arguments

    int sock;                                                 // Client socket
    struct sockaddr_in server_addr;                           // Server address
    char *recv_buffer;                                        // Receive buffer
    long long total_bytes_received = 0;                       // Accumulator (bytes)
    long long total_msgs_received = 0;                        // Accumulator (messages)
    struct timespec start, end;                               // Timing points

    // Create socket.
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) die("socket creation failed");

    // Prepare server address structure.
    server_addr.sin_family = AF_INET;                         // IPv4
    server_addr.sin_port = htons(args->port);                 // Port in network order
    if (inet_pton(AF_INET, args->server_ip, &server_addr.sin_addr) <= 0) {
        die("invalid address or address not supported");
    }

    // Connect to server.
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        die("connect failed");
    }

    // Send message size to the server (so it knows how big to send).
    int net_message_size = htonl(args->message_size);
    if (send_all(sock, &net_message_size, sizeof(net_message_size)) <= 0) {
        die("failed to send message size");
    }

    // Allocate buffer for receiving a full message.
    recv_buffer = (char *)malloc((size_t)args->message_size);
    if (!recv_buffer) die("malloc for recv_buffer failed");

    // Get the start time.
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Loop for the specified duration.
    while (1) {
        clock_gettime(CLOCK_MONOTONIC, &end);                 // Update current time
        double elapsed_seconds = (end.tv_sec - start.tv_sec) +
                                 (end.tv_nsec - start.tv_nsec) / 1e9;
        if (elapsed_seconds >= args->duration) {              // Stop after duration
            break;
        }

        // Receive one full fixed-size message.
        ssize_t bytes_received = recv_all(sock, recv_buffer, (size_t)args->message_size);
        if (bytes_received <= 0) {                            // Server disconnected or error
            break;
        }
        total_bytes_received += bytes_received;               // Update byte counter
        total_msgs_received += 1;                             // Update message counter
    }

    // Get the final end time.
    clock_gettime(CLOCK_MONOTONIC, &end);

    // Calculate duration and throughput.
    double final_duration = (end.tv_sec - start.tv_sec) +
                            (end.tv_nsec - start.tv_nsec) / 1e9;
    double throughput_gbps = (total_bytes_received * 8.0) / (final_duration * 1e9);

    LOG_PRINT("Thread finished. Total time: %.2f s, Total data received: %lld bytes, "
           "Messages: %lld, Throughput: %.4f Gbps\n",
           final_duration, total_bytes_received, total_msgs_received, throughput_gbps);

    // Update shared aggregate stats.
    if (args->stats) {
        pthread_mutex_lock(&args->stats->lock);
        args->stats->total_bytes += total_bytes_received;
        args->stats->total_msgs += total_msgs_received;
        if (final_duration > args->stats->max_duration) {
            args->stats->max_duration = final_duration;
        }
        pthread_mutex_unlock(&args->stats->lock);
    }

    // Cleanup.
    free(recv_buffer);                                        // Free receive buffer
    close(sock);                                              // Close socket
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 6) {                                           // Expect 5 arguments
        fprintf(stderr,
                "Usage: %s <server_ip> <port> <message_size> <thread_count> <duration_sec>\n",
                argv[0]);
        exit(1);
    }

    client_thread_args args;                                  // Shared args for threads
    client_agg_stats stats;                                   // Aggregate stats for all threads
    args.server_ip = argv[1];                                 // Server IP
    args.port = atoi(argv[2]);                                // Server port
    args.message_size = atoi(argv[3]);                        // Message size
    int thread_count = atoi(argv[4]);                         // Number of threads
    args.duration = atoi(argv[5]);                            // Test duration (seconds)

    if (args.message_size <= 0 || thread_count <= 0 || args.duration <= 0) {
        fprintf(stderr, "Invalid arguments: message_size, thread_count, and duration must be > 0\n");
        exit(1);
    }

    pthread_t threads[thread_count];                          // Thread handles (VLA)

    // Initialize aggregate stats.
    memset(&stats, 0, sizeof(stats));
    pthread_mutex_init(&stats.lock, NULL);
    args.stats = &stats;

    LOG_PRINT("Starting %d client threads...\n", thread_count);

    // Create client threads.
    for (int i = 0; i < thread_count; i++) {
        if (pthread_create(&threads[i], NULL, client_thread, (void *)&args) != 0) {
            LOG_PERROR("could not create thread");
        }
    }

    // Wait for all threads to complete.
    for (int i = 0; i < thread_count; i++) {
        pthread_join(threads[i], NULL);
    }

    // Print aggregate summary for scripts to parse.
    double duration_sec = stats.max_duration;
    double throughput_gbps = 0.0;
    double avg_latency_us = 0.0;
    if (duration_sec > 0.0 && stats.total_bytes > 0) {
        throughput_gbps = (stats.total_bytes * 8.0) / (duration_sec * 1e9);
    }
    if (duration_sec > 0.0 && stats.total_msgs > 0) {
        avg_latency_us = (duration_sec * 1e6) / (double)stats.total_msgs;
    }

    SUMMARY_PRINT("SUMMARY total_bytes=%lld total_msgs=%lld duration_sec=%.6f "
           "throughput_gbps=%.6f avg_latency_us=%.6f\n",
           stats.total_bytes, stats.total_msgs, duration_sec,
           throughput_gbps, avg_latency_us);

    pthread_mutex_destroy(&stats.lock);

    LOG_PRINT("All client threads finished.\n");

    return 0;
}
