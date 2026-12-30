#include "morse.h"

const char *pattern(char c)
{
    static const char *const letters[] = {
        ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..",
        ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.",
        "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."
    };
    static const char *const digits[] = {
        "-----", ".----", "..---", "...--", "....-", ".....",
        "-....", "--...", "---..", "----."
    };
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    switch(c) {
    case '.': return ".-.-.-";
    case '-': return "-....-";
    case ',': return "--..--";
    case '/': return "-..-.";
    case '?': return "..--..";
    case '=': return "-...-";
    case '+': return ".-.-.";
    }
    return 0;
}

unsigned dit_us(unsigned wpm)
{
    return wpm ? (1200000U + wpm / 2) / wpm : 0;
}
