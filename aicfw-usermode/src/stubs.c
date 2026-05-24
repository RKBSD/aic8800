/*
 * stubs.c — Stub link symbols for excluded FullMAC functions & kernel helpers
 * compat.h is force-included via -include in CFLAGS
 */

#include <stddef.h>

/* ---- aicwf_usb / txrxif bus ops (will be replaced by libusb later) ---- */
int aicwf_usb_host_init(void *a) { (void)a; return 0; }
int aicwf_frame_tx(void *a) { (void)a; return 0; }
void aicwf_usb_host_txdesc_push(void *a, void *b) { (void)a;(void)b; }

/* ---- txq functions from excluded rwnx_txq.c ---- */
void rwnx_txq_tdls_sta_start(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_txq_vif_start(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_txq_offchan_start(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_txq_vif_stop(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_txq_offchan_deinit(void *a) { (void)a; }
void rwnx_txq_sta_stop(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void *rwnx_txq_sta_get(void *a, int b) { (void)a;(void)b; return NULL; }
void *rwnx_txq_sta_start(void *a, void *b, int c) { (void)a;(void)b;(void)c; return NULL; }
void rwnx_txq_add_to_hw_list(void *a) { (void)a; }
void rwnx_txq_tdls_sta_stop(void *a, void *b, int c) { (void)a;(void)b;(void)c; }

/* ---- functions from excluded files ---- */
const char *rwnx_id2str(int id) { (void)id; return "unknown"; }
void *rwnx_get_mesh_proxy_info(void *a, void *b) { (void)a;(void)b; return NULL; }
int nx_tid_prio(int tid) { return tid; }
int IEEE80211_PRIVACY(void *a) { (void)a; return 0; }
int ieee80211_frequency_to_channel(int freq) { (void)freq; return 1; }

/* ---- regdb ---- */
void *reg_regdb = NULL;
int reg_regdb_size = 0;

/* ---- cfg80211 stubs ---- */
void cfg80211_cqm_rssi_notify(void *a, int b, int c, int d) { (void)a;(void)b;(void)c;(void)d; }
void regulatory_set_wiphy_regd_sync(void *a, void *b) { (void)a;(void)b; }
void cfg80211_cqm_pktloss_notify(void *a, const void *b, int c, int d) { (void)a;(void)b;(void)c;(void)d; }

/* ---- firmware / fs loading helpers (rwnx_platform.c) ---- */
char *__getname(void) { static char buf[256]; return buf; }
void __putname(char *p) { (void)p; }
void *filp_open(const char *p, int f, int m) { (void)p;(void)f;(void)m; return NULL; }
int IS_ERR_OR_NULL(void *p) { return !p; }
void *file_inode(void *f) { (void)f; return NULL; }
long long i_size_read(void *i) { (void)i; return 0; }
int filp_close(void *f, void *o) { (void)f;(void)o; return 0; }
int kernel_read(void *f, void *b, unsigned long s, void *o) { (void)f;(void)b;(void)s;(void)o; return 0; }
int queue_work(void *a, void *b) { (void)a;(void)b; return 0; }
void MD5Init(void *c) { (void)c; }
void MD5Update(void *c, const void *d, unsigned long l) { (void)c;(void)d;(void)l; }
void MD5Final(unsigned char *h, void *c) { (void)h;(void)c; }
int get_testmode(void) { return 0; }
const char *get_fw_path(void) { return "/lib/firmware/aic8800_fw"; }
int get_userconfig_txpwr_idx(void) { return -1; }
unsigned long long div_u64(unsigned long long a, unsigned long b) { return b ? a / b : 0; }

/* ---- WARN (macro in compat.h generates undefined ref) ---- */
void WARN(int cond, const char *fmt, ...) { (void)cond;(void)fmt; }

/* ---- skb/netdev helpers ---- */
void skb_reset_mac_header(struct sk_buff *s) { (void)s; }
void skb_reset_network_header(struct sk_buff *s) { (void)s; }
struct sk_buff *eth_hdr(struct sk_buff *s) { return s; }
int dev_queue_xmit(struct sk_buff *s) { (void)s; return 0; }
void skb_set_queue_mapping(struct sk_buff *s, unsigned short m) { (void)s;(void)m; }
unsigned short __constant_htons(unsigned short x) { return (x<<8)|(x>>8); }
struct sk_buff *skb_copy(const struct sk_buff *s, int gfp) { (void)s;(void)gfp; return NULL; }
int skb_is_nonlinear(const struct sk_buff *s) { (void)s; return 0; }
int skb_linearize(struct sk_buff *s) { (void)s; return 0; }
struct sk_buff *__dev_alloc_skb(unsigned int l, int f) { (void)l;(void)f; return NULL; }
void *netdev_priv(void *dev) { return ((char*)dev) + 256; }
void sk_pacing_shift_update(void *a, int b) { (void)a;(void)b; }
int skb_shared(const struct sk_buff *s) { (void)s; return 0; }
int skb_cloned(const struct sk_buff *s) { (void)s; return 0; }

/* ---- BR/NAT helpers ---- */
void *scdb_findEntry(void *a, void *b) { (void)a;(void)b; return NULL; }
int nat25_db_handle(void *a, void *b, void *c) { (void)a;(void)b;(void)c; return 0; }
int dhcp_flag_bcast(void *a) { (void)a; return 0; }


/* more txq stubs */
void rwnx_txq_queue_skb(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_hwq_process(void *a) { (void)a; }
int skb_get_queue_mapping(struct sk_buff *s) { (void)s; return 0; }
void rwnx_txq_vif_get(void *a, int b) { (void)a;(void)b; }
int ieee80211_is_robust_mgmt_frame(void *a, void *b) { (void)a;(void)b; return 0; }
void rwnx_txq_confirm_any(void *a) { (void)a; }
void rwnx_txq_start(void *a) { (void)a; }
void rwnx_txq_stop(void *a) { (void)a; }
void rwnx_txq_unk_vif_init(void *a) { (void)a; }

/* kmem_cache */
void *kmem_cache_alloc(void *c, int f) { (void)c;(void)f; return malloc(256); }
void kmem_cache_free(void *c, void *p) { (void)c; free(p); }

/* trace */
void trace_printk(const char *f, ...) { (void)f; }
void trace_mgmt_cfm(void *a, void *b) { (void)a;(void)b; }
void trace_skb_confirm(void *a, void *b) { (void)a;(void)b; }
void trace_credit_update(void *a, void *b, int c) { (void)a;(void)b;(void)c; }

/* dma */
void dma_sync_single_for_device(void *a, unsigned long b, unsigned long c, int d) { (void)a;(void)b;(void)c;(void)d; }

/* skb */
void skb_reset_tail_pointer(struct sk_buff *s) { (void)s; }

/* workqueue */
void *create_singlethread_workqueue(const char *n) { (void)n; return NULL; }

/* txpwr */
int get_userconfig_txpwr_ofst(void) { return 0; }

/* WARN (function implementation since macro expansion fails) */

void WARN_ON_ONCE(int c) { (void)c; }
void __skb_queue_tail(void *q, struct sk_buff *s) { (void)q;(void)s; }
void aicwf_plat_rftest_exec_8800d80n(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void cfg80211_ch_switch_notify(void *a, void *b) { (void)a;(void)b; }
void cfg80211_ch_switch_started_notify(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
int cfg80211_chandef_identical(void *a, void *b) { return 0; }
void cfg80211_probe_status(void *a, const void *b, unsigned int c, int d) { (void)a;(void)b;(void)c;(void)d; }
void cfg80211_stop_iface(void *a, void *b) { (void)a;(void)b; }
void destroy_workqueue(void *wq) { (void)wq; }
void *dev_get_by_name(void *a, const char *b) { (void)a;(void)b; return NULL; }
void dev_put(void *d) { (void)d; }
void netdev_info(void *d, const char *f, ...) { (void)d;(void)f; }
void rwnx_plat_userconfig_load_8800d80(void *a, void *b) { (void)a;(void)b; }
void rwnx_plat_userconfig_load_8800d80x2(void *a, void *b) { (void)a;(void)b; }
void rwnx_txq_sta_deinit(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_txq_unk_vif_deinit(void *a) { (void)a; }
int system_config_8800d80(void *a, void *b, int c) { (void)a;(void)b;(void)c; return 0; }
void trace_msg_recv(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void wiphy_lock(void *w) { (void)w; }
void wiphy_unlock(void *w) { (void)w; }

void aicwf_set_rf_config_8800d80(void *a) { (void)a; }
void aicwf_set_rf_config_8800d80n(void *a) { (void)a; }
void aicwf_set_rf_config_8800d80x2(void *a) { (void)a; }
void aicwf_set_rf_config_8800dc(void *a) { (void)a; }
void aicwf_set_rf_config_8800dln(void *a) { (void)a; }
void aicwf_wakeup_lock_init(void *a) { (void)a; }
void nat25_db_cleanup(void) {}
void netif_carrier_off(void *d) { (void)d; }
void netif_carrier_on(void *d) { (void)d; }
void netif_tx_start_all_queues(void *d) { (void)d; }
void netif_tx_stop_all_queues(void *d) { (void)d; }
void *rwnx_txq_sta_init(void *a, void *b) { return NULL; }
void rwnx_txq_tdls_vif_deinit(void *a) { (void)a; }
void rwnx_txq_tdls_vif_init(void *a) { (void)a; }
int system_config_8800d80n(void *a, void *b, int c) { return 0; }
int system_config_8800dc(void *a, void *b, int c) { return 0; }
int system_config_8800dln(void *a, void *b, int c) { return 0; }
void trace_mesh_create_path(void *a, void *b, void *c) { (void)a;(void)b;(void)c; }
void trace_mesh_delete_path(void *a, void *b) { (void)a;(void)b; }
void trace_mesh_update_path(void *a, void *b) { (void)a;(void)b; }

/* KMEM_CACHE (macro expansion) */
void *KMEM_CACHE(void *a, int b) { return NULL; }
void rwnx_hwq_init(void *a) { (void)a; }
void *rwnx_task(void *a, void *b) { (void)a;(void)b; return NULL; }
void tasklet_init(void *a, void *b, unsigned long c) { (void)a;(void)b;(void)c; }
void aicwf_vendor_init(void *a) { (void)a; }
void kmem_cache_destroy(void *a) { (void)a; }
void aicwf_wakeup_lock_deinit(void *a) { (void)a; }
void *alloc_netdev_mqs(int a, const char *b, unsigned char c, void *d, unsigned int e, unsigned int f) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f; return NULL; }
void *wiphy_dev(void *a) { return NULL; }
void SET_NETDEV_DEV(void *a, void *b) { (void)a;(void)b; }
void eth_hw_addr_set(void *a, const void *b) { (void)a;(void)b; }
void aicwf_set_wireless_ext(void *a) { (void)a; }
int cfg80211_register_netdevice(void *a) { (void)a; return 0; }
void free_netdev(void *a) { (void)a; }
void *ERR_PTR(long e) { return (void*)e; }
void cfg80211_unregister_wdev(void *a, void *b) { (void)a;(void)b; }
void cfg80211_unregister_netdevice(void *a) { (void)a; }
void cfg80211_new_sta(void *a, void *b, void *c, int d) { (void)a;(void)b;(void)c;(void)d; }
void cfg80211_del_sta(void *a, void *b, int c) { (void)a;(void)b;(void)c; }
void rwnx_txq_sta_switch_vif(void *a, void *b, void *c) { (void)a;(void)b;(void)c; }
void *rwnx_txq_vif_init(void *a, int b) { return NULL; }
void rwnx_txq_vif_deinit(void *a, void *b) { (void)a;(void)b; }
void trace_cancel_roc(void *a) { (void)a; }
int MBM_TO_DBM(int m) { return m / 100; }
int test_bit(int b, const void *p) { (void)b;(void)p; return 0; }
int android_priv_cmd(void *a, void *b) { (void)a;(void)b; return 0; }
void clear_bit(int b, void *p) { (void)b;(void)p; }
void *dev_get_drvdata(void *d) { (void)d; return NULL; }
int eth_mac_addr(void *d, void *a) { (void)d;(void)a; return 0; }
void ether_setup(void *d) { (void)d; }
void netdev_warn(void *d, const char *f, ...) { (void)d;(void)f; }
int netif_carrier_ok(void *d) { (void)d; return 0; }
void netif_start_queue(void *d) { (void)d; }
void rwnx_pci_register_drv(void) {}
void rwnx_pci_unregister_drv(void) {}
void rwnx_plat_userconfig_load_8800d80n(void *a, void *b) { (void)a;(void)b; }
void rwnx_plat_userconfig_load_8800dc(void *a, void *b) { (void)a;(void)b; }
void rwnx_plat_userconfig_load_8800dln(void *a, void *b) { (void)a;(void)b; }
void rwnx_plat_userconfig_load_8800dw(void *a, void *b) { (void)a;(void)b; }
void *rwnx_txq_offchan_init(void *a) { (void)a; return NULL; }
void set_bit(int b, void *p) { (void)b;(void)p; }
void trace_roc(void *a, void *b) { (void)a;(void)b; }
