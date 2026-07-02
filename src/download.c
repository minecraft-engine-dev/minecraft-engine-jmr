#include "../include/javamgr/download.h"
#include "internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef JAVAMGR_ENABLE_DOWNLOAD
#include <curl/curl.h>
#include <pthread.h>

struct jmr_java_download {
    char* url;
    char* dest;
    CURL* curl;
    FILE* file;
    int running;
    int complete;
    int cancelled;
    double progress;
    pthread_t thread;
    char* error;
};

struct write_buf {
    char* data;
    size_t size;
};

static size_t write_callback(void* ptr, size_t size, size_t nmemb, void* stream) {
    FILE* f = (FILE*)stream;
    return fwrite(ptr, size, nmemb, f);
}

static int progress_callback(void* clientp, double dltotal, double dlnow, double ultotal, double ulnow) {
    (void)ultotal; (void)ulnow;
    jmr_java_download* dl = (jmr_java_download*)clientp;
    if (dl->cancelled) return 1;
    if (dltotal > 0) dl->progress = dlnow / dltotal;
    return 0;
}

static void* download_thread(void* arg) {
    jmr_java_download* dl = (jmr_java_download*)arg;

    dl->file = fopen(dl->dest, "wb");
    if (!dl->file) {
        dl->error = jmr_strdup("Failed to open destination file");
        dl->complete = 1;
        dl->running = 0;
        return NULL;
    }

    curl_easy_setopt(dl->curl, CURLOPT_URL, dl->url);
    curl_easy_setopt(dl->curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(dl->curl, CURLOPT_WRITEDATA, dl->file);
    curl_easy_setopt(dl->curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(dl->curl, CURLOPT_PROGRESSFUNCTION, progress_callback);
    curl_easy_setopt(dl->curl, CURLOPT_PROGRESSDATA, dl);
    curl_easy_setopt(dl->curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(dl->curl, CURLOPT_FAILONERROR, 1L);

    CURLcode res = curl_easy_perform(dl->curl);
    if (res != CURLE_OK) {
        dl->error = jmr_strdup(curl_easy_strerror(res));
    }

    if (dl->file) { fclose(dl->file); dl->file = NULL; }
    dl->complete = 1;
    dl->running = 0;
    return NULL;
}

jmr_java_download* jmr_java_download_new(const char* url, const char* dest) {
    if (!url || !dest) return NULL;

    jmr_java_download* dl = (jmr_java_download*)calloc(1, sizeof(jmr_java_download));
    if (!dl) return NULL;

    dl->url = jmr_strdup(url);
    dl->dest = jmr_strdup(dest);
    dl->curl = curl_easy_init();
    if (!dl->curl) { free(dl->url); free(dl->dest); free(dl); return NULL; }

    return dl;
}

void jmr_java_download_free(jmr_java_download* dl) {
    if (!dl) return;
    if (dl->running) jmr_java_download_cancel(dl);
    if (dl->curl) curl_easy_cleanup(dl->curl);
    if (dl->file) fclose(dl->file);
    free(dl->url);
    free(dl->dest);
    free(dl->error);
    free(dl);
}

const char* jmr_java_download_start(jmr_java_download* dl) {
    if (!dl) return "Download object is NULL";
    if (dl->running) return "Download already running";
    if (dl->complete) return "Download already completed";

    dl->running = 1;
    dl->complete = 0;
    dl->cancelled = 0;
    dl->progress = 0.0;

    if (pthread_create(&dl->thread, NULL, download_thread, dl) != 0) {
        dl->running = 0;
        return "Failed to create download thread";
    }

    return NULL;
}

double jmr_java_download_progress(jmr_java_download* dl) {
    return dl ? dl->progress : 0.0;
}

int jmr_java_download_is_complete(jmr_java_download* dl) {
    return dl ? dl->complete : 0;
}

int jmr_java_download_is_running(jmr_java_download* dl) {
    return dl ? dl->running : 0;
}

const char* jmr_java_download_wait(jmr_java_download* dl) {
    if (!dl) return "Download object is NULL";
    if (dl->running) {
        pthread_join(dl->thread, NULL);
    }
    return dl->error;
}

const char* jmr_java_download_cancel(jmr_java_download* dl) {
    if (!dl) return "Download object is NULL";
    dl->cancelled = 1;
    if (dl->running) {
        pthread_join(dl->thread, NULL);
    }
    return NULL;
}

#else

jmr_java_download* jmr_java_download_new(const char* url, const char* dest) {
    (void)url; (void)dest;
    return NULL;
}

void jmr_java_download_free(jmr_java_download* dl) {
    (void)dl;
}

const char* jmr_java_download_start(jmr_java_download* dl) {
    (void)dl;
    return "Download feature not enabled (build with FEATURES=download)";
}

double jmr_java_download_progress(jmr_java_download* dl) {
    (void)dl;
    return 0.0;
}

int jmr_java_download_is_complete(jmr_java_download* dl) {
    (void)dl;
    return 0;
}

int jmr_java_download_is_running(jmr_java_download* dl) {
    (void)dl;
    return 0;
}

const char* jmr_java_download_wait(jmr_java_download* dl) {
    (void)dl;
    return "Download feature not enabled";
}

const char* jmr_java_download_cancel(jmr_java_download* dl) {
    (void)dl;
    return "Download feature not enabled";
}

#endif
