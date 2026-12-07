/* Wardrobe clothes payload 1.0 for GTA VI (PPSA38500, 01.002.001 / 01.002.002).
 *
 * Applies "Mandy replaces Lucia - Wardrobe clothes" 1.0 (or the Vicki one) without PS Patch System: send it with your
 * payload loader before you start the game. It waits for GTA VI, checks the game's bytes, writes the patch (ZiZc3's
 * Mandy / Vicky replaces Lucia 1.1 plus the wardrobe clothes code by ryuken712), and keeps running.
 *
 * 1.0: the patch's code sits in the zero tail of the game's read-only data segment (RVA 0x9EC8F00..0x9ECC000: nothing
 * in the game refers to it, no patch uses it), which this payload makes executable. Nothing of the code padding is used,
 * so it never collides with other patches or with frame generation. (0.9 used a game function that looked unused:
 * the game calls it once while loading, and crashed. That is also why there is no XML version of 1.0: PS Patch System
 * cannot make memory executable.)
 *
 * Also:
 *  - waits START_DELAY_MS after the game process appears before writing (well before any save loads), so it never
 *    writes while frame generation's launch hook is catching the launch;
 *  - guards the patch while the game runs: every GUARD_MS it reads the patched bytes back and writes them again if the
 *    game's memory lost them (a code page that was dropped and loaded again from the game file), and logs it;
 *  - logs the physical page of the code (a new page = the system replaced it), its protection, and the patch's own
 *    counters;
 *  - writes all of it to /data/wardrobe/<who>-log.txt (the last session: <who>-log-prev.txt). Copy it with USB.
 *
 * Game memory is written through the kernel, page by page through the direct map (as the VI-Patch payload does).
 * Build: PS5_PAYLOAD_SDK=/path/to/sdk make   (see Makefile)
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>
#include <ps5/kernel.h>
#include <ps5/klog.h>
#include <ps5/mdbg.h>

struct line { uint32_t rva; uint32_t n; const uint8_t *orig; const uint8_t *new_; };
#if defined(WHO_VICKI)
#include "lines_vicki.h"
#define WHO_LC "vicki"
#else
#include "lines_mandy.h"
#define WHO_LC "mandy"
#endif
#define NLINES    (sizeof LINES / sizeof LINES[0])
#define TITLE     "PPSA38500"
#define VERSION   "1.0"
#define LOCK_PORT 47992          /* one wardrobe payload at a time (Mandy or Vicki) */
#define LOG_DIR   "/data/wardrobe"
#define LOG_PATH  LOG_DIR "/" WHO_LC "-log.txt"
#define LOG_PREV  LOG_DIR "/" WHO_LC "-log-prev.txt"

#define START_DELAY_MS 3000      /* after the game process appears */
#define GUARD_MS       20        /* how often the patched bytes are checked while the game runs */
#define STATUS_MS      5000      /* how often the counters are logged */

/* the patch's memory (game .bss tail), read for the log */
#define VA_EN      0xE7C5708u    /* Lucia's clothes picked at the last re-dress */
#define VA_FORCE   0xE7C5714u    /* a forced re-dress is running */
#define VA_TICK    0xE7C7EC0u    /* the patch's not-ready counter (cave 3) */
#define VA_LEFT    0xE7C7ED0u    /* loading window passes left */

typedef struct { char pad[45]; char msg[3075]; } notify_t;
int sceKernelSendNotificationRequest(int, notify_t *, size_t, int);
int sceKernelGetAppInfo(pid_t pid, void *info);

/* ---------------------------------------------------------------- log */
static FILE *g_log;
static struct timespec g_t0;
static double now_s(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)(t.tv_sec - g_t0.tv_sec) + (double)(t.tv_nsec - g_t0.tv_nsec) / 1e9;
}
static void logf_(const char *fmt, ...) {
    char b[1024]; va_list ap;
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    klog_printf("[wardrobe] %s\n", b);
    if (g_log) { fprintf(g_log, "%9.3f  %s\n", now_s(), b); fflush(g_log); }
}
static void log_open(void) {
    mkdir(LOG_DIR, 0777);
    rename(LOG_PATH, LOG_PREV);
    g_log = fopen(LOG_PATH, "w");
}
static void notify(const char *fmt, ...) {
    notify_t n; va_list ap;
    memset(&n, 0, sizeof n);
    snprintf(n.msg, sizeof n.msg, "%s wardrobe clothes: ", WHO);
    va_start(ap, fmt); vsnprintf(n.msg + strlen(n.msg), 1000, fmt, ap); va_end(ap);
    logf_("NOTIFY %s", n.msg);
    sceKernelSendNotificationRequest(0, &n, sizeof n, 0);
}

/* ---------------------------------------------------------------- the game process */
static int title_of(pid_t pid, char out[16]) {
    uint8_t info[0x100];
    memset(info, 0, sizeof info);
    if (sceKernelGetAppInfo(pid, info)) return -1;
    for (size_t i = 0; i + 9 <= sizeof info; i++) {           /* "PPSA38500": 4 letters + 5 digits */
        size_t k;
        for (k = 0; k < 9; k++) {
            uint8_t c = info[i + k];
            if (k < 4 ? (c < 'A' || c > 'Z') : (c < '0' || c > '9')) break;
        }
        if (k == 9) { memcpy(out, info + i, 9); out[9] = 0; return 0; }
    }
    return -1;
}

static pid_t find_game(void) {
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t sz = 0; uint8_t *buf; pid_t found = -1; char tid[16];
    if (sysctl(mib, 4, NULL, &sz, NULL, 0) || !(buf = malloc(sz))) return -1;
    if (sysctl(mib, 4, buf, &sz, NULL, 0)) { free(buf); return -1; }
    for (uint8_t *p = buf; p < buf + sz;) {
        struct kinfo_proc *ki = (struct kinfo_proc *)p;
        if (ki->ki_structsize <= 0) break;
        p += ki->ki_structsize;
        if (ki->ki_pid <= 0 || strncmp(ki->ki_comm, "eboot.bin", 9)) continue;
        if (!title_of(ki->ki_pid, tid) && !strcmp(tid, TITLE)) { found = ki->ki_pid; break; }
    }
    free(buf);
    return found;
}

static uint64_t eboot_base(pid_t pid) {
    uint32_t h;
    if (kernel_dynlib_handle(pid, "eboot.bin", &h)) return 0;
    intptr_t b = kernel_dynlib_mapbase_addr(pid, h);
    return b > 0 ? (uint64_t)b : 0;
}

/* ---------------------------------------------------------------- game memory through the direct map */
static uint64_t g_dmap, g_cr3;

static int page_tables(pid_t pid) {
    intptr_t proc = kernel_get_proc(pid);
    uint64_t d[2];
    if (!proc || !KERNEL_OFFSET_VMSPACE_VM_PMAP) return -1;
    uint64_t vms = (uint64_t)kernel_getlong(proc + KERNEL_OFFSET_PROC_P_VMSPACE);
    if (!vms || kernel_copyout((intptr_t)(vms + KERNEL_OFFSET_VMSPACE_VM_PMAP + 32), d, sizeof d)) return -1;
    g_dmap = d[0] - d[1];
    g_cr3 = d[1];
    return g_cr3 ? 0 : -1;
}

static uint64_t to_phys(uint64_t va, uint64_t *end) {          /* 4-level walk; *end = end of that page */
    uint64_t e = g_cr3 & 0x000ffffffffff000ull;
    for (int sh = 39; sh >= 12; sh -= 9) {
        e = (uint64_t)kernel_getlong((intptr_t)(g_dmap + e + ((va >> sh) & 0x1ff) * 8));
        if (!(e & 1)) return (uint64_t)-1;
        if ((e & 0x80) || sh == 12) {
            e &= (1ull << 52) - (1ull << sh);
            e |= va & ((1ull << sh) - 1);
            *end = (e | ((1ull << sh) - 1)) + 1;
            return e;
        }
        e &= 0x000ffffffffff000ull;
    }
    return (uint64_t)-1;
}

static int game_rw(uint64_t va, void *buf, size_t len, int write) {
    uint8_t *p = buf;
    while (len) {
        uint64_t end = 0, pa = to_phys(va, &end);
        if (pa == (uint64_t)-1 || end <= pa) return -1;
        size_t c = (size_t)(end - pa);
        if (c > len) c = len;
        int r = write ? kernel_copyin(p, (intptr_t)(g_dmap + pa), c)
                      : kernel_copyout((intptr_t)(g_dmap + pa), p, c);
        if (r) return -1;
        va += c; p += c; len -= c;
    }
    return 0;
}

/* the leaf page-table entry of va (kernel address), 0 = not mapped */
static uint64_t pte_kaddr(uint64_t va) {
    uint64_t e = g_cr3 & 0x000ffffffffff000ull;
    for (int sh = 39; sh >= 12; sh -= 9) {
        uint64_t k = g_dmap + e + ((va >> sh) & 0x1ff) * 8;
        e = (uint64_t)kernel_getlong((intptr_t)k);
        if (!(e & 1)) return 0;
        if ((e & 0x80) || sh == 12) return k;
        e &= 0x000ffffffffff000ull;
    }
    return 0;
}

/* the CPU's no-execute bit on the code's pages: cleared if it is still set after the protection change */
static void clear_nx(uint64_t va, uint32_t n) {
    for (uint64_t p = va & ~0xfffull; p < va + n; p += 0x1000) {
        uint64_t k = pte_kaddr(p);
        if (!k) { logf_("page %#lx: not mapped", (unsigned long)p); continue; }
        uint64_t e = kernel_getlong((intptr_t)k);
        if (e >> 63) {
            kernel_setlong((intptr_t)k, e & ~(1ull << 63));
            logf_("page %#lx: no-execute bit cleared (entry %#lx -> %#lx)", (unsigned long)p, (unsigned long)e,
                  (unsigned long)kernel_getlong((intptr_t)k));
        } else logf_("page %#lx: executable (entry %#lx)", (unsigned long)p, (unsigned long)e);
    }
}

static uint32_t rd32(uint64_t va) { uint32_t v = 0xFFFFFFFFu; if (game_rw(va, &v, 4, 0)) v = 0xFFFFFFFFu; return v; }

/* ---------------------------------------------------------------- patching */
enum { ST_ERROR, ST_ORIGINAL, ST_PATCHED, ST_OTHER };
static const char *ST_NAME[] = {"unreadable", "original", "patched", "OTHER"};
static uint8_t g_cur[4096];                                   /* the code line is up to ~2.8 KB */

static int line_state(uint64_t base, const struct line *l) {
    if (l->n > sizeof g_cur || game_rw(base + l->rva, g_cur, l->n, 0)) return ST_ERROR;
    if (!memcmp(g_cur, l->new_, l->n)) return ST_PATCHED;
    if (!memcmp(g_cur, l->orig, l->n)) return ST_ORIGINAL;
    return ST_OTHER;
}

static void log_diff(const struct line *l) {                    /* g_cur holds the line as read */
    uint32_t first = 0, n = 0;
    for (uint32_t i = 0; i < l->n; i++)
        if (g_cur[i] != l->new_[i]) { if (!n) first = i; n++; }
    char hx[3 * 16 + 1] = "";
    for (uint32_t i = 0; i < 16 && first + i < l->n; i++) sprintf(hx + 3 * i, "%02x ", g_cur[first + i]);
    logf_("  line %#x: %u byte(s) differ from the patch, first at +%#x: %s", l->rva, n, first, hx);
}

/* 1 = patched now, 2 = was already on, 0 = not yet readable (retry), -1 = something else is there (give up) */
/* the code goes into the read-only data tail: pull its pages in (it may never have been touched) and make it executable */
static uint8_t g_tmp[4096];
static int code_area_ready(pid_t pid, uint64_t base, int verbose) {
    const struct line *c = &LINES[0];
    if (mdbg_copyout(pid, (intptr_t)(base + c->rva), g_tmp, c->n) &&
        kernel_proc_copyout(pid, (intptr_t)(base + c->rva), g_tmp, c->n)) {
        if (verbose) logf_("code area %#x not readable yet", c->rva);
        return 0;
    }
    return 1;
}
static int make_exec(pid_t pid, uint64_t base) {
    const struct line *c = &LINES[0];
    int before = kernel_get_vmem_protection(pid, (intptr_t)(base + c->rva), c->n);
    if (before < 0) { logf_("protection of %#x unknown", c->rva); return -1; }
    if ((before & PROT_EXEC) && (before & PROT_READ)) return 0;
    int r = kernel_mprotect(pid, (intptr_t)(base + c->rva), c->n, before | PROT_READ | PROT_EXEC);
    int after = kernel_get_vmem_protection(pid, (intptr_t)(base + c->rva), c->n);
    logf_("code area protection %#x -> %#x (mprotect %d)", before, after, r);
    return (after >= 0 && (after & PROT_EXEC)) ? 0 : -1;
}

static int patch_game(pid_t pid, uint64_t base, int verbose) {
    if (page_tables(pid)) return 0;
    /* executable before its pages are pulled in, so they come in executable */
    if (kernel_get_vmem_protection(pid, (intptr_t)(base + LINES[0].rva), LINES[0].n) >= 0 && make_exec(pid, base))
        return -2;
    if (!code_area_ready(pid, base, verbose)) return 0;
    int orig = 0, done = 0, st[8];
    for (size_t i = 0; i < NLINES; i++) {
        int s = st[i] = line_state(base, &LINES[i]);
        if (s == ST_ERROR) { if (verbose) logf_("line %#x unreadable yet", LINES[i].rva); return 0; }
        if (s == ST_OTHER) { logf_("line %#x holds other bytes", LINES[i].rva); log_diff(&LINES[i]); return -1; }
        if (s == ST_ORIGINAL) orig++; else done++;
    }
    for (size_t i = 0; i < NLINES; i++) logf_("line %#x (%u bytes): %s", LINES[i].rva, LINES[i].n, ST_NAME[st[i]]);
    if (!orig) { if (make_exec(pid, base)) return -2; clear_nx(base + LINES[0].rva, LINES[0].n); return 2; }
    if (done) return -1;                                       /* half patched by someone else: do not touch */
    /* the code first, then make it executable, the hooks into it last */
    if (game_rw(base + LINES[0].rva, (void *)LINES[0].new_, LINES[0].n, 1)) { logf_("write %#x failed", LINES[0].rva); return 0; }
    if (make_exec(pid, base)) { logf_("could not make the code area executable: hooks not written"); return -2; }
    clear_nx(base + LINES[0].rva, LINES[0].n);
    for (size_t i = 1; i < NLINES; i++)
        if (game_rw(base + LINES[i].rva, (void *)LINES[i].new_, LINES[i].n, 1)) { logf_("write %#x failed", LINES[i].rva); return 0; }
    for (size_t i = 0; i < NLINES; i++)
        if (line_state(base, &LINES[i]) != ST_PATCHED) { logf_("verify %#x failed", LINES[i].rva); return 0; }
    return 1;
}

static void log_pages(uint64_t base, uint64_t pa_out[2]) {
    uint64_t end;
    pa_out[0] = to_phys(base + LINES[0].rva, &end);
    pa_out[1] = to_phys(base + LINES[0].rva + LINES[0].n - 1, &end);
}

/* while the game runs: keep the patch in place, log what happens to it. Returns when the game is gone. */
static void guard(pid_t pid, uint64_t base) {
    uint64_t pa[2] = {0, 0}, pa_now[2];
    int restores = 0;
    unsigned loops = 0;
    double next_status = 0;
    page_tables(pid);
    log_pages(base, pa);
    logf_("code pages: physical %#lx / %#lx", (unsigned long)pa[0], (unsigned long)pa[1]);
    for (;;) {
        usleep(GUARD_MS * 1000);
        if (++loops % (1000 / GUARD_MS) == 0 && find_game() != pid) { logf_("game closed (pid %d gone), restores this session: %d", pid, restores); return; }
        if (page_tables(pid)) continue;
        log_pages(base, pa_now);
        if (pa_now[0] != pa[0] || pa_now[1] != pa[1]) {
            logf_("CODE PAGE CHANGED: physical %#lx / %#lx -> %#lx / %#lx", (unsigned long)pa[0], (unsigned long)pa[1],
                  (unsigned long)pa_now[0], (unsigned long)pa_now[1]);
            pa[0] = pa_now[0]; pa[1] = pa_now[1];
        }
        for (size_t i = 0; i < NLINES; i++) {
            int s = line_state(base, &LINES[i]);
            if (s == ST_PATCHED) continue;
            if (s == ST_ERROR) {                               /* the game is closing, or the page is not mapped */
                if (find_game() != pid) { logf_("game closed (pid %d gone), restores this session: %d", pid, restores); return; }
                continue;
            }
            logf_("PATCH LOST at line %#x: now %s", LINES[i].rva, ST_NAME[s]);
            log_diff(&LINES[i]);
            if (s == ST_ORIGINAL) {
                /* the game's own bytes are back: write the code first, then the hooks, as at the start */
                for (size_t k = 0; k < NLINES; k++) game_rw(base + LINES[k].rva, (void *)LINES[k].new_, LINES[k].n, 1);
                make_exec(pid, base);
                clear_nx(base + LINES[0].rva, LINES[0].n);
                restores++;
                logf_("  written again (restore %d)", restores);
                if (restores == 1) notify("the game dropped the patch, put it back (see " LOG_PATH ")");
            }
            break;
        }
        double t = now_s();
        if (t >= next_status) {
            next_status = t + STATUS_MS / 1000.0;
            int prot = kernel_get_vmem_protection(pid, (intptr_t)(base + LINES[0].rva), LINES[0].n);
            logf_("status: tick %u, loading window left %u, force %u, clothes %u, code protection %#x, restores %d",
                  rd32(base + VA_TICK), rd32(base + VA_LEFT), rd32(base + VA_FORCE), rd32(base + VA_EN), prot, restores);
            if (prot >= 0 && !(prot & PROT_EXEC)) { logf_("CODE NOT EXECUTABLE ANY MORE: setting it again"); make_exec(pid, base); }
            for (uint64_t pg = (base + LINES[0].rva) & ~0xfffull; pg < base + LINES[0].rva + LINES[0].n; pg += 0x1000) {
                uint64_t k = pte_kaddr(pg), e = k ? kernel_getlong((intptr_t)k) : 0;
                if (k && (e >> 63)) { logf_("page %#lx lost its execute right: clearing again", (unsigned long)pg); clear_nx(pg, 1); }
            }
        }
    }
}

int main(void) {
    clock_gettime(CLOCK_MONOTONIC, &g_t0);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(LOCK_PORT);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a)) {
        notify("a wardrobe clothes payload is already running");
        return 0;
    }
    log_open();
    logf_("%s wardrobe clothes payload %s: %u lines, code at %#x (%u bytes)", WHO, VERSION, (unsigned)NLINES,
          LINES[0].rva, LINES[0].n);

    notify("ready (" VERSION "), start GTA VI");
    for (;;) {
        pid_t pid = find_game();
        if (pid < 0) { usleep(200 * 1000); continue; }
        double t_game = now_s();
        logf_("game started: pid %d, waiting %d ms", pid, START_DELAY_MS);
        usleep(START_DELAY_MS * 1000);
        int r = 0, tries = 0;
        uint64_t base = 0;
        while (find_game() == pid) {
            base = eboot_base(pid);
            r = base ? patch_game(pid, base, tries % 50 == 0) : 0;
            if (r != 0 || ++tries >= 300) break;   /* r -2: code written, hooks not: harmless */               /* up to ~30 s more while the game starts */
            usleep(100 * 1000);
        }
        logf_("eboot base %#lx, result %d after %d tries, %.1f s after the game started", (unsigned long)base, r, tries,
              now_s() - t_game);
        if (r == 1) notify("on");
        else if (r == 2) notify("already on");
        else if (r == -1) notify("not applied: turn off Mandy / Vicky replaces Lucia (all versions) in PS Patch System, and use game version 01.002.001 or 01.002.002");
        else if (r == -2) notify("not applied: could not make the code area executable (see " LOG_PATH ")");
        else notify("not applied: could not write to the game");
        if (r == 1 || r == 2) guard(pid, base);
        while (find_game() == pid) sleep(1);                   /* not applied: wait for this game to close */
        logf_("waiting for the next game launch");
    }
    return 0;
}
