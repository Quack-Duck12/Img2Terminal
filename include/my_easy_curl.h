#ifndef MY_EASY_CURL_H
#define MY_EASY_CURL_H

#include <curl/curl.h>
#include <stdlib.h>
#include <string.h>
#include "duck_console.h"

#ifndef _WIN32
    #include <unistd.h>
#endif

// Largest download we accept. Override with -DMAX_DOWNLOAD_BYTES=<bytes>.
#ifndef MAX_DOWNLOAD_BYTES
#define MAX_DOWNLOAD_BYTES (50L * 1024 * 1024)
#endif

typedef struct{
    unsigned char* data;
    size_t size;
} CurlResponse;

static CURL* curlHandle = NULL;

static inline size_t curlWriteData(void* contents, size_t size, size_t nmemb, void* userData){
    size_t bytes = size * nmemb;
    CurlResponse* response = (CurlResponse*)userData;

    // Content-Length can be missing or wrong, so enforce the size limit here too.
    // Returning anything other than "bytes" makes curl abort the transfer.
    if(response->size + bytes > (size_t)MAX_DOWNLOAD_BYTES){
        return 0;
    }

    unsigned char* newData = realloc(response->data, response->size + bytes);

    if(!newData){
        return 0;
    }

    response->data = newData;

    memcpy(response->data + response->size, contents, bytes);
    response->size += bytes;

    return bytes;
}

static inline void startCurl(){
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curlHandle = curl_easy_init();
}

static inline void endCurl(){
    if(curlHandle){
        curl_easy_cleanup(curlHandle);
        curlHandle = NULL;
    }

    curl_global_cleanup();
}

static inline int checkCurlHandle(){ return curlHandle? 1 : 0; }
static inline void handleMissingCurlHandler(){ printError("Missing Curl Handler", 1); }

#ifndef _WIN32
// The static mbedTLS build has no built-in list of trusted certificates, so find
// the system's bundle. SSL_CERT_FILE wins, then the usual per-distro locations.
// (On Windows curl uses schannel and the OS certificate store, so nothing to do.)
static inline const char* findCaBundle(void){
    const char* env = getenv("SSL_CERT_FILE");
    if(env && *env && access(env, R_OK) == 0){ return env; }

    static const char* paths[] = {
        "/etc/ssl/certs/ca-certificates.crt",   // Debian, Ubuntu, WSL, Arch
        "/etc/pki/tls/certs/ca-bundle.crt",     // Fedora, RHEL, CentOS
        "/etc/ssl/ca-bundle.pem",               // openSUSE
        "/etc/ssl/cert.pem",                    // Alpine, macOS
    };

    for(size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++){
        if(access(paths[i], R_OK) == 0){ return paths[i]; }
    }

    return NULL;
}
#endif

// Returns 1 on success, 0 on failure (the reason is printed to stderr).
// On success the caller owns response->data and must free() it.
// On failure the buffer has already been freed.
static inline int downloadFile(const char* url, CurlResponse* response){
    if(!checkCurlHandle()){
        handleMissingCurlHandler();
        return 0;
    }

    response->data = NULL;
    response->size = 0;

    curl_easy_setopt(curlHandle, CURLOPT_URL, url);
    curl_easy_setopt(curlHandle, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(curlHandle, CURLOPT_WRITEFUNCTION, curlWriteData);
    curl_easy_setopt(curlHandle, CURLOPT_WRITEDATA, response);

    curl_easy_setopt(curlHandle, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curlHandle, CURLOPT_MAXREDIRS, 10L);
    curl_easy_setopt(curlHandle, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(curlHandle, CURLOPT_USERAGENT, "Img2Terminal/0.1");
    curl_easy_setopt(curlHandle, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curlHandle, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curlHandle, CURLOPT_MAXFILESIZE, (long)MAX_DOWNLOAD_BYTES);

#ifndef _WIN32
    const char* caBundle = findCaBundle();

    if(caBundle){
        curl_easy_setopt(curlHandle, CURLOPT_CAINFO, caBundle);
    }
    else{
        printWarning("No CA certificate bundle found, HTTPS may fail. Set SSL_CERT_FILE.");
    }
#endif

    CURLcode result = curl_easy_perform(curlHandle);

    if(result != CURLE_OK){
        // Don't exit here: free the buffer first, main decides what to do next.
        printError(curl_easy_strerror(result), 0);
        free(response->data);
        response->data = NULL;
        response->size = 0;
        return 0;
    }

    return 1;
}

#endif /* MY_EASY_CURL_H */