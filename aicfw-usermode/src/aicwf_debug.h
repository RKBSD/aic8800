/*
 * aicwf_debug.h — Logging macros for AIC FullMAC driver (user-space version)
 */
#ifndef AICWF_DEBUG_H
#define AICWF_DEBUG_H

#include <stdio.h>

/* Log levels */
#define LOGERROR    0x01
#define LOGINFO     0x02
#define LOGDEBUG    0x04
#define LOGTRACE    0x08
#define LOGFW       0x10

/* Global debug level */
extern int aicwf_dbg_level;

#define AICWFDBG(level, fmt, ...) do { \
    if (aicwf_dbg_level & (level)) \
        fprintf(stderr, "[aicwf] " fmt, ##__VA_ARGS__); \
} while(0)

#define AICWFDBG_LIMIT(level, fmt, ...) AICWFDBG(level, fmt, ##__VA_ARGS__)

/* RWNX debug macros */
#define RWNX_DBG(fmt, ...)      fprintf(stderr, "[rwnx] " fmt, ##__VA_ARGS__)
#define RWNX_FN_ENTRY_STR       ""

/* Flow control for debug: define to enable */
#if 0
#define CONFIG_AICWF_DEBUG
#endif

#endif /* AICWF_DEBUG_H */
