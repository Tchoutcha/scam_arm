  #ifdef CONFIG_SCHED_PMC_LLC

#include <linux/cpuhotplug.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/percpu.h>
#include <linux/perf_event.h>
#include <linux/printk.h>
#include <linux/smp.h>
#include <linux/string.h>

#include <asm/pmc_llc.h>

/*
 * ARM64 PMU event:
 * L1D_CACHE_INVAL, raw event code 0x48.
 *
 * The event is configured independently on each CPU.
 *
 * IMPORTANT: pmc_llc_init_cpu() and pmc_llc_reset() are called by
 * kernel/sched/fair.c through on_each_cpu(), i.e. in IPI (atomic) context.
 * perf_event_create_kernel_counter() allocates memory and
 * perf_event_release_kernel() takes mutexes: neither can run there
 * (see the comment in kernel/watchdog_perf.c: "memory will be allocated,
 * call this in a per-CPU kthread").
 *
 * So the perf event is created / released by CPU hotplug callbacks
 * (sleepable context, running on the target CPU), and init_cpu / reset
 * only manage the delta snapshot, which is atomic-safe.
 */
#define ARM64_L1D_CACHE_INVAL_EVENT  0x48

static DEFINE_PER_CPU(struct perf_event *, pmc_llc_event);
static DEFINE_PER_CPU(u64, pmc_prev_l1d_cache_inval);

/*
 * pmc_llc_init_cpu - take the baseline snapshot on the current CPU.
 *
 * Atomic-safe (called from an IPI). Must run before pmc_llc_read().
 */
void pmc_llc_init_cpu(void)
{
	struct perf_event *event;
	u64 initial_count = 0;

	event = this_cpu_read(pmc_llc_event);
	if (!event ||
	    perf_event_read_local(event, &initial_count, NULL, NULL))
		initial_count = 0;

	/* Baseline for subsequent delta measurements. */
	this_cpu_write(pmc_prev_l1d_cache_inval, initial_count);
}

/*
 * pmc_llc_read - read the event delta since the previous call.
 *
 * @loads: output counter delta
 *
 * The scheduler calls this from its context-switch path.
 * The caller must prevent migration/preemption while reading the
 * per-CPU event and its previous snapshot.
 */
void pmc_llc_read(u64 *loads)
{
	struct perf_event *event;
	u64 current_count = 0;
	u64 previous_count;
	int ret;

	*loads = 0;

	event = this_cpu_read(pmc_llc_event);
	if (!event)
		return;

	ret = perf_event_read_local(event, &current_count, NULL, NULL);
	if (ret)
		return;

	previous_count = this_cpu_read(pmc_prev_l1d_cache_inval);

	*loads = current_count - previous_count;

	this_cpu_write(pmc_prev_l1d_cache_inval, current_count);
}

/*
 * pmc_llc_reset - clear the snapshot on the current CPU.
 *
 * Atomic-safe (called from an IPI). The perf event is NOT released here:
 * it stays alive until the CPU goes offline. While tracking is disabled,
 * core.c does not call pmc_llc_read().
 */
void pmc_llc_reset(void)
{
	this_cpu_write(pmc_prev_l1d_cache_inval, 0);
}

/* CPU hotplug "online": sleepable context, runs on @cpu. */
static int pmc_llc_cpu_online(unsigned int cpu)
{
	struct perf_event_attr attr;
	struct perf_event *event;

	/* Avoid creating the event twice on the same CPU. */
	if (per_cpu(pmc_llc_event, cpu))
		return 0;

	memset(&attr, 0, sizeof(attr));

	attr.type = PERF_TYPE_RAW;
	attr.size = sizeof(attr);
	attr.config = ARM64_L1D_CACHE_INVAL_EVENT;

	/* Start counting immediately, in user and kernel mode. */
	attr.disabled = 0;
	attr.exclude_user = 0;
	attr.exclude_kernel = 0;
	attr.exclude_hv = 1;

	/* Keep this event scheduled on the CPU rather than multiplexing it. */
	attr.pinned = 1;

	event = perf_event_create_kernel_counter(&attr, cpu, NULL, NULL, NULL);
	if (IS_ERR(event)) {
		pr_err("sched_pmc_llc: cannot create L1D_CACHE_INVAL event on CPU %u: %ld\n",
		       cpu, PTR_ERR(event));
		per_cpu(pmc_llc_event, cpu) = NULL;
		per_cpu(pmc_prev_l1d_cache_inval, cpu) = 0;
		return 0;	/* not fatal: pmc_llc_read() returns 0 */
	}

	per_cpu(pmc_prev_l1d_cache_inval, cpu) = 0;
	per_cpu(pmc_llc_event, cpu) = event;
	pr_info("sched_pmc_llc: CPU %u: L1D_CACHE_INVAL (0x%x) ready\n",
		cpu, ARM64_L1D_CACHE_INVAL_EVENT);
	return 0;
}

/* CPU hotplug "offline": sleepable context, runs on @cpu. */
static int pmc_llc_cpu_offline(unsigned int cpu)
{
	struct perf_event *event = per_cpu(pmc_llc_event, cpu);

	/* Clear the pointer before releasing the event. */
	per_cpu(pmc_llc_event, cpu) = NULL;
	per_cpu(pmc_prev_l1d_cache_inval, cpu) = 0;

	if (event)
		perf_event_release_kernel(event);
	return 0;
}

/*
 * late_initcall: the arm_pmu driver must have probed before a PERF_TYPE_RAW
 * event can be created. cpuhp_setup_state() also runs the online callback
 * on every CPU that is already up.
 */
static int __init pmc_llc_setup(void)
{
	int ret;

	ret = cpuhp_setup_state(CPUHP_AP_ONLINE_DYN, "sched/pmc_llc:online",
				pmc_llc_cpu_online, pmc_llc_cpu_offline);
	return ret < 0 ? ret : 0;
}
late_initcall(pmc_llc_setup);

#endif /* CONFIG_SCHED_PMC_LLC */
