#include "http_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// Platform-specific includes
#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#endif

#define STATUS_JSON "{\"status\":\"running\",\"server\":\"microhttpd\",\"version\":\"1.0\"}"
#define MAX_PATH_LENGTH 512

/**
 * Get the MIME type based on file extension
 */
static const char* get_mime_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    
    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".json") == 0) return "application/json";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".gif") == 0) return "image/gif";
    if (strcmp(ext, ".svg") == 0) return "image/svg+xml";
    if (strcmp(ext, ".txt") == 0) return "text/plain";
    
    return "application/octet-stream";
}

/**
 * Load file contents into memory
 */
static char* load_file(const char *filepath, size_t *size) {
    FILE *file = fopen(filepath, "rb");
    if (!file) return NULL;
    
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *content = malloc(*size);
    if (!content) {
        fclose(file);
        return NULL;
    }
    
    if (fread(content, 1, *size, file) != *size) {
        free(content);
        fclose(file);
        return NULL;
    }
    
    fclose(file);
    return content;
}

/**
 * Request handler callback function
 */
static enum MHD_Result answer_to_connection(void *cls, struct MHD_Connection *connection,
                                            const char *url, const char *method,
                                            const char *version, const char *upload_data,
                                            size_t *upload_data_size, void **con_cls)
{
    (void)version;
    (void)upload_data;
    (void)upload_data_size;
    (void)con_cls;

    HttpServer *server = (HttpServer *)cls;
    struct MHD_Response *response;
    enum MHD_Result ret;
    int status_code = MHD_HTTP_OK;
    const char *content_type = "text/html";
    char filepath[MAX_PATH_LENGTH];
    char *file_content = NULL;
    size_t file_size = 0;
    int free_content = 0;

    // Only handle GET requests
    if (strcmp(method, "GET") != 0) {
        snprintf(filepath, sizeof(filepath), "%s/405.html", server->config.root_dir);
        file_content = load_file(filepath, &file_size);
        if (!file_content) {
            file_content = (char*)"<html><body><h1>405 Method Not Allowed</h1></body></html>";
            file_size = strlen(file_content);
        } else {
            free_content = 1;
        }
        status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }
    // API endpoint for status
    else if (strcmp(url, "/api/status") == 0) {
        file_content = (char*)STATUS_JSON;
        file_size = strlen(STATUS_JSON);
        content_type = "application/json";
    }
    // Serve files from web directory
    else {
        // Map URLs to files
        if (strcmp(url, "/") == 0) {
            snprintf(filepath, sizeof(filepath), "%s/index.html", server->config.root_dir);
        } else if (strcmp(url, "/hello") == 0) {
            snprintf(filepath, sizeof(filepath), "%s/hello.html", server->config.root_dir);
        } else if (strcmp(url, "/test") == 0) {
            snprintf(filepath, sizeof(filepath), "%s/test.html", server->config.root_dir);
        } else {
            // Try to serve the file directly
            snprintf(filepath, sizeof(filepath), "%s%s", server->config.root_dir, url);
        }

        // Load the file
        file_content = load_file(filepath, &file_size);
        
        if (file_content) {
            free_content = 1;
            content_type = get_mime_type(filepath);
        } else {
            // File not found - serve 404 page
            snprintf(filepath, sizeof(filepath), "%s/404.html", server->config.root_dir);
            file_content = load_file(filepath, &file_size);
            if (!file_content) {
                file_content = (char*)"<html><body><h1>404 - Not Found</h1></body></html>";
                file_size = strlen(file_content);
            } else {
                free_content = 1;
            }
            status_code = MHD_HTTP_NOT_FOUND;
        }
    }

    // Create response
    if (free_content) {
        response = MHD_create_response_from_buffer(file_size, file_content, MHD_RESPMEM_MUST_FREE);
    } else {
        response = MHD_create_response_from_buffer(file_size, file_content, MHD_RESPMEM_PERSISTENT);
    }

    if (response == NULL) {
        if (free_content) free(file_content);
        return MHD_NO;
    }

    // Add headers
    MHD_add_response_header(response, "Content-Type", content_type);
    MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");

    // Queue the response
    ret = MHD_queue_response(connection, status_code, response);

    // Destroy response object
    MHD_destroy_response(response);

    return ret;
}

int http_server_start(HttpServer *server, uint16_t port, const char *root_dir)
{
    if (server == NULL)
    {
        fprintf(stderr, "Error: Server pointer is NULL\n");
        return -1;
    }

    // Initialize configuration
    server->config.port = port;
    server->config.root_dir = root_dir ? root_dir : "web";

    printf("Starting HTTP server on port %u...\n", port);
    printf("Serving files from: %s\n", server->config.root_dir);

    // Start the daemon
    server->daemon = MHD_start_daemon(
        MHD_USE_SELECT_INTERNALLY, // Use select() internally for threading
        port,                      // Port to listen on
        NULL,                      // Accept policy callback (NULL = accept all)
        NULL,                      // Accept policy callback argument
        &answer_to_connection,     // Request handler callback
        server,                    // Pass server instance to callback
        MHD_OPTION_END             // End of options
    );

    if (server->daemon == NULL)
    {
        fprintf(stderr, "Error: Failed to start HTTP server on port %u\n", port);
        fprintf(stderr, "Make sure the port is not already in use and you have proper permissions.\n");
        return -1;
    }

    printf("HTTP server started successfully!\n");
    printf("Server is listening on http://localhost:%u\n", port);
    printf("Press Ctrl+C to stop the server.\n\n");

    return 0;
}

void http_server_stop(HttpServer *server)
{
    if (server != NULL && server->daemon != NULL)
    {
        printf("\nStopping HTTP server...\n");
        MHD_stop_daemon(server->daemon);
        server->daemon = NULL;
        printf("Server stopped successfully.\n");
    }
}

int http_server_is_running(const HttpServer *server)
{
    return (server != NULL && server->daemon != NULL) ? 1 : 0;
}