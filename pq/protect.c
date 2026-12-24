// Keeps a small secret so only this Windows account can read it back (DPAPI). Other systems have nothing
// every one of them comes with, so there it stays as it is, in a file only its owner may read.
// Both give the length of what they wrote to `out`, or -1.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dpapi.h>

static int64_t hand_over(BOOL worked, DATA_BLOB *got, uint8_t *out, size_t room) {
    if (!worked) return -1;
    int64_t n = got->cbData <= room ? (int64_t)got->cbData : -1;
    if (n > 0) memcpy(out, got->pbData, (size_t)n);
    SecureZeroMemory(got->pbData, got->cbData);
    LocalFree(got->pbData);
    return n;
}

int64_t palscape_protect(const uint8_t *in, size_t len, uint8_t *out, size_t room) {
    DATA_BLOB from = {(DWORD)len, (BYTE *)in}, to = {0, NULL};
    return hand_over(CryptProtectData(&from, L"Palscape Blood", NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &to), &to, out, room);
}

int64_t palscape_unprotect(const uint8_t *in, size_t len, uint8_t *out, size_t room) {
    DATA_BLOB from = {(DWORD)len, (BYTE *)in}, to = {0, NULL};
    return hand_over(CryptUnprotectData(&from, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &to), &to, out, room);
}

#else
static int64_t copy(const uint8_t *in, size_t len, uint8_t *out, size_t room) {
    if (len > room) return -1;
    memcpy(out, in, len);
    return (int64_t)len;
}
int64_t palscape_protect(const uint8_t *in, size_t len, uint8_t *out, size_t room) { return copy(in, len, out, room); }
int64_t palscape_unprotect(const uint8_t *in, size_t len, uint8_t *out, size_t room) { return copy(in, len, out, room); }
#endif
