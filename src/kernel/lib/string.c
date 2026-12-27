#include "string.h"

size_t strlen(const char *str) {
    size_t len = 0;

    while (str[len] != '\0') {
        len++;
    }

    return len;
}

int strcmp(const char *a, const char *b) {
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }

    return (unsigned char)*a - (unsigned char)*b;
}

char *strcpy(char *dest, const char *src) {
    size_t i = 0;

    do {
        dest[i] = src[i];
    } while (src[i++] != '\0');

    return dest;
}

void *memset(void *dest, int value, size_t count) {
    unsigned char *bytes = dest;

    for (size_t i = 0; i < count; i++) {
        bytes[i] = (unsigned char)value;
    }

    return dest;
}

void *memcpy(void *dest, const void *src, size_t count) {
    unsigned char *to = dest;
    const unsigned char *from = src;

    for (size_t i = 0; i < count; i++) {
        to[i] = from[i];
    }

    return dest;
}

static int is_delimiter(char c, const char *delimiters) {
    for (size_t i = 0; delimiters[i] != '\0'; i++) {
        if (delimiters[i] == c) {
            return 1;
        }
    }

    return 0;
}

char *strtok(char *str, const char *delimiters) {
    static char *next = NULL;

    if (str != NULL) {
        next = str;
    }
    if (next == NULL) {
        return NULL;
    }

    while (*next != '\0' && is_delimiter(*next, delimiters)) {
        next++;
    }
    if (*next == '\0') {
        next = NULL;
        return NULL;
    }

    char *token = next;
    while (*next != '\0' && !is_delimiter(*next, delimiters)) {
        next++;
    }

    if (*next == '\0') {
        next = NULL;
    } else {
        *next = '\0';
        next++;
    }

    return token;
}
