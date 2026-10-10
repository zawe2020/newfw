/* sys_port.c — delays, compiler helpers, libc subset owned by the port.
 * Implemented locally (not taken from the vendor image) so the port does
 * not depend on unverified vendor library routines.
 */
#include "vendor_shim.h"

void SYSTEM_DelayMs(uint32_t ms)
{
    /* A3: vendor delay units unverified; factor in vendor_shim.h. */
    VENDOR_DELAY(ms * PORT_DELAY_FACTOR);
}

void SYSTICK_DelayUs(uint32_t us)
{
    VENDOR_DELAY((us * PORT_DELAY_FACTOR + 999u) / 1000u);
}

/* ---- ARM EABI division (compiler helpers, self-contained) ---- */
static uint32_t udivmod(uint32_t n, uint32_t d, uint32_t *rem)
{
    uint32_t q = 0;
    if (d == 0) { if (rem) *rem = n; return 0xFFFFFFFFu; }
    int i;
    for (i = 31; i >= 0; i--) {
        if ((n >> i) >= d) { n -= d << i; q |= 1u << i; }
    }
    if (rem) *rem = n;
    return q;
}
uint32_t __aeabi_uidiv(uint32_t n, uint32_t d) { return udivmod(n, d, 0); }
/* EABI: 64-bit result, quotient in r0, remainder in r1. */
unsigned long long __aeabi_uidivmod(uint32_t n, uint32_t d)
{
    uint32_t rem = 0;
    uint32_t q = udivmod(n, d, &rem);
    return ((unsigned long long)rem << 32) | q;
}
int __aeabi_idiv(int n, int d)
{
    int neg = (n < 0) ^ (d < 0);
    uint32_t q = udivmod(n < 0 ? (uint32_t)-(int32_t)n : (uint32_t)n,
                         d < 0 ? (uint32_t)-(int32_t)d : (uint32_t)d, 0);
    return neg ? -(int)q : (int)q;
}
/* EABI: 64-bit result, quotient in r0, remainder in r1. */
long long __aeabi_idivmod(int n, int d)
{
    int negq = (n < 0) ^ (d < 0);
    uint32_t un = n < 0 ? (uint32_t)-(int32_t)n : (uint32_t)n;
    uint32_t ud = d < 0 ? (uint32_t)-(int32_t)d : (uint32_t)d;
    uint32_t rem = 0;
    uint32_t q = udivmod(un, ud, &rem);
    int sq = negq ? -(int)q : (int)q;
    int sr = (n < 0) ? -(int)rem : (int)rem;
    return (((long long)(uint32_t)sr) << 32) | (uint32_t)sq;
}

/* NOTE: switch jump tables are disabled port-wide (-fno-jump-tables, see
 * build.sh) so no __gnu_thumb1_case_* helpers are needed. This avoids any
 * dependence on reimplemented compiler internals. */

/* ---- minimal libc ---- */
void *memset(void *s, int c, size_t n)
{
    uint8_t *p = (uint8_t *)s;
    while (n--) *p++ = (uint8_t)c;
    return s;
}
void *memmove(void *d, const void *s, size_t n)
{
    uint8_t *dd = (uint8_t *)d;
    const uint8_t *ss = (const uint8_t *)s;
    if (dd < ss) { while (n--) *dd++ = *ss++; }
    else if (dd > ss) { dd += n; ss += n; while (n--) *--dd = *--ss; }
    return d;
}
size_t strlen(const char *s)
{
    size_t n = 0;
    while (*s++) n++;
    return n;
}

/* Sonic-compatible snprintf_ subset: %d %u %x %X %s %c %% + width. */
static void putch(char **o, size_t *rem, char c)
{
    if (*rem > 1) { **o = c; (*o)++; (*rem)--; }
}
int snprintf_(char *out, size_t size, const char *fmt, ...)
{
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    char *o = out;
    size_t rem = size ? size : 1;
    if (size) *o = 0;
    for (; *fmt; fmt++) {
        if (*fmt != '%') { putch(&o, &rem, *fmt); continue; }
        fmt++;
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        char buf[12];
        const char *s = buf;
        int neg = 0;
        buf[0] = 0;
        if (*fmt == 'd' || *fmt == 'u' || *fmt == 'x' || *fmt == 'X') {
            unsigned long v;
            int base = (*fmt == 'x' || *fmt == 'X') ? 16 : 10;
            if (*fmt == 'd') {
                long sv = __builtin_va_arg(ap, int);
                if (sv < 0) { neg = 1; v = (unsigned long)-sv; }
                else v = (unsigned long)sv;
            } else v = __builtin_va_arg(ap, unsigned int);
            char *p = buf + sizeof(buf) - 1;
            *p = 0;
            if (v == 0) *--p = '0';
            while (v) {
                int dig = (int)(v % (unsigned)base);
                *--p = (char)(dig < 10 ? '0' + dig
                    : ((*fmt == 'X') ? 'A' : 'a') + dig - 10);
                v /= (unsigned)base;
            }
            if (neg) *--p = '-';
            s = p;
        } else if (*fmt == 's') {
            s = __builtin_va_arg(ap, const char *);
            if (!s) s = "";
        } else if (*fmt == 'c') {
            buf[0] = (char)__builtin_va_arg(ap, int);
            buf[1] = 0;
            s = buf;
        } else if (*fmt == '%') {
            buf[0] = '%'; buf[1] = 0; s = buf;
        } else { continue; }
        size_t len = strlen(s);
        while ((int)len < width) { putch(&o, &rem, ' '); width--; }
        while (*s) putch(&o, &rem, *s++);
    }
    if (size) *o = 0;
    __builtin_va_end(ap);
    return (int)(o - out);
}
