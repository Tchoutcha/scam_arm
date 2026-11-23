# Noyau SCAM pour arm64 (Raspberry Pi 5)

Patch unique (14 fichiers, 750 lignes) sur le noyau Raspberry Pi `rpi-6.18.y`
(base : commit 7bc8e3ebb de https://github.com/raspberrypi/linux).

Contenu : compteur de partage ARM `L1D_CACHE_INVAL` (événement 0x48, remplace XSNP_HITM d'Intel),
SCAM (`kernel.sched_llc_vs_sched=1`), SCAM v3 (`=3`), mémoire des refus (`kernel.sched_llc_refus_max=3`,
`kernel.sched_llc_refus_jiffies=2`) et calcul optimisé (pas de décision « même cœur », constantes précalculées,
sortie anticipée ; mêmes décisions que le calcul d'origine).

## Appliquer
    git clone --branch rpi-6.18.y https://github.com/raspberrypi/linux.git
    cd linux && git checkout 7bc8e3ebb
    git am ../kernel/scam-arm64-rpi-6.18.patch

## Activer SCAM
    sudo sysctl -w kernel.sched_llc_vs_sched=1 kernel.sched_llc_vs_sched_enable=1
