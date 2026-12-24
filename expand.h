/* expand.h - environment variable expansion. */
#ifndef EXPAND_H
#define EXPAND_H

/*
 * Return a newly allocated copy of word with $NAME, ${NAME} and $? replaced.
 * Undefined variables become the empty string. The caller frees the result.
 */
char *expand_word(const char *word, int last_status);

#endif
