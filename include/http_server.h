#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <microhttpd.h>
#include <stdint.h>

// Server configuration structure
typedef struct {
    uint16_t port;               // Port number to listen on
    const char *root_dir;        // Root directory for serving files
} ServerConfig;

//Server structure
typedef struct {
    struct MHD_Daemon *daemon;   // Pointer to the MHD daemon instance
    ServerConfig config;         // Server configuration
} HttpServer;

/** 
* Initialize and start the HTTP server
*
* @param server Pointer to HttpServer Structure
* @param port Port number to listen on
* @param root_dir Root directory for serving files (can be NULL for default)
* @return 0 on success, negative value on failure
**/

int http_server_start(HttpServer *server, uint16_t port, const char *root_dir);

/**
* Stop the HTTP server
*
* @param server Pointer to HttpServer Structure
**/

void http_server_stop(HttpServer *server);

/**
 * Check if Server is running
 *
 * @param server Pointer to HttpServer Structure
 * @return 1 if running, 0 otherwise
 */
int http_server_is_running(const HttpServer *server);

#endif // HTTP_SERVER_H