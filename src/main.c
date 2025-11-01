#include "http_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

// Platform-specific includes
#ifdef _WIN32
#include <windows.h>
#define SLEEP(ms) Sleep(ms)
#else
#include <unistd.h>
#define SLEEP(ms) usleep((ms) * 1000)
#endif

// Global server instance for signal handler
static HttpServer *g_server = NULL;

/**
 * Signal handler for graceful shutdown
 */
void signal_handler(int signum)
{
    (void)signum;
    printf("\nReceived shutdown signal...\n");

    if (g_server != NULL)
    {
        http_server_stop(g_server);
    }

    exit(0);
}

/**
 * Setup signal handlers for graceful shutdown
 */
void setup_signal_handlers(void)
{
#ifdef _WIN32
    // Windows signal handling
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
#else
    // Unix-like signal handling
    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
#endif
}

int main(int argc, char *argv[])
{
    HttpServer server = {0};
    uint16_t port = 8080; // Default port

    // Parse command line arguments
    if (argc > 1)
    {
        int parsed_port = atoi(argv[1]);
        if (parsed_port > 0 && parsed_port <= 65535)
        {
            port = (uint16_t)parsed_port;
        }
        else
        {
            fprintf(stderr, "Invalid port number. Using default port %u\n", port);
        }
    }

    printf("===========================================\n");
    printf("  MicroHTTPD Server - Cross Platform\n");
    printf("===========================================\n\n");

    // Set global server pointer for signal handler
    g_server = &server;

    // Setup signal handlers for graceful shutdown
    setup_signal_handlers();

    // Start the server
    if (http_server_start(&server, port, "web") != 0)
    {
        fprintf(stderr, "Failed to start server\n");
        return EXIT_FAILURE;
    }

    // Keep the server running
    printf("Server is running. Available endpoints:\n");
    printf("  - http://localhost:%u/\n", port);
    printf("  - http://localhost:%u/hello\n", port);
    printf("  - http://localhost:%u/api/status\n", port);
    printf("  - http://localhost:%u/test\n", port);
    printf("\n");

    // Main loop - keep running until interrupted
    while (http_server_is_running(&server))
    {
        SLEEP(1000); // Sleep for 1 second
    }

    // Cleanup
    http_server_stop(&server);

    return EXIT_SUCCESS;
}