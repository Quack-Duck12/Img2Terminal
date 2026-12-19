#ifndef MY_EASY_CURL_H
#define MY_EASY_CURL_H

#include <curl/curl.h>
#include <stdlib.h>
#include <string.h>
#include "duck_console.h"

typedef struct{
    unsigned char* data;
    size_t size;
} CurlResponse;

static CURL* curlHandle = NULL;

static inline size_t curlWriteData(void* contents, size_t size, size_t nmemb, void* userData){
    size_t bytes = size * nmemb;
    CurlResponse* response = (CurlResponse*)userData;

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
    curl_easy_setopt(curlHandle, CURLOPT_FAILONERROR, 1L);
    // curl_easy_setopt(curlHandle, CURLOPT_USERAGENT, "Img2Terminal/0.1");
    curl_easy_setopt(curlHandle, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curlHandle, CURLOPT_MAXFILESIZE, 50L*1024*1024);

    CURLcode result = curl_easy_perform(curlHandle);

    if(result != CURLE_OK){
        printError(curl_easy_strerror(result), 1);
        free(response->data);
        response->data = NULL;
        response->size = 0;
        return 0;
    }

    return 1;
}

#endif /* MY_EASY_CURL_H */