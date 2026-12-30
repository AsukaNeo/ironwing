/**
 * Manual function overrides and ICALL diagnostics
 *
 * This file provides:
 *   - recomp_lookup_manual()  : intercept specific Xbox VAs with hand-written code
 *   - recomp_icall_fail_log() : log when an indirect call target can't be resolved
 *   - ICALL trace ring buffer  : globals used by the RECOMP_ICALL macro
 *
 * The recomp pipeline generates an auto-dispatch table (recomp_lookup) that
 * resolves most function addresses. recomp_lookup_manual() is called FIRST,
 * giving you a chance to override any function with a custom implementation.
 *
 * Common reasons to add manual overrides:
 *   - Trace a function to understand call flow (wrap the generated version)
 *   - Fix a function the lifter translated incorrectly
 *   - Stub out a function that crashes (return early, set eax to a safe value)
 *   - Redirect a function to a native implementation (e.g., skip CRT init)
 *   - Intercept D3D/audio calls for custom rendering or sound
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* ── ICALL trace ring buffer ───────────────────────────────── */

/*
 * These globals are written by the RECOMP_ICALL macro (defined in
 * recomp_types.h) every time an indirect call is dispatched. When a
 * crash occurs, the VEH handler or recomp_icall_fail_log() can dump
 * the last 16 call targets to help you trace what happened.
 *
 * The runtime owns them: xbox_kernel defines all three in
 * src/kernel/xbox_memory_layout.c, and recomp_types.h declares them extern.
 * Declare, do not define -- a definition here as well is a duplicate symbol,
 * and a project copied from this template failed to link on all three:
 *
 *   xbox_memory_layout.obj : error LNK2005: g_icall_count already defined
 *                            in recomp_manual.obj
 */
extern volatile uint32_t g_icall_trace[16];
extern volatile uint32_t g_icall_trace_idx;
extern volatile uint64_t g_icall_count;

typedef void (*recomp_func_t)(void);

/* ── Register state (defined in xbox_memory_layout.c) ──────── */

#include "gen/recomp_types.h"   /* thread-local register model (replaces a plain extern) */
__declspec(dllimport) unsigned long __stdcall GetCurrentThreadId(void);
extern ptrdiff_t g_xbox_mem_offset;


/* ── Manual function overrides ─────────────────────────────── */

/*
 * Return a function pointer to override the given Xbox VA, or NULL
 * to fall through to the auto-generated dispatch table.
 *
 * This is called on every indirect call (RECOMP_ICALL) and every
 * direct call through the dispatch table, so keep it fast. A chain
 * of if-statements on uint32_t compiles to a simple comparison
 * sequence; for large override tables, consider a sorted array
 * with binary search.
 *
 * Examples of common override patterns:
 *
 *   // Trace wrapper: log entry/exit around the generated function
 *   extern void sub_00012345(void);
 *   static void traced_sub_00012345(void) {
 *       fprintf(stderr, "[TRACE] sub_00012345 entered, eax=0x%08X\n", g_eax);
 *       sub_00012345();
 *       fprintf(stderr, "[TRACE] sub_00012345 returned, eax=0x%08X\n", g_eax);
 *   }
 *
 *   // Stub: skip a function entirely (return 0 in eax)
 *   static void stub_00067890(void) {
 *       g_eax = 0;
 *   }
 *
 *   // Fix: replace a broken lifted function with correct C
 *   static void fixed_sub_000ABCDE(void) {
 *       // Read arguments from stack/registers per calling convention
 *       uint32_t arg1 = g_ecx;
 *       uint32_t arg2 = MEM32(g_esp + 4);
 *       // ... correct implementation ...
 *       g_eax = result;
 *   }
 */
recomp_func_t recomp_lookup_manual(uint32_t xbox_va)
{
    /*
     * TODO: Add your overrides here. Examples:
     *
     * if (xbox_va == 0x00012345) return traced_sub_00012345;
     * if (xbox_va == 0x00067890) return stub_00067890;
     * if (xbox_va == 0x000ABCDE) return fixed_sub_000ABCDE;
     */

    (void)xbox_va;
    return (recomp_func_t)0;
}

/* ── ICALL failure logging ─────────────────────────────────── */

/*
 * Called when RECOMP_ICALL cannot resolve a target address.
 * This usually means one of:
 *   - A vtable dispatch to an address not in the dispatch table
 *   - A function pointer loaded from uninitialized or corrupt memory
 *   - A kernel thunk address that the bridge doesn't handle
 *
 * During early bring-up you will see many of these. Most are harmless
 * (the ICALL macro pops the dummy return address and continues).
 * Focus on the ones that cause crashes or incorrect behavior.
 */
void recomp_icall_fail_log(uint32_t va)
{
    fprintf(stderr, "[ICALL] Failed to resolve VA 0x%08X (total calls: %llu)\n",
            va, (unsigned long long)g_icall_count);

    /* Dump last 16 call targets from the ring buffer */
    fprintf(stderr, "  Recent ICALL targets:\n");
    for (int i = 0; i < 16; i++) {
        int idx = (g_icall_trace_idx - 16 + i) & 15;
        if (g_icall_trace[idx])
            fprintf(stderr, "    [%2d] 0x%08X\n", i, g_icall_trace[idx]);
    }
    fflush(stderr);
}

/* An indirect call whose target is not code: a null or wild function pointer.
 *
 * Skipping these is right -- calling a data address is worse -- but skipping
 * them *silently* is not. They almost always arrive inside a loop, so the
 * symptom is a hang with no output rather than a diagnosable null vtable call.
 *
 * Rate-limited per address: a spin can produce millions of these, and the
 * useful information is which addresses occur, not how often.
 */
void recomp_icall_not_code_log(uint32_t va)
{
    enum { SLOTS = 16 };
    static uint32_t seen[SLOTS];
    static uint64_t hits[SLOTS];
    static int count;
    int i;

    for (i = 0; i < count; i++)
        if (seen[i] == va)
            break;
    if (i == count) {
        if (count == SLOTS)
            return;
        seen[count] = va;
        hits[count] = 0;
        count++;
    }
    hits[i]++;
    /* Report at 1, 10, 100, 1000 ... rather than once. A single line says a
     * wild pointer was skipped; the progression says it is being skipped in a
     * loop, which is the difference between a curiosity and the reason the
     * title is hung. */
    {
        uint64_t n = hits[i];
        while (n >= 10 && n % 10 == 0)
            n /= 10;
        if (n != 1)
            return;
    }
    fprintf(stderr, "[NULLCALL] ret=%08X arg0=%08X eax=%08X ecx=%08X edx=%08X esi=%08X edi=%08X ebx=%08X"
                    " esp=%08X\n", (unsigned)MEM32(g_esp), (unsigned)MEM32(g_esp+4), (unsigned)g_eax,
            (unsigned)g_ecx, (unsigned)g_edx, (unsigned)g_esi, (unsigned)g_edi, (unsigned)g_ebx, (unsigned)g_esp);
    { uint32_t o = g_esi - 16; int q; if (o < 0x08000000u) { fprintf(stderr, "[NULLOBJ] esi-16:");
      for (q = 0; q < 80; q++) fprintf(stderr, "%s%02X", (q%16==0)?"\n  ":" ", (unsigned)MEM8(o+q));
      fprintf(stderr, "\n"); } }
    fprintf(stderr, "[ICALL] target 0x%08X is not code -- skipped %llu time(s) "
                    "(null or wild function pointer, at call #%llu)\n",
            va, (unsigned long long)hits[i],
            (unsigned long long)g_icall_count);
    fflush(stderr);
}

/* ── Untranslated instructions ───────────────────────────────────────────
 *
 * The lifter emits RECOMP_UNIMPL(text, va) at every instruction it has no
 * translation for, in place of the bare comment it used to leave. The
 * instruction is still a no-op; this only stops the omission being silent.
 * RECOMP_UNIMPL_TRAP=1 aborts at the first hit, at the guest address of the
 * cause rather than wherever the damage surfaces. */
#include <stdlib.h>

int xbox_gdlock_insn(const char *text, uint32_t va);   /* gd1 */
void recomp_unimpl(const char *text, uint32_t va)
{
    if (xbox_gdlock_insn(text, va)) return;   /* gd1: cli/sti */
    static int printed;
    const char *trap = getenv("RECOMP_UNIMPL_TRAP");
    int stop = trap && *trap && *trap != '0';

    if (printed < 50 || stop) {
        printed++;
        fprintf(stderr,
                "[UNIMPL] untranslated instruction REACHED: `%s` at 0x%08X"
                " (a no-op; set RECOMP_UNIMPL_TRAP=1 to stop here)\n",
                text, va);
        fflush(stderr);
    }
    if (stop) abort();
}

/* ── GunValkyrie overrides ───────────────────────────────────────────── */

#include <windows.h>

/* Every round of a spin-wait loop (lift.sh --spin-wait). None yet: when a
 * hang names a loop that waits on hardware, add it to SPIN in lift.sh and
 * log or answer it here, as UC2 did for D3D's fence and the AC97 reset. */
static void iw_spin_wait_hook(uint32_t va)
{
    /* D3D's KickOff flushes the write-back cache (0x100410 bit 16) and
     * waits for the bit to clear. On the console that takes microseconds
     * whatever the GPU is doing; here only the walker cleared it, between
     * commands, so a long boost-blur pass held the game. Memory is coherent
     * and the fence comes from the semaphore ([fs1], after execution), so
     * answering at once is safe. IW_KICK_ACK=0 leaves it to the walker. */
    if (va == 0x0019DD4Au || va == 0x0019DCBAu) {
        static int on = -1;
        extern void xbox_Nv2aAckKick(void);
        if (on < 0)
            on = !(getenv("IW_KICK_ACK") && getenv("IW_KICK_ACK")[0] == '0');
        if (on) {
            xbox_Nv2aAckKick();
            return;
        }
    }
    static __declspec(thread) uint64_t n;
    static __declspec(thread) uint32_t last_va;

    if (va != last_va) {
        last_va = va;
        n = 0;
    }
    n++;
    if (n != 1000 && n != 100000 && n % 10000000 != 0)
        return;
    fprintf(stderr, "[spin] %08X round %llu tid %lu: eax %08X ecx %08X edx %08X"
                    " esi %08X edi %08X\n",
            va, (unsigned long long)n, GetCurrentThreadId(), g_eax, g_ecx,
            g_edx, g_esi, g_edi);
    fflush(stderr);
}

/* CRI SJ's default error callback (0x00141950, "SJ Ver.6.02") is `jmp $`;
 * sub_00141DE0 puts it in every ring buffer it makes (+0x28, its argument at
 * +0x2C). CRI's server thread called it in an attract-demo run and spun with
 * the guest CPU from then on: the game crawled at 0-4 fps (2026-12-22, stall
 * report: thread in 0x141950 from sub_0014AED0). Murakumo's CRI froze the
 * same way (kusanagi fdc46a1). Log the error and return instead, as a
 * callback that reports does; IW_CRI_TRAP=1 restores the spin. */
void sub_00141950(void)
{
    static volatile LONG n;
    uint32_t sp = g_esp, i;
    if (InterlockedIncrement(&n) <= 8) {
        fprintf(stderr, "[IW] CRI SJ error: arg %08X code %08X %08X tid %lu ret %08X\n  stack:",
                MEM32(sp + 4), MEM32(sp + 8), MEM32(sp + 12), GetCurrentThreadId(), MEM32(sp));
        for (i = 4; i < 0x180; i += 4) {
            uint32_t v = MEM32(sp + i);
            if (v >= 0x00011000u && v < 0x001A0000u) fprintf(stderr, " %08X", v);
        }
        fprintf(stderr, "\n");
        fflush(stderr);
    }
    if (getenv("IW_CRI_TRAP") && getenv("IW_CRI_TRAP")[0] == '1')
        for (;;) Sleep(1000);
    g_esp += 4;
}

/* DirectSound's wait for a stopping voice (CMcpxVoiceClient, ecx = voice):
 *
 *   while ((voice->flags & 1) && (voice->flags & 0x8000)) ;
 *
 * The stop (0x194510) sets 0x8000 at raised IRQL; the timer DPC
 * (sub_0019312D -> sub_00192C37) walks the mixbin voice lists, and the
 * voice's own callback unlinks it and clears 0x8000. On the console the
 * waiting thread cannot run again until that whole DPC has finished. Here
 * it runs alongside, so it saw the flag clear while the DPC was still
 * between the callback and `mov edi, [edi]`, went on to free or reuse the
 * voice, and the DPC followed a link through the dead voice: it looped on
 * it for ever (thousands of "R6025 pure virtual function call", every
 * vblank stopped) and then faulted reading MMIO garbage (0xFE0001C0,
 * fh4_mis, 2026-12-23; the same DPC spin froze a run on 2026-12-14).
 *
 * So after the flag clears, take and drop DISPATCH_LEVEL: with GDLOCK on
 * (main.c) that waits for the running DPC to let go of the dispatch lock,
 * which is the guarantee the console gave for free. IW_DS_WAIT=0 restores
 * the bare spin.
 *
 * That holds with the flags already clear, too: a voice that ends by itself
 * has both cleared inside the DPC's callback, so a stop that came just then
 * skipped the wait and freed the voice under the DPC all the same (same
 * R6025 loop and 0xFE0001C0 fault, on the briefing screen, 2026-12-30). */
void sub_00193DEE(void)
{
    static int on = -1;
    uint32_t v = g_ecx;
    if (on < 0) { const char *e = getenv("IW_DS_WAIT"); on = !(e && e[0] == '0'); }
    if (MEM16(v + 0x12) & 1)
        while (MEM16(v + 0x12) & 0x8000)
            SwitchToThread();
    if (on) {
        extern unsigned char __fastcall xbox_KfRaiseIrql(unsigned char);
        extern void __fastcall xbox_KfLowerIrql(unsigned char);
        static int trace = -1;
        static volatile LONG calls, blocked;
        LARGE_INTEGER t0, t1, f;
        unsigned char old;
        if (trace < 0) { const char *e = getenv("IW_DS_TRACE"); trace = e && e[0] == '1'; }
        if (trace) QueryPerformanceCounter(&t0);
        old = xbox_KfRaiseIrql(2);   /* DISPATCH_LEVEL */
        xbox_KfLowerIrql(old);
        if (trace) {
            LONG c = InterlockedIncrement(&calls), b;
            QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&f);
            b = (t1.QuadPart - t0.QuadPart) * 1000000 / f.QuadPart > 20
                ? InterlockedIncrement(&blocked) : blocked;
            if (c % 200 == 0)
                fprintf(stderr, "[IW] voice stop waits %ld, %ld blocked on a running DPC\n", c, b);
        }
    }
    g_esp += 4;   /* ret */
}

/* CRI's lock (enter 0x00140120, leave 0x00140160) and its server pass
 * (0x00145B70, which moves the streams and the 16 voices at 0x2808A0 along).
 * The lock is only a count, a raise to priority 15 and the resume of an idle
 * counter at priority 2: on the console that keeps the server (priority 1)
 * off the CPU until the leave, even while the holder is blocked, and the
 * main thread (0) never runs in the middle of a pass. Here two things broke
 * that. A thread hands the guest CPU over at a kernel call once its 4 ms are
 * up, whatever the priorities; and a server that starved for 50 ms behind
 * the counter was let in while the main thread, holding the lock, waited
 * with a voice half made. The game closed on a divide by zero (the voice's
 * sample rate) or a read through its null sound object: 2 of 9 runs through
 * the menus, 2026-12-30.
 *
 * So both keep the guest CPU until they are done ([ny1]), and a pass that
 * finds another thread in the lock leaves that round out, as CRI itself does
 * for a pass already under way. After 100 rounds in a row it goes ahead.
 * IW_CRI_NOYIELD=0 turns both off. */
extern void sub_00140120_gen(void);
extern void sub_00140160_gen(void);
extern void sub_00145B70_gen(void);
extern int xbox_KernelNoYield(int on);
static __declspec(thread) int t_cri_depth, t_cri_locks;
static volatile LONG s_cri_lockers;     /* threads inside the lock */

static int cri_on(void)
{
    static int on = -1;
    if (on < 0) { const char *e = getenv("IW_CRI_NOYIELD"); on = !(e && e[0] == '0'); }
    return on;
}

static void cri_hold(void)
{
    if (t_cri_depth++ == 0 && cri_on())
        xbox_KernelNoYield(1);
}

static void cri_let_go(void)
{
    if (t_cri_depth > 0 && --t_cri_depth == 0)
        xbox_KernelNoYield(0);
}

void sub_00140120(void)
{
    cri_hold();
    if (t_cri_locks++ == 0) InterlockedIncrement(&s_cri_lockers);
    sub_00140120_gen();
}

void sub_00140160(void)
{
    sub_00140160_gen();
    if (t_cri_locks > 0 && --t_cri_locks == 0) InterlockedDecrement(&s_cri_lockers);
    cri_let_go();
}

void sub_00145B70(void)
{
    static volatile LONG in_a_row, told;
    if (cri_on() && s_cri_lockers > (t_cri_locks > 0)
        && InterlockedIncrement(&in_a_row) <= 100) {
        LONG n = InterlockedIncrement(&told);
        if (n <= 5 || n % 500 == 0)
            fprintf(stderr, "[IW] CRI pass left out: another thread has its lock (%ld so far)\n", n);
        g_eax = 0;
        g_esp += 4;   /* ret */
        return;
    }
    InterlockedExchange(&in_a_row, 0);
    cri_hold();
    sub_00145B70_gen();
    cri_let_go();
}

/* Called from main.c just before the lifted entry point. */
void iw_manual_init(void)
{
    extern void (*g_xbox_spin_wait_hook)(uint32_t va);
    g_xbox_spin_wait_hook = iw_spin_wait_hook;
}
