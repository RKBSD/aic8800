#!/bin/sh
# create_stubs.sh — Create minimal Linux kernel header stubs
# All types and macros are provided by compat.h (force-included via -include).
# These stubs just need to exist so #include <linux/xxx.h> doesn't fail.

STUBS=/home/virusv/rk3528a-freebsd/aic8800/aicfw-usermode/stubs

# Template for empty header
make_stub() {
    local dir=$(dirname "$1")
    mkdir -p "$STUBS/$dir"
    if [ ! -f "$STUBS/$1" ]; then
        echo "/* stub */" > "$STUBS/$1"
    fi
}

# Linux kernel headers
for h in \
    linux/module.h linux/kernel.h linux/interrupt.h \
    linux/device.h linux/dmapool.h linux/skbuff.h \
    linux/slab.h linux/vmalloc.h linux/printk.h \
    linux/errno.h linux/string.h linux/types.h \
    linux/random.h linux/delay.h linux/etherdevice.h \
    linux/rtnetlink.h linux/ctype.h linux/io.h \
    linux/fs.h linux/version.h linux/netdevice.h \
    linux/list.h linux/spinlock.h linux/semaphore.h \
    linux/wait.h linux/workqueue.h linux/timer.h \
    linux/sched.h linux/mutex.h linux/atomic.h \
    linux/completion.h linux/kthread.h linux/sort.h \
    linux/firmware.h linux/uaccess.h linux/if_ether.h \
    linux/if_arp.h linux/ip.h linux/udp.h linux/tcp.h \
    linux/inetdevice.h linux/netlink.h linux/kmod.h \
    linux/pm_wakeup.h linux/signal.h linux/tracepoint.h \
    linux/init.h linux/pci.h linux/usb.h \
    linux/platform_device.h linux/rfkill-wlan.h \
    linux/wireless.h linux/if_pppox.h linux/atalk.h \
    linux/bits.h linux/bitops.h linux/memory.h \
    linux/moduleparam.h linux/pm_wakeirq.h \
    linux/pm.h linux/string_helpers.h linux/seq_file.h \
    linux/ieee80211.h linux/nl80211.h \
    linux/proc_fs.h linux/kobject.h linux/kref.h \
    linux/of.h linux/sizes.h linux/jiffies.h \
    linux/irq.h linux/export.h linux/compiler.h \
    linux/err.h linux/bug.h linux/cache.h \
    linux/log2.h linux/math64.h linux/time.h \
    linux/ioport.h linux/scatterlist.h linux/dma-mapping.h \
    linux/mm.h linux/page-flags.h linux/highmem.h \
    linux/gfp.h linux/swap.h linux/pagemap.h \
    linux/sched/signal.h linux/sched/rt.h linux/sched/types.h \
    linux/wireless.h \
    ; do
    make_stub "$h"
done

# Net headers
for h in \
    net/cfg80211.h net/ieee80211_radiotap.h net/ip.h \
    net/ipx.h net/iw_handler.h net/mac80211.h \
    net/netlink.h net/sock.h net/tcp.h \
    ; do
    make_stub "$h"
done

# UAPI headers
for h in \
    uapi/linux/if_arp.h uapi/linux/if_ether.h \
    uapi/linux/in.h uapi/linux/ip.h uapi/linux/tcp.h \
    uapi/linux/sched/types.h \
    ; do
    make_stub "$h"
done

# ASM headers
for h in \
    asm/unaligned.h asm/io.h asm/barrier.h asm/cacheflush.h \
    asm-generic/unaligned.h \
    ; do
    make_stub "$h"
done

# Mach headers (some FullMAC files include these)
for h in \
    mach/jzmmc.h \
    asm/mach/jzmmc.h \
    ; do
    make_stub "$h"
done

echo "Stub headers created in $STUBS"
