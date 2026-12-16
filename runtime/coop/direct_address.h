#pragma once
#include <stdbool.h>
#include <string.h>
// Hostnames and IPv4 only. Commit both fields together after validating.
static bool direct_address(const char *text, char *host, size_t cap, int *port) {
    text += strspn(text, " \t");
    if (!strncmp(text,"udp://",6)) text += 6;
    size_t n = strcspn(text, ": \t\r\n");
    if (!n || n >= cap) return false;
    for (size_t i=0; i<n; ++i) {
        char c = text[i];
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'z') &&
            !(c >= 'A' && c <= 'Z') && c != '.' && c != '-' && c != '_') return false;
    }
    const char *tail = text+n;
    int p = *port;
    if (*tail == ':') {
        ++tail;
        p = 0;
        while (*tail >= '0' && *tail <= '9') {
            p = p*10 + (*tail++-'0');
            if (p > 65535) return false;
        }
        if (!p) return false;
    }
    if (tail[strspn(tail," \t\r\n")] || p < 1 || p > 65535) return false;
    memmove(host,text,n);
    host[n]=0;
    *port=p;
    return true;
}
