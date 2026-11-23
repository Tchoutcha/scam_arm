#ifdef CONFIG_SCHED_PMC_LLC

#include <linux/percpu.h>
#include <asm/msr.h>
#include <linux/cpuhotplug.h>
#include <linux/init.h>
#include <asm/pmc_llc.h>

/* IA32_PERFEVTSELx MSRs */
#define MSR_PERFEVTSEL0		0x186
// #define MSR_PERFEVTSEL1		0x187

/* IA32_PMCx MSRs */
#define MSR_PMC0		0xC1
// #define MSR_PMC1		0xC2

/*
 * RDPMC indices for general-purpose counters.
 * Counter N is addressed as N (0-based) via RDPMC.
 */
#define RDPMC_XSNP_HITM 		0	/* maps to PMC0 */
// #define RDPMC_LLC_LOADS		0	/* maps to PMC0 */
// #define RDPMC_LLC_MISSES	1	/* maps to PMC1 */

/*
 * MEM_LOAD_RETIRED.L3_HIT  - event 0xD1, umask 0x04
 * MEM_LOAD_RETIRED.L3_MISS - event 0xD1, umask 0x20
 *
 * Bits:
 *   [7:0]   event code
 *   [15:8]  umask
 *   [16]    USR (count in user mode)
 *   [17]    OS  (count in kernel mode)
 *   [22]    EN  (enable counter)
 */
#define XSNP_HITM_SEL   ((1ULL << 22) | (1ULL << 17) | (1ULL << 16) | \
                         (0x04ULL << 8) | 0xD2ULL)
// #define LLC_LOADS_SEL	((1ULL << 22) | (1ULL << 17) | (1ULL << 16) | (0x04ULL << 8) | 0xD1ULL)
// #define LLC_MISSES_SEL	((1ULL << 22) | (1ULL << 17) | (1ULL << 16) | (0x20ULL << 8) | 0xD1ULL)

/* Per-CPU previous counter snapshots for delta computation */
// static DEFINE_PER_CPU(u64, pmc_llc_prev_loads);
static DEFINE_PER_CPU(u64, pmc_prev_xsnp_hitm);
// static DEFINE_PER_CPU(u64, pmc_llc_prev_misses);

/*
 * rdpmc_read - read a PMC via RDPMC instruction
 * @idx: counter index (0-based general-purpose counter number)
 *
 * RDPMC is significantly faster than RDMSR: non-serializing, no VM-exit
 * on bare metal, and does not require ring-0 when CR4.PCE is set.
 *
 * The hardware counter is 48 bits wide; upper 16 bits of edx are
 * sign-extended from bit 47 and masked off here.
 */
static __always_inline u64 rdpmc_read(u32 idx)
{
	u32 lo, hi;

	asm volatile("rdpmc" : "=a"(lo), "=d"(hi) : "c"(idx));
	return ((u64)(hi & 0xFFFF) << 32) | lo;
}

/*
 * pmc_llc_init_cpu - initialize LLC PMCs on the current CPU
 *
 * Zeros both counters, programs the event selectors, and initialises
 * the per-CPU snapshots. Must be called once per CPU before any call
 * to pmc_llc_read().
 */
void pmc_llc_init_cpu(void)
{
	wrmsrl(MSR_PMC0, 0ULL);
	// wrmsrl(MSR_PMC1, 0ULL);

	wrmsrl(MSR_PERFEVTSEL0, XSNP_HITM_SEL);
	// wrmsrl(MSR_PERFEVTSEL1, LLC_MISSES_SEL);

	__this_cpu_write(pmc_prev_xsnp_hitm,  0ULL);
	// __this_cpu_write(pmc_llc_prev_misses, 0ULL);
}

/*
 * pmc_llc_read - read LLC hit/miss deltas since the last call
 * @loads:  out — number of LLC loads (hits) in the interval
 * @misses: out — number of LLC misses in the interval
 *
 * Hot path: two RDPMC instructions + four per-CPU memory accesses.
 * No WRMSR, no counter reset. Overflow-safe: unsigned subtraction
 * wraps correctly across the 48-bit hardware rollover boundary,
 * provided the call interval stays well below 2^48 events.
 *
 * Must be called with preemption disabled (scheduler context satisfies
 * this) to ensure per-CPU snapshot consistency.
 */
void pmc_llc_read(u64 *loads)
{
	u64 cur_loads  = rdpmc_read(RDPMC_XSNP_HITM);
	// u64 cur_misses = rdpmc_read(RDPMC_LLC_MISSES);

	*loads  = cur_loads  - __this_cpu_read(pmc_prev_xsnp_hitm);
	// *misses = cur_misses - __this_cpu_read(pmc_llc_prev_misses);

	__this_cpu_write(pmc_prev_xsnp_hitm,  cur_loads);
	// __this_cpu_write(pmc_llc_prev_misses, cur_misses);
}

/*
 * pmc_llc_reset - disable and zero LLC PMCs on the current CPU
 *
 * Disables event selectors before zeroing counters to avoid counting
 * during the reset window. Also clears the per-CPU snapshots so that
 * a subsequent pmc_llc_init_cpu() starts from a clean state.
 */
void pmc_llc_reset(void)
{
	wrmsrl(MSR_PERFEVTSEL0, 0ULL);
	// wrmsrl(MSR_PERFEVTSEL1, 0ULL);
	wrmsrl(MSR_PMC0, 0ULL);
	// wrmsrl(MSR_PMC1, 0ULL);

	__this_cpu_write(pmc_prev_xsnp_hitm,  0ULL);
	// __this_cpu_write(pmc_llc_prev_misses, 0ULL);
}

#endif /* CONFIG_SCHED_PMC_LLC */
