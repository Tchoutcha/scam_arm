/* SPDX-License-Identifier: GPL-2.0 */
/* arch/arm64/include/asm/pmc_llc.h */
#ifndef _ASM_ARM64_PMC_LLC_H
#define _ASM_ARM64_PMC_LLC_H

#include <linux/types.h>

#ifdef CONFIG_SCHED_PMC_LLC
void pmc_llc_init_cpu(void);
void pmc_llc_read(u64 *loads);
void pmc_llc_reset(void);
#else
static inline void pmc_llc_init_cpu(void) {}
static inline void pmc_llc_read(u64 *loads) {}
static inline void pmc_llc_reset(void) {}
#endif

#endif /* _ASM_ARM64_PMC_LLC_H */
