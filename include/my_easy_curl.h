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

// Width of the download bar in characters (shrinks on narrow terminals).
#ifndef PROGRESS_BAR_WIDTH
#define PROGRESS_BAR_WIDTH 30
#endif

// The bar is drawn on stderr, so only show it when stderr is a real terminal.
#ifdef _WIN32
    #define STDERR_IS_TTY (_isatty(_fileno(stderr)))
#else
    #define STDERR_IS_TTY (isatty(STDERR_FILENO))
#endif

typedef struct{
    unsigned char* data;
    size_t size;
} CurlResponse;

typedef struct{
    int barWidth;
    int lastStep;   // what we last drew (percent, or 64 KB steps), so we only redraw on change
} ProgressState;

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

static inline int curlProgress(void* userData, curl_off_t dlTotal, curl_off_t dlNow, curl_off_t ulTotal, curl_off_t ulNow){
    (void)ulTotal;
    (void)ulNow;

    ProgressState* progress = (ProgressState*)userData;
    double nowMB = (double)dlNow / (1024.0 * 1024.0);

    if(dlTotal > 0){
        int percent = (int)(dlNow * 100 / dlTotal);
        if(percent > 100){ percent = 100; }

        if(percent == progress->lastStep){ return 0; }
        progress->lastStep = percent;

        int filled = percent * progress->barWidth / 100;

        fprintf(stderr, "\r\033[KDownloading [");
        for(int i = 0; i < progress->barWidth; i++){
            fputs(i < filled ? "█" : "░", stderr);
        }
        fprintf(stderr, "] %3d%%  %.1f / %.1f MB", percent, nowMB, (double)dlTotal / (1024.0 * 1024.0));
    }
    else{
        // No size yet (headers haven't arrived) or the server never sends one.
        // Wait for real data, then show a spinner instead of a percentage.
        if(dlNow == 0){ return 0; }

        static const char spinner[] = "|/-\\";

        int step = (int)(dlNow / (64 * 1024));
        if(step == progress->lastStep){ return 0; }
        progress->lastStep = step;

        fprintf(stderr, "\r\033[KDownloading %c  %.1f MB", spinner[step % 4], nowMB);
    }

    fflush(stderr);
    return 0;   // returning non-zero would abort the transfer
}

static inline void clearProgressLine(void){
    fputs("\r\033[K", stderr);
    fflush(stderr);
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
// showProgressBar: pass 1 to draw the loading bar (it is still skipped when
// stderr isn't a terminal), or 0 to download silently.
static inline int downloadFile(const char* url, CurlResponse* response, int showProgressBar){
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

    // Loading bar (skipped when stderr isn't a terminal, so pipes and logs stay clean)
    showProgressBar = showProgressBar && STDERR_IS_TTY;
    ProgressState progress = { PROGRESS_BAR_WIDTH, -1 };

    if(showProgressBar){
        TerminalSize terminal;

        // "Downloading [" + "] 100%  000.0 / 000.0 MB" is about 40 characters around the bar
        if(getTerminalSize(&terminal) && terminal.columns - 40 < progress.barWidth){
            progress.barWidth = terminal.columns - 40;
        }
        if(progress.barWidth < 10){ progress.barWidth = 10; }

        curl_easy_setopt(curlHandle, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curlHandle, CURLOPT_XFERINFOFUNCTION, curlProgress);
        curl_easy_setopt(curlHandle, CURLOPT_XFERINFODATA, &progress);
    }
    else{
        curl_easy_setopt(curlHandle, CURLOPT_NOPROGRESS, 1L);
    }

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

    if(showProgressBar){ clearProgressLine(); }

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