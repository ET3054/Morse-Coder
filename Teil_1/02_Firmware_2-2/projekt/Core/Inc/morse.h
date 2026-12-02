/*
 * morse.h
 * Umwandlung Zeichen <-> Morsemuster
 */
#ifndef MORSE_H
#define MORSE_H

/* 'A' -> ".-", Kleinbuchstaben erlaubt, unbekannt -> NULL */
const char *morse_encode(char c);

/* "..." -> 'S', unbekannt -> '?' */
char morse_decode(const char *pattern);

#endif /* MORSE_H */
