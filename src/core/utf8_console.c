/* Conversion UTF-8 vers la code page de la console (Windows uniquement).
 * Sur Unix, la chaîne est copiée telle quelle. */
#include "gedview/core/utf8_console.h"

#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include "gedview/core/alloc.h"
#include <stdlib.h>

int gedview_utf8_to_console(const char *utf8, char *out, size_t out_sz) {
    if (!utf8 || !out || out_sz == 0) return -1;
    /* UTF-8 → wide char (UTF-16 sur Windows). */
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    if (wlen <= 0) return -1;
    wchar_t *wbuf = (wchar_t *)gedview_malloc((size_t)wlen * sizeof(wchar_t));
    if (!wbuf) return -1;
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, wlen) == 0) {
        gedview_free(wbuf);
        return -1;
    }
    /* Wide char → code page console (CP_ACP). */
    int clen = WideCharToMultiByte(CP_ACP, 0, wbuf, -1, NULL, 0, NULL, NULL);
    if (clen <= 0) {
        gedview_free(wbuf);
        return -1;
    }
    if ((size_t)clen > out_sz) {
        gedview_free(wbuf);
        return -2; /* buffer trop petit */
    }
    WideCharToMultiByte(CP_ACP, 0, wbuf, -1, out, (int)out_sz, NULL, NULL);
    gedview_free(wbuf);
    return clen - 1; /* sans le '\0' terminal */
}
#else
int gedview_utf8_to_console(const char *utf8, char *out, size_t out_sz) {
    if (!utf8 || !out || out_sz == 0) return -1;
    size_t n = strlen(utf8);
    if (n >= out_sz) return -2; /* buffer trop petit */
    memcpy(out, utf8, n + 1);
    return (int)n;
}
#endif /* _WIN32 */
