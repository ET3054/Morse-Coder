/*
 * morse.c
 * Morsealphabet (ITU)
 */
#include "morse.h"
#include <string.h>
#include <ctype.h>

typedef struct {
    char        c;
    const char *pattern;
} MorseEntry;

static const MorseEntry TABLE[] = {
    {'A', ".-"},     {'B', "-..."},   {'C', "-.-."},   {'D', "-.."},
    {'E', "."},      {'F', "..-."},   {'G', "--."},    {'H', "...."},
    {'I', ".."},     {'J', ".---"},   {'K', "-.-"},    {'L', ".-.."},
    {'M', "--"},     {'N', "-."},     {'O', "---"},    {'P', ".--."},
    {'Q', "--.-"},   {'R', ".-."},    {'S', "..."},    {'T', "-"},
    {'U', "..-"},    {'V', "...-"},   {'W', ".--"},    {'X', "-..-"},
    {'Y', "-.--"},   {'Z', "--.."},
    {'0', "-----"},  {'1', ".----"},  {'2', "..---"},  {'3', "...--"},
    {'4', "....-"},  {'5', "....."},  {'6', "-...."},  {'7', "--..."},
    {'8', "---.."},  {'9', "----."},
    {'.', ".-.-.-"}, {',', "--..--"}, {'?', "..--.."}, {'/', "-..-."},
    {'=', "-...-"},  {'-', "-....-"}, {'@', ".--.-."},
};

#define TABLE_LEN (sizeof(TABLE) / sizeof(TABLE[0]))

const char *morse_encode(char c)
{
    c = (char)toupper((unsigned char)c);
    for (unsigned i = 0; i < TABLE_LEN; i++) {
        if (TABLE[i].c == c) {
            return TABLE[i].pattern;
        }
    }
    return NULL;
}

char morse_decode(const char *pattern)
{
    for (unsigned i = 0; i < TABLE_LEN; i++) {
        if (strcmp(TABLE[i].pattern, pattern) == 0) {
            return TABLE[i].c;
        }
    }
    return '?';
}
