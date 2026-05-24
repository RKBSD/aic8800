/*
 * compat.h — Linux kernel API compatibility layer for user-space
 *
 * Force-included via -include before every FullMAC .c file.
 * Provides all types, macros, and stubs needed to compile kernel code in userspace.
 */
#ifndef COMPAT_H
#define COMPAT_H

/* ============================================================
 * 0. Standard C / POSIX headers
 * ============================================================ */
#include <sys/types.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <sys/queue.h>
#include <sys/endian.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>

/* ============================================================
 * 1. Basic Linux kernel integer types
 * ============================================================ */
typedef uint8_t   u8;
typedef uint16_t  u16;
typedef uint32_t  u32;
typedef uint64_t  u64;
typedef int8_t    s8;
typedef int16_t   s16;
typedef int32_t   s32;
typedef int64_t   s64;

typedef uint8_t   __u8;
typedef uint16_t  __u16;
typedef uint32_t  __u32;
typedef uint64_t  __u64;
typedef int8_t    __s8;
typedef int16_t   __s16;
typedef int32_t   __s32;
typedef int64_t   __s64;

typedef unsigned long  ulong;
typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;

/* __le16 / __le32 / __be16 / __be32 etc */
typedef uint16_t __le16;
typedef uint16_t __be16;
typedef uint32_t __le32;
typedef uint32_t __be32;
typedef uint64_t __le64;
typedef uint64_t __be64;

#ifndef __user
#define __user
#endif
#ifndef __iomem
#define __iomem
#endif

/* Kernel inline variants */
#define __INLINE static inline

/* Hardware profiling stubs */
#define SW_PROF_CHAN_CTXT_CFM_HDL_BIT 0

/* Radiotap constants (monitor mode, not needed for POC) */
#define RADIOTAP_HDR_MAX_LEN 256
#define RADIOTAP_HDR_VEND_MAX_LEN 64
#define UNSUP_RX_VEC_DATA_LEN 0
#ifndef __rcu
#define __rcu
#endif

/* Kernel version (make all compat code paths use newest API) */
#define KERNEL_VERSION(a,b,c) (((a) << 16) + ((b) << 8) + (c))
#define LINUX_VERSION_CODE KERNEL_VERSION(6,3,0)

/* ============================================================
 * 2. Memory allocation
 * ============================================================ */
typedef int gfp_t;
#define GFP_KERNEL  0
#define GFP_ATOMIC  1
#define GFP_DMA     2
#define GFP_NOWAIT  3

#define kmalloc(sz, flags)      malloc(sz)
#define kzalloc(sz, flags)      calloc(1, sz)
#define kfree(p)                free(p)
#define vmalloc(sz)             malloc(sz)
#define vfree(p)                free(p)
#define kcalloc(n, sz, flags)   calloc(n, sz)
#define krealloc(p, sz, flags)  realloc(p, sz)
#define kmalloc_array(n, sz, f) calloc(n, sz)

#define __GFP_ZERO  0x01
#define __GFP_NOWARN 0x02

/* ============================================================
 * 3. Synchronization primitives
 * ============================================================ */

/* spinlock → pthread_mutex */
typedef pthread_mutex_t spinlock_t;
#define spin_lock_init(l)       pthread_mutex_init(l, NULL)
#define spin_lock(l)            pthread_mutex_lock(l)
#define spin_unlock(l)          pthread_mutex_unlock(l)
#define spin_lock_bh(l)         pthread_mutex_lock(l)
#define spin_unlock_bh(l)       pthread_mutex_unlock(l)
#define spin_lock_irqsave(l, f) do { (void)(f); pthread_mutex_lock(l); } while(0)
#define spin_unlock_irqrestore(l, f) do { (void)(f); pthread_mutex_unlock(l); } while(0)
#define spin_lock_irq(l)        pthread_mutex_lock(l)
#define spin_unlock_irq(l)      pthread_mutex_unlock(l)
typedef unsigned long irqflags_t;

/* mutex */
typedef pthread_mutex_t mutex_t;
struct mutex { pthread_mutex_t m; };
#define mutex_init(m)           pthread_mutex_init(m, NULL)
#define mutex_lock(m)           pthread_mutex_lock(m)
#define mutex_unlock(m)         pthread_mutex_unlock(m)
#define mutex_destroy(m)        pthread_mutex_destroy(m)
#define DEFINE_MUTEX(name)      static pthread_mutex_t name = PTHREAD_MUTEX_INITIALIZER

/* semaphore */
/* On FreeBSD with -include, sem_t from <semaphore.h> may not be visible.
 * Declare it manually. */
#ifndef _SEMAPHORE_H_
typedef struct { void *__private; } sem_t;
#endif
typedef struct { sem_t s; } semaphore_t;
#define sema_init(sem, val)     sem_init(&(sem)->s, 0, val)
#define down(sem)               sem_wait(&(sem)->s)
#define down_interruptible(sem) sem_wait(&(sem)->s)
#define up(sem)                 sem_post(&(sem)->s)
#define DEFINE_SEMAPHORE(name)  static semaphore_t name

/* struct semaphore for FullMAC */
struct semaphore { sem_t s; };
typedef struct semaphore semaphore;

/* completion */
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
    bool            done;
} completion_t;
struct completion { pthread_mutex_t mutex; pthread_cond_t cond; bool done; };

#define init_completion(c) do { \
    pthread_mutex_init(&(c)->mutex, NULL); \
    pthread_cond_init(&(c)->cond, NULL); \
    (c)->done = false; \
} while(0)

#define complete(c) do { \
    pthread_mutex_lock(&(c)->mutex); \
    (c)->done = true; \
    pthread_cond_signal(&(c)->cond); \
    pthread_mutex_unlock(&(c)->mutex); \
} while(0)

#define wait_for_completion(c) do { \
    pthread_mutex_lock(&(c)->mutex); \
    while (!(c)->done) \
        pthread_cond_wait(&(c)->cond, &(c)->mutex); \
    pthread_mutex_unlock(&(c)->mutex); \
} while(0)

/* wait_queue */
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
} wait_queue_head_t;

#define init_waitqueue_head(wq) do { \
    pthread_mutex_init(&(wq)->mutex, NULL); \
    pthread_cond_init(&(wq)->cond, NULL); \
} while(0)

/* work_struct / delayed_work → simplified (POC: just execute immediately) */
struct work_struct { void (*func)(struct work_struct *); void *data; };
struct delayed_work { struct work_struct work; unsigned long delay; };
#define INIT_WORK(w, f)         do { (w)->func = (f); (w)->data = NULL; } while(0)
#define INIT_DELAYED_WORK(w, f) INIT_WORK(&(w)->work, f)
#define schedule_work(w)        do { if ((w)->func) (w)->func(w); } while(0)
#define schedule_delayed_work(dw, delay) schedule_work(&(dw)->work)
#define cancel_delayed_work_sync(dw) do {} while(0)
#define cancel_work_sync(w)     do {} while(0)
#define flush_workqueue(wq)     do {} while(0)

/* ============================================================
 * 4. List (use sys/queue.h TAILQ)
 * ============================================================ */
struct list_head {
    struct list_head *next, *prev;
};

#ifdef LIST_HEAD
#undef LIST_HEAD
#endif
#ifdef LIST_HEAD_INIT
#undef LIST_HEAD_INIT
#endif
#define LIST_HEAD_INIT(name) { &(name), &(name) }
#define LIST_HEAD(name) struct list_head name = LIST_HEAD_INIT(name)

static inline void INIT_LIST_HEAD(struct list_head *list) {
    list->next = list;
    list->prev = list;
}

static inline void __list_add(struct list_head *new_,
                              struct list_head *prev,
                              struct list_head *next) {
    next->prev = new_;
    new_->next = next;
    new_->prev = prev;
    prev->next = new_;
}

static inline void list_add(struct list_head *new_, struct list_head *head) {
    __list_add(new_, head, head->next);
}

static inline void list_add_tail(struct list_head *new_, struct list_head *head) {
    __list_add(new_, head->prev, head);
}

static inline void __list_del(struct list_head *prev, struct list_head *next) {
    next->prev = prev;
    prev->next = next;
}

static inline void list_del(struct list_head *entry) {
    __list_del(entry->prev, entry->next);
    entry->next = NULL;
    entry->prev = NULL;
}

static inline int list_empty(const struct list_head *head) {
    return head->next == head;
}

#define list_entry(ptr, type, member) \
    container_of(ptr, type, member)

#define list_first_entry(ptr, type, member) \
    list_entry((ptr)->next, type, member)

#define list_next_entry(pos, member) \
    list_entry((pos)->member.next, typeof(*(pos)), member)

#define list_for_each(pos, head) \
    for (pos = (head)->next; pos != (head); pos = pos->next)

#define list_for_each_safe(pos, n, head) \
    for (pos = (head)->next, n = pos->next; pos != (head); \
         pos = n, n = pos->next)

#define list_for_each_entry(pos, head, member) \
    for (pos = list_first_entry(head, typeof(*pos), member); \
         &pos->member != (head); \
         pos = list_next_entry(pos, member))

#define list_for_each_entry_safe(pos, n, head, member) \
    for (pos = list_first_entry(head, typeof(*pos), member), \
         n = list_next_entry(pos, member); \
         &pos->member != (head); \
         pos = n, n = list_next_entry(n, member))

#define list_for_each_entry_reverse(pos, head, member) \
    for (pos = list_entry((head)->prev, typeof(*pos), member); \
         &pos->member != (head); \
         pos = list_entry(pos->member.prev, typeof(*pos), member))

/* hlist */
struct hlist_node {
    struct hlist_node *next, **pprev;
};
struct hlist_head {
    struct hlist_node *first;
};
#define HLIST_HEAD_INIT { .first = NULL }
#define HLIST_HEAD(name) struct hlist_head name = HLIST_HEAD_INIT
static inline void INIT_HLIST_HEAD(struct hlist_head *h) { h->first = NULL; }
static inline void INIT_HLIST_NODE(struct hlist_node *h) { h->next = NULL; h->pprev = NULL; }
static inline int hlist_empty(const struct hlist_head *h) { return !h->first; }
static inline int hlist_unhashed(const struct hlist_node *h) { return !h->pprev; }

/* ============================================================
 * 5. Atomic operations
 * ============================================================ */
typedef atomic_uint atomic_t;
#define atomic_read(v)      atomic_load(v)
#define atomic_set(v, i)    atomic_store(v, i)
#define atomic_inc(v)       atomic_fetch_add(v, 1)
#define atomic_dec(v)       atomic_fetch_sub(v, 1)
#define atomic_inc_return(v) (atomic_fetch_add(v, 1) + 1)
#define atomic_dec_return(v) (atomic_fetch_sub(v, 1) - 1)
#define atomic_add(i, v)    atomic_fetch_add(v, i)
#define atomic_sub(i, v)    atomic_fetch_sub(v, i)
#define ATOMIC_INIT(i)      (i)

/* ============================================================
 * 6. Kernel utility macros
 * ============================================================ */
#define likely(x)       __builtin_expect(!!(x), 1)
#define unlikely(x)     __builtin_expect(!!(x), 0)
#define ARRAY_SIZE(a)   (sizeof(a) / sizeof((a)[0]))
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))
#define BIT(n)          (1UL << (n))
#define BIT_ULL(n)      (1ULL << (n))
#define BITS_PER_LONG   (sizeof(long) * 8)
#define offsetofend(t, m) (offsetof(t, m) + sizeof(((t *)0)->m))

/* min/max macros */
#define min_t(type, a, b) ({ type __a = (a); type __b = (b); __a < __b ? __a : __b; })
#define max_t(type, a, b) ({ type __a = (a); type __b = (b); __a > __b ? __a : __b; })

/* ============================================================
 * 7. Byte order
 * ============================================================ */
#define cpu_to_le16(v)  htole16(v)
#define le16_to_cpu(v)  le16toh(v)
#define cpu_to_le32(v)  htole32(v)
#define le32_to_cpu(v)  le32toh(v)
#define cpu_to_le64(v)  htole64(v)
#define le64_to_cpu(v)  le64toh(v)
#define cpu_to_be16(v)  htobe16(v)
#define be16_to_cpu(v)  be16toh(v)
#define cpu_to_be32(v)  htobe32(v)
#define be32_to_cpu(v)  be32toh(v)

/* unaligned access */
#define get_unaligned_le16(p)  le16toh(*(const uint16_t *)(p))
#define get_unaligned_le32(p)  le32toh(*(const uint32_t *)(p))
#define put_unaligned_le16(v,p) (*(uint16_t *)(p) = htole16(v))
#define put_unaligned_le32(v,p) (*(uint32_t *)(p) = htole32(v))

/* ============================================================
 * 8. Kernel logging
 * ============================================================ */
#define KERN_ERR    ""
#define KERN_WARNING ""
#define KERN_INFO   ""
#define KERN_DEBUG  ""
#define KERN_NOTICE ""
#define KERN_CRIT   ""

#define printk(fmt, ...)        fprintf(stderr, fmt, ##__VA_ARGS__)
#define pr_err(fmt, ...)        fprintf(stderr, "err: " fmt, ##__VA_ARGS__)
#define pr_warn(fmt, ...)       fprintf(stderr, "warn: " fmt, ##__VA_ARGS__)
#define pr_info(fmt, ...)       fprintf(stderr, "info: " fmt, ##__VA_ARGS__)
#define pr_debug(fmt, ...)      fprintf(stderr, "dbg: " fmt, ##__VA_ARGS__)
#define dev_err(d, fmt, ...)    fprintf(stderr, "dev_err: " fmt, ##__VA_ARGS__)
#define dev_warn(d, fmt, ...)   fprintf(stderr, "dev_warn: " fmt, ##__VA_ARGS__)
#define dev_info(d, fmt, ...)   fprintf(stderr, "dev_info: " fmt, ##__VA_ARGS__)
#define dev_dbg(d, fmt, ...)    fprintf(stderr, "dev_dbg: " fmt, ##__VA_ARGS__)

/* ============================================================
 * 9. Time
 * ============================================================ */
typedef int64_t ktime_t;
#define ktime_get()             ((ktime_t)0)
#define ktime_get_real()        ((ktime_t)0)
#define ktime_get_boottime()    ((ktime_t)0)
#define ktime_ms_delta(l, e)    ((s64)0)
#define ktime_to_ms(kt)         ((s64)(kt))
#define ktime_to_us(kt)         ((s64)(kt))
#define ktime_to_timespec64(kt) ((struct timespec64){0, 0})
#define ktime_get_real_ts64(ts) do { (ts)->tv_sec = 0; (ts)->tv_nsec = 0; } while(0)

struct timespec64 {
    int64_t tv_sec;
    int64_t tv_nsec;
};

/* jiffies */
typedef unsigned long jiffies_t;
#define jiffies                 ((unsigned long)0)
#define msecs_to_jiffies(m)     ((unsigned long)(m))
#define jiffies_to_msecs(j)     ((unsigned int)(j))
#define time_after(a, b)        ((long)((b) - (a)) < 0)
#define time_before(a, b)       time_after(b, a)
#define time_after_eq(a, b)     ((long)((a) - (b)) >= 0)

/* timer */
struct timer_list {
    void (*function)(struct timer_list *);
    unsigned long data;
    unsigned long expires;
};
#define init_timer(t)           do { memset(t, 0, sizeof(*t)); } while(0)
#define setup_timer(t, fn, d)   do { (t)->function = (fn); (t)->data = (unsigned long)(d); } while(0)
#define mod_timer(t, exp)       (0)
#define del_timer(t)            (0)
#define del_timer_sync(t)       (0)
#define timer_pending(t)        (0)

/* ============================================================
 * 10. Module infrastructure
 * ============================================================ */
#define MODULE_LICENSE(x)
#define MODULE_AUTHOR(x)
#define MODULE_DESCRIPTION(x)
#define MODULE_VERSION(x)
#define MODULE_ALIAS(x)
#define MODULE_DEVICE_TABLE(x, y)
#define MODULE_FIRMWARE(x)
#define module_init(x)
#define module_exit(x)
#define EXPORT_SYMBOL(x)
#define EXPORT_SYMBOL_GPL(x)
#define __init
#define __exit
#define __devinit
#define __devexit

#define module_param(name, type, perm)
#define MODULE_PARM_DESC(name, desc)
#define module_param_named(name, var, type, perm)

/* ============================================================
 * 11. Linux version macros
 * ============================================================ */
#define KERNEL_VERSION(a, b, c) (((a) << 16) + ((b) << 8) + (c))
#define LINUX_VERSION_CODE     KERNEL_VERSION(6, 1, 0)

/* ============================================================
 * 12. Kernel infrastructure stubs
 * ============================================================ */
#define in_interrupt()          0
#define in_irq()                0
#define in_hardirq()            0
#define in_softirq()            0
#define in_atomic()             0
#define in_task()               1

#define smp_processor_id()      0
#define get_cycles()            0
#define cpu_to_node(cpu)        0
#define numa_node_id()          0

#define rtnl_lock()             do {} while(0)
#define rtnl_unlock()           do {} while(0)
#define rcu_read_lock()         do {} while(0)
#define rcu_read_unlock()       do {} while(0)
#define synchronize_rcu()       do {} while(0)

/* dma */
#define DMA_BIT_MASK(n)         ((1ULL << (n)) - 1)
typedef uint64_t dma_addr_t;

/* devres / managed resources */
#define devm_kmalloc(dev, sz, gfp)  malloc(sz)
#define devm_kzalloc(dev, sz, gfp)  calloc(1, sz)
#define devm_kfree(dev, p)          free(p)
#define devm_ioremap(dev, off, sz)  NULL
#define devm_ioremap_resource(dev, r) NULL

/* iomem */
#define ioremap(a, s)           NULL
#define iounmap(a)
#define writel(v, a)
#define readl(a)                (0)
#define writew(v, a)
#define readw(a)                (0)
#define writeb(v, a)
#define readb(a)                (0)
#define memcpy_fromio(d, s, n)
#define memcpy_toio(d, s, n)

/* kobject */
struct kobject { int dummy; };
struct device {
    struct kobject kobj;
    void *driver_data;
    const char *init_name;
};

/* pci */
struct pci_dev { struct device dev; int dummy; int irq; };

/* usb */
struct usb_device_descriptor {
    unsigned char  bLength;
    unsigned char  bDescriptorType;
    unsigned short bcdUSB;
    unsigned char  bDeviceClass;
    unsigned char  bDeviceSubClass;
    unsigned char  bDeviceProtocol;
    unsigned char  bMaxPacketSize0;
    unsigned short idVendor;
    unsigned short idProduct;
    unsigned short bcdDevice;
    unsigned char  iManufacturer;
    unsigned char  iProduct;
    unsigned char  iSerialNumber;
    unsigned char  bNumConfigurations;
} __attribute__((packed));

struct usb_device_id {
    unsigned short match_flags;
    unsigned short idVendor;
    unsigned short idProduct;
    unsigned short bcdDevice_lo;
    unsigned short bcdDevice_hi;
    unsigned char  bDeviceClass;
    unsigned char  bDeviceSubClass;
    unsigned char  bDeviceProtocol;
    unsigned char  bInterfaceClass;
    unsigned char  bInterfaceSubClass;
    unsigned char  bInterfaceProtocol;
    unsigned char  bInterfaceNumber;
    unsigned long  driver_info;
} __attribute__((packed));

struct usb_host_config; struct usb_config_descriptor;
struct usb_device {
    struct usb_device_descriptor descriptor;
    struct device dev;
    int speed;
    struct usb_host_config *actconfig;
    int dummy;
};
struct usb_anchor { int dummy; };
/* usb_interface defined below with full definition */

/* platform */
struct platform_device { int dummy; };
struct device_driver { int dummy; };

/* firmware */
struct firmware { const u8 *data; size_t size; };
#define request_firmware(fw, name, dev)     (-1)
#define release_firmware(fw)

/* idr */
#define idr_alloc(idr, ptr, start, end, gfp) (0)
#define idr_remove(idr, id)
#define idr_find(idr, id)                   (NULL)
#define idr_init(idr)
#define idr_destroy(idr)

/* ============================================================
 * 13. Network stubs
 * ============================================================ */
#define ETH_ALEN            6
#define ETH_HLEN            14
#define ETH_FRAME_LEN       1514
#define ETH_P_IP            0x0800
#define ETH_P_ARP           0x0806
#define ETH_P_8021Q         0x8100
#define ETH_P_IPV6          0x86DD

struct net_device_ops;
struct net_device_stats;

struct net_device {
    char    name[16];
    int     ifindex;
    uint8_t perm_addr[ETH_ALEN];  /* permanent MAC address */
    uint8_t dev_addr[ETH_ALEN];
    void    *ieee80211_ptr;
    void    *ml_priv;
    uint32_t mtu;
    uint32_t flags;
    void    *wireless_handlers;
    const struct net_device_ops *netdev_ops;
    void    *rx_handler_data;
    unsigned int priv_flags;
    int      watchdog_timeo;
    bool     needs_free_netdev;
    unsigned int type;
    int      needed_headroom;
    int      hw_features;
    int      reg_state;
};

struct net {
    int dummy;
};

/* ============================================================
 * 14. Socket buffer (skb) — simplified
 * ============================================================ */
struct sk_buff {
    uint8_t     *data;
    uint32_t    len;
    uint32_t    data_len;
    uint8_t     *head;
    uint8_t     *end;
    uint32_t    truesize;
    uint8_t     priority;
    uint8_t     ip_summed;  /* v3: added for compat */
    uint16_t    pkt_type;   /* v3: added for compat */
    uint32_t    mark;
    void        *sk;        /* v3: struct sock placeholder */
    void        *cb;        /* 48-byte control buffer */
    unsigned char cb_buf[48];
    struct sk_buff *next;
    struct sk_buff *prev;
    ktime_t     tstamp;
    struct net_device *dev;
    uint16_t    protocol;
    int         (*destructor)(struct sk_buff *);
};

static inline struct sk_buff *alloc_skb(unsigned int size, gfp_t priority) {
    struct sk_buff *skb = calloc(1, sizeof(*skb) + size);
    if (!skb) return NULL;
    skb->head = (uint8_t *)(skb + 1);
    skb->data = skb->head;
    skb->end  = skb->head + size;
    skb->truesize = sizeof(*skb) + size;
    skb->cb   = skb->cb_buf;
    return skb;
}

static inline struct sk_buff *dev_alloc_skb(unsigned int length) {
    return alloc_skb(length, GFP_ATOMIC);
}

static inline void kfree_skb(struct sk_buff *skb) { free(skb); }
static inline void dev_kfree_skb(struct sk_buff *skb) { free(skb); }
static inline void dev_kfree_skb_any(struct sk_buff *skb) { free(skb); }
static inline void consume_skb(struct sk_buff *skb) { free(skb); }

static inline uint8_t *skb_put(struct sk_buff *skb, unsigned int len) {
    uint8_t *old_tail = skb->data + skb->len;
    skb->len += len;
    return old_tail;
}

static inline uint8_t *skb_push(struct sk_buff *skb, unsigned int len) {
    skb->data -= len;
    skb->len += len;
    return skb->data;
}

static inline void skb_pull(struct sk_buff *skb, unsigned int len) {
    skb->data += len;
    skb->len -= len;
}

static inline void skb_reserve(struct sk_buff *skb, int len) {
    skb->data += len;
}

static inline uint8_t *skb_tail_pointer(const struct sk_buff *skb) {
    return skb->data + skb->len;
}

static inline void skb_set_tail_pointer(struct sk_buff *skb, const int offset) {
    skb->len = offset;
}

static inline unsigned int skb_headroom(const struct sk_buff *skb) {
    return skb->data - skb->head;
}

static inline unsigned int skb_tailroom(const struct sk_buff *skb) {
    return skb->end - skb_tail_pointer(skb);
}

static inline struct sk_buff *_aic_skb_copy(const struct sk_buff *skb, gfp_t gfp_mask) {
    struct sk_buff *n = malloc(sizeof(*skb) + (skb->end - skb->head));
    if (!n) return NULL;
    memcpy(n, skb, sizeof(*skb));
    n->head = (uint8_t *)(n + 1);
    n->data = n->head + (skb->data - skb->head);
    n->end  = n->head + (skb->end - skb->head);
    memcpy(n->head, skb->head, skb->end - skb->head);
    return n;
}

static inline struct sk_buff *skb_copy_expand(struct sk_buff *skb, int h, int t, gfp_t gfp) {
    return _aic_skb_copy(skb, gfp);
}

/* sk_buff_head (queue of skbs) */
struct sk_buff_head {
    struct sk_buff *next;
    struct sk_buff *prev;
    unsigned int qlen;
    spinlock_t lock;
};
#define skb_queue_head_init(q) do { (q)->next = (q)->prev = (struct sk_buff *)q; (q)->qlen = 0; spin_lock_init(&(q)->lock); } while(0)
#define skb_queue_empty(q) ((q)->next == (struct sk_buff *)q)
static inline struct sk_buff *skb_peek(struct sk_buff_head *q) {
    return skb_queue_empty(q) ? NULL : q->next;
}

/* seqlock */
typedef struct { unsigned int sequence; spinlock_t lock; } seqlock_t;
#define seqlock_init(sl) do { (sl)->sequence = 0; spin_lock_init(&(sl)->lock); } while(0)

/* TID_MAX defined by lmac_mac.h enum — don't #define */

static inline unsigned char *skb_put_data(struct sk_buff *skb, const void *data, unsigned int len) {
    unsigned char *tmp = skb_tail_pointer(skb);
    memcpy(tmp, data, len);
    skb_put(skb, len);
    return tmp;
}

/* ============================================================
 * 15. Misc kernel headers (pre-included)
 * ============================================================ */

/* delay */
#define msleep(m)               usleep((m) * 1000)
#define msleep_interruptible(m) usleep((m) * 1000)
#define usleep_range(a, b)      usleep(a)
#define mdelay(m)               usleep((m) * 1000)
#define udelay(u)               usleep(u)
#define ndelay(n)               do {} while(0)

/* string */
#define strlcpy(d, s, n)        do { strncpy(d, s, n); ((char *)(d))[(n)-1] = '\0'; } while(0)
#define strscpy(d, s, n)        do { strncpy(d, s, n); ((char *)(d))[(n)-1] = '\0'; } while(0)

/* random */
#define get_random_bytes(b, n)  do { for (int _i = 0; _i < (int)(n); _i++) ((u8 *)(b))[_i] = rand(); } while(0)
#define prandom_u32()           ((u32)rand())
#define get_random_int()        ((int)rand())

/* socket / net stubs */
struct sock { int dummy; };
struct socket { int dummy; };
#define sock_hold(sk)
#define sock_put(sk)

/* ctype */
#include <ctype.h>

/* Ensure errno values are visible with -std=gnu11 */
#ifndef EINTR
#define EINTR            4
#endif
#ifndef ENOMEM
#define ENOMEM          12
#endif
#ifndef ENOTSUPP
#define ENOTSUPP        45
#endif
#ifndef EIO
#define EIO              5
#endif
#ifndef EMSGSIZE
#define EMSGSIZE        122
#endif
#ifndef EINVAL
#define EINVAL          22
#endif
#ifndef ENODEV
#define ENODEV          19
#endif
#ifndef EBUSY
#define EBUSY           16
#endif
#ifndef EAGAIN
#define EAGAIN          35
#endif
#ifndef ENOLINK
#define ENOLINK         67
#endif
#ifndef EOPNOTSUPP
#define EOPNOTSUPP      45
#endif
#ifndef ETIMEDOUT
#define ETIMEDOUT       60
#endif

/* tracepoint */
#define trace_mgmt_rx(...)
#define trace_mgmt_tx(...)
#define CREATE_TRACE_POINTS
#define TRACE_SYSTEM rwnx
#define TRACE_INCLUDE_FILE rwnx_events
#define TRACE_EVENT(name, ...)
#define DEFINE_EVENT(template, name, ...)
#define DECLARE_EVENT_CLASS(name, ...)
#define TP_PROTO(...)
#define TP_ARGS(...)
#define TP_STRUCT__entry(...)
#define TP_fast_assign(...)
#define TP_printk(...)
#define __field(type, item)
#define __array(type, item, len)
#define __dynamic_array(type, item, len)
#define trace_seq_printf(...) 0
#define trace_seq_putc(...) 0

/* kobject / sysfs */
#define kobject_uevent(kobj, action)

/* kmod */
#define request_module(mod...)  (0)

/* pm */
#define pm_stay_awake(dev)
#define pm_relax(dev)
#define pm_wakeup_event(dev, msec)
#define device_init_wakeup(dev, val)
#define wakeup_source_init(ws, name)
#define wakeup_source_trash(ws)
#define __pm_wakeup_event(ws, msec)
#define pm_system_wakeup()

/* scheduling */
#define cond_resched()
#define schedule()
#define yield()

/* init */
#define late_initcall(x)
#define subsys_initcall(x)
#define __refdata
#define __initdata

/* io */
#define iowrite32(v, a)
#define ioread32(a)             (0)

/* debugfs */
struct dentry { int dummy; };
#define debugfs_create_dir(n, p)        ((struct dentry *)1)
#define debugfs_create_file(n, m, p, d, f) ((struct dentry *)1)
#define debugfs_create_u32(n, m, p, d)  ((struct dentry *)1)
#define debugfs_remove(d)
#define debugfs_remove_recursive(d)

/* netlink */
struct netlink_kernel_cfg { int dummy; };
static inline struct sock *init_netlink(int dummy) { return NULL; }
#define netlink_kernel_release(sk)
#define netlink_kernel_create(net, unit, cfg) (NULL)

/* wireless extensions */
struct iw_request_info { int dummy; };

/* RF kill */
struct rfkill { int dummy; };
#define rfkill_alloc(n, p, t, ops, cb)  (NULL)
#define rfkill_register(rf)             (0)
#define rfkill_unregister(rf)
#define rfkill_destroy(rf)
#define rfkill_set_hw_state(rf, blocked)
#define rfkill_set_sw_state(rf, blocked)

/* kthread */
/* task_struct and current defined below in task states section */
#define kthread_run(fn, data, fmt, ...) (NULL)
#define kthread_stop(tsk)               (0)
#define kthread_should_stop()           (0)

/* sorting */
#define sort(base, num, sz, cmp, swap)  qsort(base, num, sz, cmp)

/* signal */
#define send_sig(sig, tsk, priv)        (0)
#define allow_signal(sig)
#define SIGKILL 9

/* open firmware */
struct device_node { int dummy; };
#define of_match_device(tbl, dev)       (NULL)
#define of_match_ptr(ptr)               (NULL)
#define of_device_get_match_data(dev)   (NULL)
#define of_find_property(dn, name, l)   (NULL)
#define of_property_read_u32(dn, name, v) (-1)

/* irq */
#define IRQF_TRIGGER_RISING 1
#define IRQF_TRIGGER_FALLING 2
#define IRQF_ONESHOT 4
#define IRQF_SHARED 8
typedef int irqreturn_t;
#define IRQ_NONE 0
#define IRQ_HANDLED 1
#define IRQ_RETVAL(x) ((x) ? IRQ_HANDLED : IRQ_NONE)
#define IRQ_NOTCONNECTED 0
#define request_threaded_irq(irq, h, th, f, n, d) (0)
#define free_irq(irq, dev)
#define enable_irq(irq)
#define disable_irq(irq)
#define disable_irq_nosync(irq)

/* mmc / sdio */
struct mmc_host { int dummy; };
struct sdio_func { int dummy; };
struct mmc_card { int dummy; };
struct sdio_device_id { int dummy; };

/* scatterlist */
struct scatterlist {
    unsigned long   page_link;
    unsigned int    offset;
    unsigned int    length;
    dma_addr_t      dma_address;
};

/* page */
struct page { int dummy; };

/* dma_pool */
struct dma_pool { int dummy; };
#define dma_pool_create(n, d, s, a, b)  (NULL)
#define dma_pool_destroy(p)
#define dma_pool_alloc(p, f, h)         (NULL)
#define dma_pool_free(p, v, h)
#define dma_pool_zalloc(p, f, h)        (NULL)

/* DMA */
#define dma_map_single(d, p, s, dir)    (0)
#define dma_unmap_single(d, a, s, dir)
#define dma_map_page(d, p, o, s, dir)   (0)
#define dma_unmap_page(d, a, s, dir)
#define DMA_TO_DEVICE   1
#define DMA_FROM_DEVICE 2
#define DMA_BIDIRECTIONAL 0
#define dma_set_mask_and_coherent(dev, mask) (0)
#define dma_set_coherent_mask(dev, mask) (0)

/* ============================================================
 * 16. ipc_host.h needs these
 * ============================================================ */
/* ============================================================
 * 17. WLAN_EID constants (must be before cfg80211_shim.h)
 * ============================================================ */
#define WLAN_EID_EXTENSION              255
#define WLAN_EID_EXT_HE_CAPABILITY      35
#define WLAN_EID_EXT_HE_OPERATION       36

/* ============================================================
 * 18. CFG80211 compatibility layer
 * ============================================================ */
#include "cfg80211_shim.h"

/* ============================================================
 * 19. Remaining WLAN constants (used widely)
 * ============================================================ */
#define WLAN_EID_SSID                   0
#define WLAN_EID_SUPP_RATES             1
#define WLAN_EID_FH_PARAMS              2
#define WLAN_EID_DS_PARAMS              3
#define WLAN_EID_CF_PARAMS              4
#define WLAN_EID_TIM                    5
#define WLAN_EID_IBSS_PARAMS            6
#define WLAN_EID_COUNTRY                7
#define WLAN_EID_REQUEST                10
#define WLAN_EID_QBSS_LOAD              11
#define WLAN_EID_EDCA_PARAM_SET         12
#define WLAN_EID_TSPEC                  13
#define WLAN_EID_TCLAS                  14
#define WLAN_EID_SCHEDULE               15
#define WLAN_EID_CHALLENGE              16
#define WLAN_EID_PWR_CONSTRAINT         32
#define WLAN_EID_PWR_CAPABILITY         33
#define WLAN_EID_TPC_REQUEST            34
#define WLAN_EID_TPC_REPORT             35
#define WLAN_EID_SUPPORTED_CHANNELS     36
#define WLAN_EID_CHANNEL_SWITCH         37
#define WLAN_EID_MEASURE_REQUEST        38
#define WLAN_EID_MEASURE_REPORT         39
#define WLAN_EID_QUIET                  40
#define WLAN_EID_IBSS_DFS               41
#define WLAN_EID_ERP_INFO               42
#define WLAN_EID_HT_CAPABILITY          45
#define WLAN_EID_QOS_CAPA               46
#define WLAN_EID_RSN                    48
#define WLAN_EID_EXT_SUPP_RATES         50
#define WLAN_EID_MOBILITY_DOMAIN        54
#define WLAN_EID_FAST_BSS_TRANSITION    55
#define WLAN_EID_TIMEOUT_INTERVAL       56
#define WLAN_EID_RIC_DATA               57
#define WLAN_EID_SUPPORTED_REGULATORY_CLASSES 59
#define WLAN_EID_HT_OPERATION           61
#define WLAN_EID_SECONDARY_CHANNEL_OFFSET 62
#define WLAN_EID_WAPI                   68
#define WLAN_EID_TIME_ADVERTISEMENT     69
#define WLAN_EID_RRM_ENABLED_CAPABILITIES 70
#define WLAN_EID_MULTIPLE_BSSID         71
#define WLAN_EID_BSS_COEX_2040          72
#define WLAN_EID_OVERLAP_BSS_SCAN_PARAM 74
#define WLAN_EID_EXT_CAPABILITY         127
#define WLAN_EID_VENDOR_SPECIFIC        221
#define WLAN_EID_VHT_CAPABILITY         191
#define WLAN_EID_VHT_OPERATION          192
/* WLAN reason codes */
#define WLAN_REASON_UNSPECIFIED         1
#define WLAN_REASON_CLASS2_FRAME_FROM_NONAUTH_STA 6
#define WLAN_REASON_CLASS3_FRAME_FROM_NONASSOC_STA 7
#define WLAN_REASON_DEAUTH_LEAVING      3

/* WLAN capability */
#define WLAN_CAPABILITY_ESS             0x0001
#define WLAN_CAPABILITY_IBSS            0x0002
#define WLAN_CAPABILITY_PRIVACY         0x0010
#define WLAN_CAPABILITY_SHORT_PREAMBLE  0x0020
#define WLAN_CAPABILITY_SHORT_SLOT_TIME 0x0400
#define WLAN_CAPABILITY_DSSS_OFDM       0x2000

/* WLAN status codes */
#define WLAN_STATUS_SUCCESS             0

/* WLAN_AKM_SUITE */
#define WLAN_AKM_SUITE_8021X            0x000FAC01
#define WLAN_AKM_SUITE_PSK              0x000FAC02
#define WLAN_AKM_SUITE_FT_8021X         0x000FAC03
#define WLAN_AKM_SUITE_FT_PSK           0x000FAC04
#define WLAN_AKM_SUITE_SAE              0x000FAC08

/* cipher suites */
#define WLAN_CIPHER_SUITE_WEP40          0x000FAC01
#define WLAN_CIPHER_SUITE_TKIP           0x000FAC02
#define WLAN_CIPHER_SUITE_CCMP           0x000FAC04
#define WLAN_CIPHER_SUITE_WEP104         0x000FAC05
#define WLAN_CIPHER_SUITE_AES_CMAC       0x000FAC06
#define WLAN_CIPHER_SUITE_SMS4           0x00147201
#define WLAN_CIPHER_SUITE_GCMP           0x000FAC08
#define WLAN_CIPHER_SUITE_GCMP_256       0x000FAC09
#define WLAN_CIPHER_SUITE_CCMP_256       0x000FAC0A
#define WLAN_CIPHER_SUITE_BIP_GMAC_128   0x000FAC0B
#define WLAN_CIPHER_SUITE_BIP_GMAC_256   0x000FAC0C
#define WLAN_CIPHER_SUITE_BIP_CMAC_256   0x000FAC0D

/* ============================================================
 * 20. Pre-include guards for Linux headers
 *
 * 这些 define 使后续的 #include <linux/xxx.h> 被跳过
 * (因为 compat.h 已经 force-included)
 * ============================================================ */
#pragma GCC system_header

#endif /* COMPAT_H */

/* Flags and constants for net_device */
#define IFF_TX_SKB_SHARING      0x10000
#define SIOCDEVPRIVATE          0x89F0
#define SIOCIWFIRSTPRIV         0x8B00

/* init_net */
#define init_net                (*((struct net *)0))

/* Mesh power mode */
#define NL80211_MESHCONF_POWER_MODE      18

#define ARPHRD_IEEE80211_RADIOTAP 803

#define ARPHRD_ETHER 1
#define EPERM 1
#define NETREG_REGISTERED 1
#define CONNECT_REQ_EXTERNAL_AUTH_SUPPORT (1 << 0)

/* reg_state for net_device */
#define from_timer(var, timer_field, member) container_of(timer_field, typeof(*var), member)
#define timer_container_of(var, timer_field, member) container_of(timer_field, typeof(*var), member)
#define P2P_ALIVE_TIME_MS 1000
#define MODULE_IMPORT_NS(x)
#define ETH_P_802_2 0x0004
#define ETH_P_802_3 0x0001
#define NET_XMIT_DROP 1
#define NET_XMIT_SUCCESS 0
#define CHECKSUM_UNNECESSARY 2
#define PACKET_OTHERHOST 3
#define ETH_P_TDLS    0x890D
#define DUMP_PREFIX_NONE 0
#define IFF_BRIDGE_PORT 0x0200

/* module_param stubs (userspace doesn't have kernel module params) */
#define module_param(name, type, perm)
#define module_param_named(name, value, type, perm)
#define module_param_string(name, string, len, perm)
#define module_param_array(name, type, nump, perm)
#define MODULE_PARM_DESC(name, desc)

/* stub struct file */
typedef int64_t loff_t;
struct file { loff_t f_pos; int dummy; };

struct ethhdr {
	uint8_t  h_dest[6];
	uint8_t  h_source[6];
	uint16_t h_proto;
} __attribute__((packed));

/* netlink attribute stubs */
struct nlattr { uint16_t nla_type; uint16_t nla_len; };
#define nla_type(attr) ((attr)->nla_type & 0x7fff)
#define nla_data(attr) ((void *)((attr) + 1))
#define nla_len(attr)  ((attr)->nla_len)
#define nla_for_each_attr(pos, head, len, rem) \
    for (pos = (struct nlattr *)(head), rem = (len); \
         (rem) >= (int)sizeof(struct nlattr) && \
         (pos)->nla_len >= sizeof(struct nlattr) && \
         (pos)->nla_len <= (rem); \
         rem -= (pos)->nla_len, pos = (struct nlattr *)((char *)(pos) + (pos)->nla_len))

/* struct urb (USB Request Block) stub */
/* Task states for kernel threads */
#define TASK_RUNNING        0
#define TASK_INTERRUPTIBLE  1
#define TASK_UNINTERRUPTIBLE 2

/* current task placeholder */
struct task_struct { char comm[16]; int pid; int policy; int rt_priority; };
#define current (&__current_task)
static struct task_struct __current_task = { "aicfw-main", 0 };

/* struct urb (USB Request Block) stub - expanded */
struct urb {
    void *transfer_buffer;
    int transfer_buffer_length;
    int actual_length;
    int status;
    void *context;
    void *hcpriv;
    int dummy;
    int interval;
    int start_frame;
    int number_of_packets;
    int transfer_flags;
    void *setup_packet;
    int error_count;
};
#define URB_NO_TRANSFER_DMA_MAP 0

/* USB completion callback */
typedef void (*usb_complete_t)(struct urb *);

/* USB descriptor types */
struct usb_interface_descriptor {
    unsigned char bInterfaceNumber;
    unsigned char bAlternateSetting;
    unsigned char bNumEndpoints;
    unsigned char bInterfaceClass;
    unsigned char bInterfaceSubClass;
    unsigned char bInterfaceProtocol;
} __attribute__((packed));

struct usb_host_interface {
    struct usb_interface_descriptor desc;
    struct usb_endpoint_descriptor *endpoint;
};

struct usb_interface {
    int dummy;
    struct usb_host_interface *altsetting;
    struct usb_host_interface *cur_altsetting;
};

/* USB constants */
#define USB_CLASS_VENDOR_SPEC 0xff
#define USB_SPEED_SUPER_PLUS 5
#define USB_SPEED_SUPER 4
#define USB_SPEED_HIGH 3
#define USB_SPEED_FULL 2
#define USB_SPEED_LOW 1

/* Missing IEEE80211 constants */
#define IEEE80211_PRIVACY_ON 1

/* skb_queue_len */
static inline int skb_queue_len(const struct sk_buff_head *q) { return q ? q->qlen : 0; }

/* tasklet stubs */
#define tasklet_schedule(t) do {} while(0)
#define tasklet_kill(t) do {} while(0)

/* trace stubs */
#define trace_roc_exp(...) do {} while(0)
#define trace_ps_traffic_update(...) do {} while(0)
#define trace_ps_enable(...) do {} while(0)
#define trace_ps_disable(...) do {} while(0)
#define trace_ps_traffic_req(...) do {} while(0)

/* netdev helpers */
#define netdev_dbg(dev, fmt, ...) do {} while(0)
#define netdev_err(dev, fmt, ...) fprintf(stderr, fmt "\n", ##__VA_ARGS__)

/* ASSERT_ERR macro */
#define ASSERT_ERR(cond) do { if (!(cond)) fprintf(stderr, "ASSERT_ERR: %s\n", #cond); } while(0)

/* profiling */
#define REG_SW_CLEAR_PROFILING_CHAN(env, val) do {} while(0)

/* math helpers */
#define max(a,b) ((a) > (b) ? (a) : (b))
#define round_up(x, y) (((x) + (y) - 1) / (y) * (y))

/* More USB types (for aicwf_usb.c) */
struct usb_config_descriptor { int dummy; int bNumInterfaces; };
struct usb_host_config { struct usb_config_descriptor desc; int dummy; };
typedef int pm_message_t;
#define USB_PM_MSG_SUSPEND 2

struct usb_driver {
    const char *name;
    int (*probe)(struct usb_interface *, const struct usb_device_id *);
    void (*disconnect)(struct usb_interface *);
    int (*suspend)(struct usb_interface *, pm_message_t);
    int (*resume)(struct usb_interface *);
    const struct usb_device_id *id_table;
};

#define KBUILD_MODNAME "aicwf_usb"
struct usb_endpoint_descriptor { unsigned char bEndpointAddress; int dummy; };
#define USB_DEVICE(vend, prod) { .match_flags = 0, .idVendor = (vend), .idProduct = (prod) }
#define USB_DEVICE_AND_INTERFACE_INFO(vend, prod, cl, sc, pr) \
    { .match_flags = 0, .idVendor = (vend), .idProduct = (prod), \
      .bInterfaceClass = (cl), .bInterfaceSubClass = (sc), .bInterfaceProtocol = (pr) }
#define USB_DEVICE_INTERFACE_NUMBER(vend, prod, num) \
    { .match_flags = 0, .idVendor = (vend), .idProduct = (prod), .bInterfaceNumber = (num) }
#define MODULE_DEVICE_TABLE(usb, table)

/* More kernel macros needed */
#define BUG_ON(cond) do { if (cond) { fprintf(stderr, "BUG at %s:%d\n", __FILE__, __LINE__); abort(); } } while(0)
#define WARN_ON(cond) ({ int __ret = !!(cond); if (__ret) fprintf(stderr, "WARN at %s:%d\n", __FILE__, __LINE__); __ret; })
#define lockdep_assert_held(l) do {} while(0)
#define rcu_dereference(p) (p)
#define rcu_assign_pointer(p, v) do { (p) = (v); } while(0)
#define local_bh_disable() do {} while(0)
#define local_bh_enable() do {} while(0)

/* skb queue helpers */
#define __skb_queue_head_init(q) do {} while(0)
#define __skb_queue_head(q, s) do {} while(0)
#define __skb_dequeue(q) NULL

/* netif helpers */
#define netif_receive_skb(skb) 0
#define netif_rx_ni(skb) 0
#define netif_rx(skb) 0
#define eth_type_trans(skb, dev) 0

/* trace macros */
#define trace_push_desc(...) do {} while(0)
#define trace_ps_push(...) do {} while(0)
#define trace_msg_send(...) do {} while(0)

struct wakeup_source { int dummy; };
static inline void rwnx_wakeup_lock(struct wakeup_source *ws) { (void)ws; }
static inline void rwnx_wakeup_unlock(struct wakeup_source *ws) { (void)ws; }
static inline void rwnx_wakeup_lock_timeout(struct wakeup_source *ws, unsigned int msec) { (void)ws;(void)msec; }

/* BR/NAT */
#define nat25_handle_frame(...) 0

/* list helpers */
static inline void list_del_init(void *e) { (void)e; }

/* timer */
static inline int timer_setup(void *t, void *f, unsigned int flags) { (void)t;(void)f;(void)flags; return 0; }

/* print_hex_dump */
static inline void print_hex_dump(const char *l, const char *p, int t, int g, int s, const void *b, int len, bool a) { (void)l;(void)p;(void)t;(void)g;(void)s;(void)b;(void)len;(void)a; }

/* wait */
static inline long wait_for_completion_killable_timeout(void *c, unsigned long t) { (void)c;(void)t; return 0; }

/* roundup */
static inline unsigned long roundup(unsigned long x, unsigned long y) { return ((x + y - 1) / y) * y; }
