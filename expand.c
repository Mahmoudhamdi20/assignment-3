/* expand.c - replaces variable references with their values. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command.h"
#include "expand.h"

/* A string that grows as text is appended. */
typedef struct {
    char  *data;
    size_t length;
} Buffer;

static void append(Buffer *buffer, const char *text, size_t length)
{
    buffer->data = xrealloc(buffer->data, buffer->length + length + 1);
    memcpy(buffer->data + buffer->length, text, length);
    buffer->length += length;
    buffer->data[buffer->length] = '\0';
}

/* Length of the variable name at the start of text (0 if there is none). */
static size_t name_length(const char *text)
{
    size_t n = 0;
    if (!isalpha((unsigned char)text[0]) && text[0] != '_')
        return 0;
    while (isalnum((unsigned char)text[n]) || text[n] == '_')
        n++;
    return n;
}

static void append_variable(Buffer *buffer, const char *name, size_t length)
{
    char *copy = xrealloc(NULL, length + 1);
    memcpy(copy, name, length);
    copy[length] = '\0';

    const char *value = getenv(copy);
    if (value != NULL)
        append(buffer, value, strlen(value));
    free(copy);
}

char *expand_word(const char *word, int last_status)
{
    Buffer out = { NULL, 0 };
    append(&out, "", 0);                /* result is never NULL */

    const char *p = word;
    while (*p != '\0') {
        size_t n;
        if (p[0] == '$' && p[1] == '?') {
            char number[16];
            snprintf(number, sizeof number, "%d", last_status);
            append(&out, number, strlen(number));
            p += 2;
        } else if (p[0] == '$' && p[1] == '{' &&
                   (n = name_length(p + 2)) > 0 && p[2 + n] == '}') {
            append_variable(&out, p + 2, n);
            p += n + 3;
        } else if (p[0] == '$' && (n = name_length(p + 1)) > 0) {
            append_variable(&out, p + 1, n);
            p += n + 1;
        } else {
            append(&out, p, 1);         /* ordinary character, or lone '$' */
            p++;
        }
    }
    return out.data;
}
