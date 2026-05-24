/*
 * cfg80211_shim.h — Minimal cfg80211 replacement for user-space
 *
 * Provides all struct wiphy, cfg80211 API, ieee80211 types, and
 * nl80211 constants that the FullMAC code depends on.
 *
 * Almost all cfg80211_* functions are no-ops that return success.
 * Real implementations (connect_result, scan, etc.) can be added later.
 */
#ifndef CFG80211_SHIM_H
#define CFG80211_SHIM_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

/* forward ref - defined in compat.h */
#ifndef WLAN_EID_EXTENSION
#define WLAN_EID_EXTENSION 255
#endif

/* Forward decls already in compat.h: struct net_device, struct sk_buff */

/* ============================================================
 * nl80211 constants
 * ============================================================ */
enum nl80211_band {
    NL80211_BAND_2GHZ,
    NL80211_BAND_5GHZ,
    NL80211_BAND_60GHZ,
    NUM_NL80211_BANDS
};

enum nl80211_iftype {
    NL80211_IFTYPE_UNSPECIFIED,
    NL80211_IFTYPE_ADHOC,
    NL80211_IFTYPE_STATION,
    NL80211_IFTYPE_AP,
    NL80211_IFTYPE_AP_VLAN,
    NL80211_IFTYPE_WDS,
    NL80211_IFTYPE_MONITOR,
    NL80211_IFTYPE_MESH_POINT,
    NL80211_IFTYPE_P2P_CLIENT,
    NL80211_IFTYPE_P2P_GO,
    NL80211_IFTYPE_P2P_DEVICE,
    NUM_NL80211_IFTYPES
};

enum nl80211_channel_type {
    NL80211_CHAN_NO_HT,
    NL80211_CHAN_HT20,
    NL80211_CHAN_HT40MINUS,
    NL80211_CHAN_HT40PLUS
};

enum nl80211_chan_width {
    NL80211_CHAN_WIDTH_20_NOHT,
    NL80211_CHAN_WIDTH_20,
    NL80211_CHAN_WIDTH_40,
    NL80211_CHAN_WIDTH_80,
    NL80211_CHAN_WIDTH_80P80,
    NL80211_CHAN_WIDTH_160,
    NL80211_CHAN_WIDTH_5,
    NL80211_CHAN_WIDTH_10,
};

enum nl80211_auth_type {
    NL80211_AUTHTYPE_OPEN_SYSTEM,
    NL80211_AUTHTYPE_SHARED_KEY,
    NL80211_AUTHTYPE_FT,
    NL80211_AUTHTYPE_NETWORK_EAP,
    NL80211_AUTHTYPE_SAE,
    NL80211_AUTHTYPE_AUTOMATIC,
    __NL80211_AUTHTYPE_NUM,
};

enum nl80211_key_type {
    NL80211_KEYTYPE_GROUP,
    NL80211_KEYTYPE_PAIRWISE,
    NL80211_KEYTYPE_PEERKEY,
    NUM_NL80211_KEYTYPES
};

enum nl80211_mfp {
    NL80211_MFP_NO,
    NL80211_MFP_REQUIRED,
};

enum nl80211_dfs_regions {
    NL80211_DFS_UNSET = 0,
    NL80211_DFS_FCC    = 1,
    NL80211_DFS_ETSI   = 2,
    NL80211_DFS_JP     = 3,
};

enum nl80211_reg_initiator {
    NL80211_REGDOM_SET_BY_CORE,
    NL80211_REGDOM_SET_BY_USER,
    NL80211_REGDOM_SET_BY_DRIVER,
    NL80211_REGDOM_SET_BY_COUNTRY_IE,
};

enum nl80211_dfs_state {
    NL80211_DFS_USABLE,
    NL80211_DFS_UNAVAILABLE,
    NL80211_DFS_AVAILABLE,
};

enum nl80211_radar_event {
    NL80211_RADAR_DETECTED,
    NL80211_RADAR_CAC_FINISHED,
    NL80211_RADAR_CAC_ABORTED,
    NL80211_RADAR_NOP_FINISHED,
};

enum nl80211_cqm_rssi_threshold_event {
    NL80211_CQM_RSSI_THRESHOLD_EVENT_LOW,
    NL80211_CQM_RSSI_THRESHOLD_EVENT_HIGH,
    NL80211_CQM_RSSI_BEACON_LOSS_EVENT,
};

enum nl80211_tx_power_setting {
    NL80211_TX_POWER_AUTOMATIC,
    NL80211_TX_POWER_LIMITED,
    NL80211_TX_POWER_FIXED,
};

#define NL80211_FEATURE_USERSPACE_MPM    (1 << 0)
#define NL80211_FEATURE_ACTIVE_MONITOR   (1 << 1)
#define NL80211_FEATURE_CELL_BASE_REG_HINTS (1 << 2)

#define CFG80211_BSS_FTYPE_UNKNOWN       0
#define CFG80211_BSS_FTYPE_PRESP         1
#define CFG80211_BSS_FTYPE_BEACON        2

#define SURVEY_INFO_TIME                 0x0001
#define SURVEY_INFO_TIME_BUSY            0x0002
#define SURVEY_INFO_TIME_RX              0x0004
#define SURVEY_INFO_TIME_TX              0x0008
#define SURVEY_INFO_NOISE_DBM            0x0100
#define SURVEY_INFO_IN_USE               0x1000

#define CFG80211_SIGNAL_TYPE_MBM         0
#define CFG80211_SIGNAL_TYPE_UNSPEC      1

/* ============================================================
 * IEEE 802.11 channel
 * ============================================================ */
#define IEEE80211_CHAN_DISABLED          0x00000001
#define IEEE80211_CHAN_NO_IR             0x00000002
#define IEEE80211_CHAN_RADAR             0x00000004
#define IEEE80211_CHAN_NO_HT40PLUS       0x00000008
#define IEEE80211_CHAN_NO_HT40MINUS      0x00000010
#define IEEE80211_CHAN_NO_OFDM           0x00000020
#define IEEE80211_CHAN_NO_80MHZ          0x00000200
#define IEEE80211_CHAN_NO_160MHZ         0x00000400
#define IEEE80211_CHAN_INDOOR_ONLY       0x00000800
#define IEEE80211_CHAN_IR_CONCURRENT     0x00001000
#define IEEE80211_CHAN_NO_20MHZ          0x00002000
#define IEEE80211_CHAN_NO_10MHZ          0x00004000

#define IEEE80211_CHAN_NO_HT40 \
    (IEEE80211_CHAN_NO_HT40PLUS | IEEE80211_CHAN_NO_HT40MINUS)

struct ieee80211_channel {
    uint16_t center_freq;
    uint16_t hw_value;
    uint32_t flags;
    int      max_antenna_gain;
    int      max_power;
    int      max_reg_power;
    bool     beacon_found;
    uint32_t orig_flags;
    int      orig_mag;
    int      orig_mpwr;
    int      dfs_state;
    int      dfs_state_entered;
    int      band;  /* nl80211_band */
};

/* ============================================================
 * IEEE 802.11 rate
 * ============================================================ */
#define IEEE80211_RATE_SHORT_PREAMBLE    0x0001
#define IEEE80211_RATE_MANDATORY_A       0x0002
#define IEEE80211_RATE_MANDATORY_B       0x0004
#define IEEE80211_RATE_MANDATORY_G       0x0008
#define IEEE80211_RATE_ERP_G             0x0010
#define IEEE80211_RATE_SUPPORTS_5MHZ     0x0020
#define IEEE80211_RATE_SUPPORTS_10MHZ    0x0040

struct ieee80211_rate {
    uint32_t flags;
    uint16_t bitrate;
    uint16_t hw_value;
    uint16_t hw_value_short;
};

/* ============================================================
 * HT / VHT / HE capabilities
 * ============================================================ */
struct ieee80211_mcs_info {
    uint8_t rx_mask[10];
    uint8_t rx_highest;
    uint8_t tx_params;
    uint8_t reserved[4];
};

struct ieee80211_sta_ht_cap {
    uint16_t cap;
    bool     ht_supported;
    uint8_t  ampdu_factor;
    uint8_t  ampdu_density;
    struct ieee80211_mcs_info mcs;
};

struct ieee80211_vht_mcs_info {
    uint16_t rx_mcs_map;
    uint16_t rx_highest;
    uint16_t tx_mcs_map;
    uint16_t tx_highest;
};

struct ieee80211_sta_vht_cap {
    bool     vht_supported;
    uint32_t cap;
    struct ieee80211_vht_mcs_info vht_mcs;
};

struct ieee80211_he_cap_elem {
    uint8_t mac_cap_info[6];
    uint8_t phy_cap_info[11];
    uint8_t reserved[15];
};

struct ieee80211_sta_he_cap {
    bool has_he;
    struct ieee80211_he_cap_elem he_cap_elem;
    struct {
        uint16_t rx_mcs_80;
        uint16_t tx_mcs_80;
        uint16_t rx_mcs_160;
        uint16_t tx_mcs_160;
        uint16_t rx_mcs_80p80;
        uint16_t tx_mcs_80p80;
    } he_mcs_nss_supp;
    uint8_t ppe_thres[32];
};

struct ieee80211_sband_iftype_data {
    uint16_t types_mask;
    struct ieee80211_sta_he_cap he_cap;
};

/* ============================================================
 * ieee80211_supported_band
 * ============================================================ */
struct ieee80211_supported_band {
    struct ieee80211_channel *channels;
    struct ieee80211_rate    *bitrates;
    int n_channels;
    int n_bitrates;
    struct ieee80211_sta_ht_cap  ht_cap;
    struct ieee80211_sta_vht_cap vht_cap;
    struct ieee80211_sband_iftype_data *iftype_data;
    int n_iftype_data;
};

/* ============================================================
 * chan_def (channel definition)
 * ============================================================ */
struct cfg80211_chan_def {
    struct ieee80211_channel *chan;
    enum nl80211_chan_width   width;
    uint32_t center_freq1;
    uint32_t center_freq2;
};

static inline void cfg80211_chandef_create(struct cfg80211_chan_def *chandef,
                                           struct ieee80211_channel *chan,
                                           enum nl80211_channel_type chan_type) {
    chandef->chan = chan;
    switch (chan_type) {
    case NL80211_CHAN_NO_HT:
        chandef->width = NL80211_CHAN_WIDTH_20_NOHT;
        chandef->center_freq1 = chan->center_freq;
        chandef->center_freq2 = 0;
        break;
    case NL80211_CHAN_HT20:
        chandef->width = NL80211_CHAN_WIDTH_20;
        chandef->center_freq1 = chan->center_freq;
        chandef->center_freq2 = 0;
        break;
    default:
        chandef->width = NL80211_CHAN_WIDTH_20;
        chandef->center_freq1 = chan->center_freq;
        chandef->center_freq2 = 0;
        break;
    }
}

static inline int cfg80211_chandef_valid(const struct cfg80211_chan_def *c) { return 1; }

/* ============================================================
 * wireless_dev (wdev) — simplified
 * ============================================================ */
struct wireless_dev {
    struct net_device *netdev;
    struct wiphy      *wiphy;
    int               iftype;
    uint32_t          identifier;
    void              *priv;
    uint8_t           address[6];
    uint32_t          conn_owner_nlportid;
};

/* ============================================================
 * wiphy — the main wireless hardware abstraction
 * ============================================================ */
struct wiphy {
    uint8_t  perm_addr[6];
    uint32_t flags;
    uint32_t features;
    uint16_t interface_modes;
    char     fw_version[64];
    struct ieee80211_supported_band *bands[NUM_NL80211_BANDS];
    int      n_addresses;
    uint8_t  addresses[8][6];
    struct   device dev;
    struct   ieee80211_regdomain *regd;
    int      regulatory_flags;
    uint32_t available_antennas_tx;
    uint32_t available_antennas_rx;
    uint32_t probe_resp_offload;
    const struct ieee80211_iface_limit *iface_limits;
    int      n_iface_limits;
    const struct ieee80211_iface_combination *iface_combinations;
    int      n_iface_combinations;
    uint16_t max_scan_ssids;
    uint16_t max_sched_scan_ssids;
    uint8_t  max_sched_scan_reqs;
    uint16_t max_match_sets;
    uint16_t max_scan_ie_len;
    uint16_t max_sched_scan_ie_len;
    int      n_cipher_suites;
    const uint32_t *cipher_suites;
    int      signal_type;
    const struct ieee80211_txrx_stypes *mgmt_stypes;
    void     (*reg_notifier)(struct wiphy *, struct regulatory_request *);
    uint8_t  extended_capabilities[12];
    uint8_t  extended_capabilities_mask[12];
    uint8_t  extended_capabilities_len;
    uint16_t max_remain_on_channel_duration;
    uint8_t  max_num_csa_counters;
    void     *priv;
};

/* ============================================================
 * ieee80211_iface_limit / combination
 * ============================================================ */
struct ieee80211_iface_limit {
    uint16_t max;
    uint16_t types;
};

struct ieee80211_iface_combination {
    const struct ieee80211_iface_limit *limits;
    uint32_t num_different_channels;
    uint16_t max_interfaces;
    int n_limits;
    bool     beacon_int_infra_match;
    bool     radar_detect_widths;
    uint8_t  radar_detect_regions;
};

#define WIPHY_FLAG_SUPPORTS_TDLS         (1 << 0)
#define WIPHY_FLAG_MESH_AUTH             (1 << 1)
#define WIPHY_FLAG_IBSS_RSN              (1 << 2)
#define WIPHY_FLAG_SUPPORTS_SCHED_SCAN   (1 << 3)
#define WIPHY_FLAG_SUPPORTS_FW_ROAM      (1 << 4)
#define WIPHY_FLAG_AP_UAPSD              (1 << 5)
#define WIPHY_FLAG_HAS_REMAIN_ON_CHANNEL (1 << 6)
#define WIPHY_FLAG_SUPPORTS_5_10_MHZ     (1 << 7)
#define WIPHY_FLAG_HAS_CHANNEL_SWITCH    (1 << 8)
#define WIPHY_FLAG_AP_PROBE_RESP_OFFLOAD (1 << 9)
#define WIPHY_FLAG_OFFCHAN_TX            (1 << 10)
#define WIPHY_FLAG_HAS_STATIC_WEP        (1 << 11)
#define WIPHY_FLAG_4ADDR_AP              (1 << 12)
#define WIPHY_FLAG_4ADDR_STATION         (1 << 13)
#define WIPHY_FLAG_CONTROL_PORT_PROTOCOL (1 << 14)
#define WIPHY_FLAG_DFS_OFFLOAD           (1 << 15)
#define WIPHY_FLAG_REPORTS_OBSS          (1 << 16)
#define WIPHY_FLAG_TDLS_EXTERNAL_SETUP   (1 << 17)
#define WIPHY_FLAG_PS_ON_BY_DEFAULT      (1 << 18)
#define REGULATORY_WIPHY_SELF_MANAGED    0x01

#define IEEE80211_MAX_SSID_LEN 32

/* ============================================================
 * wiphy lifecycle (simplified)
 * ============================================================ */

/* cfg80211_ops: empty function pointer table */
struct cfg80211_ops {
    int (*add_virtual_intf)(struct wiphy *, const char *, unsigned char, enum nl80211_iftype, struct vif_params *);
    int (*del_virtual_intf)(struct wiphy *, struct wireless_dev *);
    int (*change_virtual_intf)(struct wiphy *, struct net_device *, enum nl80211_iftype, struct vif_params *);
    int (*start_p2p_device)(struct wiphy *, struct wireless_dev *);
    void (*stop_p2p_device)(struct wiphy *, struct wireless_dev *);
    int (*scan)(struct wiphy *, struct cfg80211_scan_request *);
    int (*connect)(struct wiphy *, struct net_device *, struct cfg80211_connect_params *);
    int (*disconnect)(struct wiphy *, struct net_device *, uint16_t);
    int (*add_key)(struct wiphy *, struct net_device *, uint8_t, bool, const uint8_t *, struct key_params *);
    int (*get_key)(struct wiphy *, struct net_device *, uint8_t, bool, const uint8_t *, void *, void *);
    int (*del_key)(struct wiphy *, struct net_device *, uint8_t, bool, const uint8_t *);
    int (*set_default_key)(struct wiphy *, struct net_device *, uint8_t, bool, bool);
    int (*set_default_mgmt_key)(struct wiphy *, struct net_device *, uint8_t);
    int (*add_station)(struct wiphy *, struct net_device *, const uint8_t *, struct station_parameters *);
    int (*del_station)(struct wiphy *, struct net_device *, struct station_del_parameters *);
    int (*change_station)(struct wiphy *, struct net_device *, const uint8_t *, struct station_parameters *);
    int (*mgmt_tx)(struct wiphy *, struct wireless_dev *, struct cfg80211_mgmt_tx_params *, uint64_t *);
    int (*start_ap)(struct wiphy *, struct net_device *, struct cfg80211_ap_settings *);
    int (*change_beacon)(struct wiphy *, struct net_device *, struct cfg80211_beacon_data *);
    int (*stop_ap)(struct wiphy *, struct net_device *, unsigned int);
    int (*set_monitor_channel)(struct wiphy *, struct cfg80211_chan_def *);
    int (*get_station)(struct wiphy *, struct net_device *, const uint8_t *, struct station_info *);
    int (*dump_station)(struct wiphy *, struct net_device *, int, uint8_t *, struct station_info *);
    int (*remain_on_channel)(struct wiphy *, struct wireless_dev *, struct ieee80211_channel *, unsigned int, uint64_t *);
    int (*cancel_remain_on_channel)(struct wiphy *, struct wireless_dev *, uint64_t);
    int (*set_wiphy_params)(struct wiphy *, uint32_t);
    int (*set_txq_params)(struct wiphy *, struct net_device *, struct ieee80211_txq_params *);
    int (*set_tx_power)(struct wiphy *, struct wireless_dev *, enum nl80211_tx_power_setting, int);
    int (*get_tx_power)(struct wiphy *, struct wireless_dev *, int *);
    int (*set_power_mgmt)(struct wiphy *, struct net_device *, bool, int);
    int (*dump_survey)(struct wiphy *, struct net_device *, int, struct survey_info *);
    int (*get_channel)(struct wiphy *, struct wireless_dev *, struct cfg80211_chan_def *);
    int (*start_radar_detection)(struct wiphy *, struct net_device *, struct cfg80211_chan_def *, uint32_t);
    int (*update_ft_ies)(struct wiphy *, struct net_device *, struct cfg80211_update_ft_ies_params *);
    int (*set_cqm_rssi_config)(struct wiphy *, struct net_device *, int32_t, uint32_t);
    int (*channel_switch)(struct wiphy *, struct net_device *, struct cfg80211_csa_settings *);
    int (*external_auth)(struct wiphy *, struct net_device *, struct cfg80211_external_auth_params *);
    int (*change_bss)(struct wiphy *, struct net_device *, struct bss_parameters *);
    int (*sched_scan_start)(struct wiphy *, struct net_device *, struct cfg80211_sched_scan_request *);
    int (*sched_scan_stop)(struct wiphy *, struct net_device *, uint64_t);
    int (*probe_client)(struct wiphy *, struct net_device *, const uint8_t *, uint64_t *);
    int (*join_mesh)(struct wiphy *, struct net_device *, const struct mesh_config *, const struct mesh_setup *);
    int (*leave_mesh)(struct wiphy *, struct net_device *);
    int (*get_mesh_config)(struct wiphy *, struct net_device *, struct mesh_config *);
    int (*update_mesh_config)(struct wiphy *, struct net_device *, uint32_t, const struct mesh_config *);
    int (*add_mpath)(struct wiphy *, struct net_device *, const uint8_t *, const uint8_t *);
    int (*del_mpath)(struct wiphy *, struct net_device *, const uint8_t *);
    int (*change_mpath)(struct wiphy *, struct net_device *, const uint8_t *, const uint8_t *);
    int (*get_mpath)(struct wiphy *, struct net_device *, uint8_t *, uint8_t *, struct mpath_info *);
    int (*dump_mpath)(struct wiphy *, struct net_device *, int, uint8_t *, struct mpath_info *);
    int (*get_mpp)(struct wiphy *, struct net_device *, uint8_t *, uint8_t *, struct mpath_info *);
    int (*dump_mpp)(struct wiphy *, struct net_device *, int, uint8_t *, struct mpath_info *);
};

static inline struct wiphy *wiphy_new(const struct cfg80211_ops *ops, int priv_size) {
    struct wiphy *w = calloc(1, sizeof(*w) + priv_size);
    if (!w) return NULL;
    w->priv = (uint8_t *)w + sizeof(*w);
    w->signal_type = CFG80211_SIGNAL_TYPE_MBM;
    return w;
}

static inline int wiphy_register(struct wiphy *w) { return 0; }
static inline void wiphy_unregister(struct wiphy *w) {}
static inline void wiphy_free(struct wiphy *w) { free(w); }
static inline void *wiphy_priv(struct wiphy *w) { return w->priv; }
static inline void set_wiphy_dev(struct wiphy *w, struct device *dev) {}

#define wiphy_err(w, fmt, ...)    fprintf(stderr, "wiphy_err: " fmt, ##__VA_ARGS__)
#define wiphy_warn(w, fmt, ...)   fprintf(stderr, "wiphy_warn: " fmt, ##__VA_ARGS__)
#define wiphy_info(w, fmt, ...)   fprintf(stderr, "wiphy_info: " fmt, ##__VA_ARGS__)
#define wiphy_dbg(w, fmt, ...)    fprintf(stderr, "wiphy_dbg: " fmt, ##__VA_ARGS__)

/* ============================================================
 * Regulatory
 * ============================================================ */
struct ieee80211_freq_range {
    uint32_t start_freq_khz;
    uint32_t end_freq_khz;
    uint32_t max_bandwidth_khz;
};

struct ieee80211_reg_rule {
    uint32_t flags;
    struct ieee80211_freq_range freq_range;
    int      power_rule_max_eirp;
};

struct ieee80211_regdomain {
    uint32_t n_reg_rules;
    char     alpha2[3];
    uint8_t  dfs_region;
    struct ieee80211_reg_rule reg_rules[];
};

struct regulatory_request {
    char alpha2[3];
    enum nl80211_reg_initiator initiator;
    uint8_t dfs_region;
    bool    intersect;
    bool    processed;
};

static inline int regulatory_hint(struct wiphy *wiphy, const char *alpha2) { return 0; }

/* ============================================================
 * BSS
 * ============================================================ */
struct cfg80211_bss {
    struct list_head list;
    uint8_t  bssid[6];
    uint32_t freq;
    uint64_t tsf;
    uint16_t capability;
    uint16_t beacon_interval;
    uint8_t  *ies;
    uint32_t ies_len;
    int      signal;
    int      refcount;
    struct ieee80211_channel *channel;
};

static inline struct cfg80211_bss *cfg80211_inform_bss(struct wiphy *wiphy,
    struct ieee80211_channel *chan, int ftype, const uint8_t *bssid,
    uint64_t tsf, uint16_t capability, uint16_t beacon_interval,
    const uint8_t *ie, size_t ielen, int signal, gfp_t gfp) {
    struct cfg80211_bss *bss = calloc(1, sizeof(*bss));
    if (!bss) return NULL;
    memcpy(bss->bssid, bssid, 6);
    bss->freq = chan ? chan->center_freq : 0;
    bss->tsf = tsf;
    bss->capability = capability;
    bss->beacon_interval = beacon_interval;
    bss->signal = signal;
    bss->refcount = 1;
    bss->channel = chan;
    return bss;
}

/* Older kernel API (without ftype parameter) */
static inline struct cfg80211_bss *cfg80211_inform_bss_frame(struct wiphy *wiphy,
    struct ieee80211_channel *chan, const uint8_t *mgmt, size_t len,
    int signal, gfp_t gfp) {
    return cfg80211_inform_bss(wiphy, chan, CFG80211_BSS_FTYPE_UNKNOWN,
        mgmt + 10, 0, 0, 0, NULL, 0, signal, gfp);
}

static inline struct cfg80211_bss *cfg80211_get_bss(struct wiphy *wiphy,
    struct ieee80211_channel *chan, const uint8_t *bssid,
    const uint8_t *ssid, size_t ssid_len, int capa_mask, int capa_val) {
    return NULL;  /* POC: no BSS cache */
}

static inline void cfg80211_put_bss(struct wiphy *wiphy, struct cfg80211_bss *bss) {
    if (bss) free(bss);
}
static inline void cfg80211_put_bss_both(struct cfg80211_bss *bss) {
    if (bss) free(bss);
}
static inline void cfg80211_unlink_bss(struct wiphy *wiphy, struct cfg80211_bss *bss) {}

/* ============================================================
 * Radiotap stubs
 * ============================================================ */
struct ieee80211_radiotap_header {
    uint8_t  it_version;
    uint8_t  it_pad;
    uint16_t it_len;
    uint32_t it_present;
} __attribute__((packed));

struct ieee80211_radiotap_he {
    uint16_t data1;
    uint16_t data2;
    uint16_t data3;
    uint16_t data4;
    uint16_t data5;
    uint16_t data6;
} __attribute__((packed));

enum ieee80211_radiotap_presence {
    IEEE80211_RADIOTAP_TSFT                = 0,
    IEEE80211_RADIOTAP_FLAGS               = 1,
    IEEE80211_RADIOTAP_RATE                = 2,
    IEEE80211_RADIOTAP_CHANNEL             = 3,
    IEEE80211_RADIOTAP_FHSS                = 4,
    IEEE80211_RADIOTAP_DBM_ANTSIGNAL       = 5,
    IEEE80211_RADIOTAP_DBM_ANTNOISE        = 6,
    IEEE80211_RADIOTAP_LOCK_QUALITY        = 7,
    IEEE80211_RADIOTAP_TX_ATTENUATION      = 8,
    IEEE80211_RADIOTAP_DB_TX_ATTENUATION   = 9,
    IEEE80211_RADIOTAP_DBM_TX_POWER        = 10,
    IEEE80211_RADIOTAP_ANTENNA             = 11,
    IEEE80211_RADIOTAP_DB_ANTSIGNAL        = 12,
    IEEE80211_RADIOTAP_DB_ANTNOISE         = 13,
    IEEE80211_RADIOTAP_RX_FLAGS            = 14,
    IEEE80211_RADIOTAP_MCS                 = 19,
    IEEE80211_RADIOTAP_AMPDU_STATUS        = 20,
    IEEE80211_RADIOTAP_VHT                 = 21,
    IEEE80211_RADIOTAP_TIMESTAMP           = 22,
    IEEE80211_RADIOTAP_HE                  = 23,
    IEEE80211_RADIOTAP_HE_MU               = 24,
    IEEE80211_RADIOTAP_HE_MU_OTHER_USER    = 25,
    IEEE80211_RADIOTAP_ZERO_LEN_PSDU       = 26,
    IEEE80211_RADIOTAP_LSIG                = 27,
    IEEE80211_RADIOTAP_EXT                 = 31,
    /* vendor namespace */
    IEEE80211_RADIOTAP_RADIOTAP_NAMESPACE  = 29,
    IEEE80211_RADIOTAP_VENDOR_NAMESPACE    = 30,
};

#define IEEE80211_RADIOTAP_F_FCS           0x10
#define IEEE80211_RADIOTAP_F_WEP           0x20
#define IEEE80211_RADIOTAP_F_FRAG          0x08

#define IEEE80211_RADIOTAP_MCS_HAVE_BW     0x01
#define IEEE80211_RADIOTAP_MCS_HAVE_MCS    0x02
#define IEEE80211_RADIOTAP_MCS_HAVE_GI     0x04
#define IEEE80211_RADIOTAP_MCS_HAVE_FMT    0x08
#define IEEE80211_RADIOTAP_MCS_HAVE_FEC    0x10
#define IEEE80211_RADIOTAP_MCS_HAVE_STBC   0x20

#define IEEE80211_MAX_CHAINS 8

/* Additional radiotap flags */
#define IEEE80211_RADIOTAP_F_BADFCS    0x40
#define IEEE80211_RADIOTAP_F_SHORTPRE  0x80

#define IEEE80211_RADIOTAP_MCS_SGI          0x04
#define IEEE80211_RADIOTAP_MCS_BW_40        0x01
#define IEEE80211_RADIOTAP_MCS_FMT_GF       0x02
#define IEEE80211_RADIOTAP_MCS_FEC_LDPC     0x08
#define IEEE80211_RADIOTAP_MCS_STBC_SHIFT   5

#define IEEE80211_RADIOTAP_VHT_KNOWN_GI          0x0004
#define IEEE80211_RADIOTAP_VHT_KNOWN_BANDWIDTH   0x0040
#define IEEE80211_RADIOTAP_VHT_FLAG_SGI          0x04
#define IEEE80211_RADIOTAP_VHT_FLAG_STBC         0x01

/* Additional VHT capability flags */
#define IEEE80211_VHT_CAP_SHORT_GI_80                  0x00000020
#define IEEE80211_VHT_CAP_RXSTBC_1                     0x00000100
#define IEEE80211_VHT_CAP_RXLDPC                       0x00000010
#define IEEE80211_VHT_CAP_SU_BEAMFORMEE_CAPABLE        0x00001000
#define IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT         13
#define IEEE80211_VHT_CAP_TXSTBC                       0x00000080
#define IEEE80211_VHT_CAP_SU_BEAMFORMER_CAPABLE        0x00000800

/* HE MCS support */
#define IEEE80211_HE_MCS_SUPPORT_0_7  0
#define IEEE80211_HE_MCS_SUPPORT_0_9  1
#define IEEE80211_HE_MCS_SUPPORT_0_11 2

/* HE PHY/MAC capabilities */
#define IEEE80211_HE_MAC_CAP2_ALL_ACK                      0x01
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_IN_2G  0x02
#define IEEE80211_HE_PHY_CAP0_CHANNEL_WIDTH_SET_40MHZ_80MHZ_IN_5G 0x04
#define IEEE80211_HE_PHY_CAP1_LDPC_CODING_IN_PAYLOAD       0x02
#define IEEE80211_HE_PHY_CAP1_HE_LTF_AND_GI_FOR_HE_PPDUS_0_8US 0x04
#define IEEE80211_HE_PHY_CAP1_MIDAMBLE_RX_TX_MAX_NSTS      0x30
#define IEEE80211_HE_PHY_CAP2_MIDAMBLE_RX_TX_MAX_NSTS      0x10
#define IEEE80211_HE_PHY_CAP2_NDP_4x_LTF_AND_3_2US         0x20
#define IEEE80211_HE_PHY_CAP2_DOPPLER_RX                   0x100
#define IEEE80211_HE_PHY_CAP3_RX_HE_MU_PPDU_FROM_NON_AP_STA 0x40
#define IEEE80211_HE_PHY_CAP4_SU_BEAMFORMER                0x01
#define IEEE80211_HE_PHY_CAP4_SU_BEAMFORMEE                0x02
#define IEEE80211_HE_PHY_CAP4_MU_BEAMFORMER                0x04
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_UNDER_80MHZ_MASK 0x07
#define IEEE80211_HE_PHY_CAP5_BEAMFORMEE_NUM_SND_DIM_OVER_80MHZ_MASK 0x70
#define IEEE80211_HE_PHY_CAP6_TRIG_SU_BEAMFORMER_FB       0x04
#define IEEE80211_HE_PHY_CAP6_TRIG_MU_BEAMFORMER_FB       0x08
#define IEEE80211_HE_PHY_CAP6_PPE_THRESHOLD_PRESENT        0x40
#define IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_SHIFT        16
#define IEEE80211_VHT_CAP_MU_BEAMFORMEE_CAPABLE            0x00100000
#define IEEE80211_VHT_CAP_MU_BEAMFORMER_CAPABLE            0x00080000
#define IEEE80211_VHT_CAP_SOUNDING_DIMENSION_MAX           0x00030000
#define IEEE80211_VHT_CAP_BEAMFORMEE_STS_MAX               0xe00000

#define IEEE80211_VHT_CAP_BEAMFORMEE_STS_MAX               0xe00000

/* HE PHY capability bits (cont) */
#define IEEE80211_HE_PHY_CAP2_STBC_RX_UNDER_80MHZ          0x01
#define IEEE80211_HE_PHY_CAP2_STBC_TX_UNDER_80MHZ          0x02
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_CONST_RX_16_QAM      0x10
#define IEEE80211_HE_PHY_CAP3_DCM_MAX_RX_NSS_1             0x00
#define IEEE80211_HE_PHY_CAP3_RX_PARTIAL_BW_SU_IN_20MHZ_MU 0x40
#define IEEE80211_HE_PHY_CAP4_BEAMFORMEE_MAX_STS_UNDER_80MHZ_4 0x04
#define IEEE80211_HE_PHY_CAP5_NG16_SU_FEEDBACK             0x01
#define IEEE80211_HE_PHY_CAP5_NG16_MU_FEEDBACK             0x02
#define IEEE80211_HE_PHY_CAP6_CODEBOOK_SIZE_42_SU          0x01
#define IEEE80211_HE_PHY_CAP6_CODEBOOK_SIZE_75_MU          0x02
#define IEEE80211_HE_PHY_CAP6_TRIG_SU_BEAMFORMING_FB       0x10
#define IEEE80211_HE_PHY_CAP6_TRIG_MU_BEAMFORMING_PARTIAL_BW_FB 0x20
#define IEEE80211_HE_PHY_CAP6_PARTIAL_BANDWIDTH_DL_MUMIMO  0x40
#define IEEE80211_HE_PHY_CAP8_20MHZ_IN_40MHZ_HE_PPDU_IN_2G 0x02
#define IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_COMP_SIGB    0x01
#define IEEE80211_HE_PHY_CAP9_RX_FULL_BW_SU_USING_MU_WITH_NON_COMP_SIGB 0x02
#define IEEE80211_HE_MCS_NOT_SUPPORTED                      3

/* Additional channel flags */
#define IEEE80211_CHAN_OFDM            0x00000200
#define IEEE80211_CHAN_5GHZ            0x00000400
#define IEEE80211_CHAN_DYN             0x00000800
#define IEEE80211_CHAN_2GHZ            0x00001000
#define IEEE80211_CHAN_CCK             0x00002000

/* Put unaligned helpers */

/* ============================================================
 * Connect params
 * ============================================================ */
struct cfg80211_crypto_settings {
    uint32_t wpa_versions;
    uint32_t cipher_group;
    int      n_ciphers_pairwise;
    uint32_t ciphers_pairwise[8];
    int      n_akm_suites;
    uint32_t akm_suites[8];
    bool     control_port;
    uint8_t  control_port_ethertype[2];
    bool     control_port_no_encrypt;
};

struct cfg80211_connect_params {
    struct ieee80211_channel *channel;
    uint8_t  *bssid;
    const uint8_t *ssid;
    size_t   ssid_len;
    enum nl80211_auth_type auth_type;
    const uint8_t *ie;
    size_t   ie_len;
    bool     privacy;
    uint32_t key_idx;
    uint8_t  *key;
    uint8_t  key_len;
    uint8_t  key_type;
    struct cfg80211_crypto_settings crypto;
    uint32_t flags;
    int      bg_scan_period;
    uint8_t  mfp;
};

/* ============================================================
 * Scan request
 * ============================================================ */
struct cfg80211_ssid {
    uint8_t ssid[IEEE80211_MAX_SSID_LEN];
    uint8_t ssid_len;
};

struct cfg80211_scan_request {
    struct wiphy *wiphy;
    struct wireless_dev *wdev;
    struct net_device *dev;
    struct ieee80211_channel **channels;
    int    n_channels;
    uint32_t flags;
    const uint8_t *ie;
    size_t ie_len;
    uint16_t duration;
    bool   no_cck;
    struct cfg80211_ssid *ssids;
    int    n_ssids;
    uint8_t *mac_addr;
    uint8_t *mac_addr_mask;
    bool   scan_width;
    uint64_t scan_start;
};

static inline void cfg80211_scan_done(struct cfg80211_scan_request *req, bool aborted) {
    /* POC: no-op; caller handles scan result notification */
}

static inline void cfg80211_sched_scan_results(struct wiphy *wiphy, uint64_t reqid) {}

static inline void cfg80211_sched_scan_stopped(struct wiphy *wiphy, uint64_t reqid) {}
static inline void cfg80211_sched_scan_stopped_rtnl(struct wiphy *wiphy, uint64_t reqid) {}

/* ============================================================
 * AP settings (POC: no-op)
 * ============================================================ */
struct cfg80211_ap_settings {
    struct ieee80211_channel *channel;
    struct cfg80211_chan_def chandef;
    uint8_t  *ssid;
    size_t   ssid_len;
    uint8_t  *bssid;
    bool     hidden_ssid;
    struct {
        const uint8_t *head;
        size_t head_len;
        const uint8_t *tail;
        size_t tail_len;
        const uint8_t *probe_resp;
        size_t probe_resp_len;
    } beacon;
    struct cfg80211_crypto_settings crypto;
    bool     privacy;
    const uint8_t *beacon_ies;
    size_t   beacon_ies_len;
    const uint8_t *probe_resp_ies;
    size_t   probe_resp_ies_len;
    const uint8_t *assocresp_ies;
    size_t   assocresp_ies_len;
    int      beacon_interval;
    int      dtim_period;
    bool     ht_required;
    bool     vht_required;
    bool     p2p_ctwindow;
    bool     p2p_opp_ps;
    uint16_t inactivity_timeout;
};

/* ============================================================
 * Connect / disconnect / roam notifications
 * ============================================================ */
static inline void cfg80211_connect_result(struct net_device *dev,
    const uint8_t *bssid, const uint8_t *req_ie, size_t req_ie_len,
    const uint8_t *resp_ie, size_t resp_ie_len,
    uint16_t status, gfp_t gfp) {
    fprintf(stderr, "cfg80211: connect_result status=%d\n", status);
}

/* cfg80211_roam_info — defined below with links[] field */
static inline void cfg80211_roamed(struct net_device *dev,
    struct cfg80211_roam_info *info, gfp_t gfp) {
    fprintf(stderr, "cfg80211: roamed\n");
}

static inline void cfg80211_disconnected(struct net_device *dev,
    uint16_t reason, const uint8_t *ie, size_t ie_len,
    bool locally_generated, gfp_t gfp) {
    fprintf(stderr, "cfg80211: disconnected reason=%d\n", reason);
}

/* ============================================================
 * Management frame RX/TX
 * ============================================================ */
static inline void cfg80211_rx_mgmt(struct wireless_dev *wdev, int freq,
    int sig_dbm, const uint8_t *buf, size_t len, uint32_t flags) {
    /* POC: discard management frames */
}

static inline void cfg80211_rx_mgmt_dev(struct net_device *dev, int freq,
    int sig_dbm, const uint8_t *buf, size_t len, uint32_t flags) {
}

static inline void cfg80211_mgmt_tx_status(struct wireless_dev *wdev,
    uint64_t cookie, const uint8_t *buf, size_t len, bool ack, gfp_t gfp) {}

static inline void cfg80211_rx_spurious_frame(struct net_device *dev,
    const uint8_t *addr, gfp_t gfp) {}

static inline void cfg80211_rx_spurious_frame2(struct net_device *dev,
    const uint8_t *addr, int frame_type, gfp_t gfp) {}

static inline void cfg80211_rx_unexpected_4addr_frame(struct net_device *dev,
    const uint8_t *addr, gfp_t gfp) {}

static inline void cfg80211_rx_unprot_mlme_mgmt(struct net_device *dev,
    const uint8_t *buf, size_t len) {}

static inline void cfg80211_report_obss_beacon(struct wiphy *wiphy,
    const uint8_t *frame, size_t len, int freq, int sig_dbm) {}

static inline void cfg80211_notify_new_peer_candidate(struct net_device *dev,
    const uint8_t *addr, const uint8_t *ie, int ie_len, int sig_dbm, gfp_t gfp) {}

/* ============================================================
 * Fast Transition (FT / 802.11r)
 * ============================================================ */
struct cfg80211_ft_event_params {
    const uint8_t *target_ap;
    const uint8_t *ies;
    size_t ies_len;
    const uint8_t *ric_ies;
    size_t ric_ies_len;
};

static inline void cfg80211_ft_event(struct net_device *dev,
    struct cfg80211_ft_event_params *ft_event) {}

/* ============================================================
 * Key management
 * ============================================================ */
struct key_params {
    const uint8_t *key;
    const uint8_t *seq;
    int   key_len;
    int   seq_len;
    uint32_t cipher;
};

static inline void cfg80211_michael_mic_failure(struct net_device *dev,
    const uint8_t *addr, enum nl80211_key_type key_type, int key_id,
    const uint8_t *tsc, gfp_t gfp) {}

/* ============================================================
 * External auth (WPA3 SAE)
 * ============================================================ */
struct cfg80211_external_auth_params {
    int   action;
    const uint8_t *bssid;
    struct cfg80211_ssid ssid;
    unsigned int key_mgmt_suite;
    uint16_t status;
    const uint8_t *pmkid;
};

static inline int cfg80211_external_auth_request(struct net_device *dev,
    struct cfg80211_external_auth_params *params, gfp_t gfp) {
    return 0;
}

/* ============================================================
 * Radar / DFS / CAC
 * ============================================================ */
struct cfg80211_cac_event {
    int cac_time_ms;
};

static inline void cfg80211_radar_event(struct wiphy *wiphy,
    struct cfg80211_chan_def *chandef, gfp_t gfp) {}

static inline void cfg80211_cac_event(struct net_device *dev,
    const struct cfg80211_cac_event *event, gfp_t gfp) {}

/* cfg80211_beacon_data */
struct cfg80211_beacon_data {
    const uint8_t *head;
    size_t head_len;
    const uint8_t *tail;
    size_t tail_len;
    const uint8_t *beacon_ies;
    size_t beacon_ies_len;
    const uint8_t *proberesp_ies;
    size_t proberesp_ies_len;
    const uint8_t *assocresp_ies;
    size_t assocresp_ies_len;
    const uint8_t *probe_resp;
    size_t probe_resp_len;
};

/* ============================================================
 * Remain-on-channel (ROC)
 * ============================================================ */
static inline void cfg80211_ready_on_channel(struct wireless_dev *wdev,
    uint64_t cookie, struct ieee80211_channel *chan,
    unsigned int duration, gfp_t gfp) {}

static inline void cfg80211_ready_on_channel_dev(struct net_device *dev,
    uint64_t cookie, struct ieee80211_channel *chan,
    unsigned int duration, gfp_t gfp) {}

static inline void cfg80211_remain_on_channel_expired(struct wireless_dev *wdev,
    uint64_t cookie, struct ieee80211_channel *chan, gfp_t gfp) {}

/* ============================================================
 * Testmode
 * ============================================================ */
static inline struct sk_buff *cfg80211_testmode_alloc_reply_skb(struct wiphy *wiphy, int approxlen) {
    return alloc_skb(approxlen, GFP_KERNEL);
}

static inline int cfg80211_testmode_reply(struct sk_buff *skb) {
    kfree_skb(skb);
    return 0;
}

static inline int cfg80211_testmode_alloc_event_skb(struct wiphy *wiphy, int approxlen, gfp_t gfp) {
    return 0;
}

static inline void cfg80211_testmode_event(struct sk_buff *skb, gfp_t gfp) {
    kfree_skb(skb);
}

/* ============================================================
 * QoS — 802.1D classification
 * ============================================================ */
#define IEEE80211_QOS_CTL_TAG1D_MASK 0x07

static inline int _aic_classify8021d(struct sk_buff *skb, void *qos) {
    (void)skb; (void)qos;
    return 0;
}
#define cfg80211_classify8021d(skb, ...) _aic_classify8021d(skb, ##__VA_ARGS__)

/* ============================================================
 * IE parsing
 * ============================================================ */
static inline const uint8_t *cfg80211_find_ie(uint8_t eid,
    const uint8_t *ies, int len) {
    while (len > 1) {
        if (ies[0] == eid)
            return ies;
        len -= ies[1] + 2;
        ies += ies[1] + 2;
    }
    return NULL;
}

static inline const uint8_t *cfg80211_find_ext_ie(uint8_t ext_eid,
    const uint8_t *ies, int len) {
    while (len > 1) {
        if (ies[0] == WLAN_EID_EXTENSION && len > 2 && ies[2] == ext_eid)
            return ies;
        len -= ies[1] + 2;
        ies += ies[1] + 2;
    }
    return NULL;
}

static inline const uint8_t *cfg80211_find_ie_match(uint8_t eid,
    const uint8_t *ies, int len, const uint8_t *match, int match_len,
    int match_offset) {
    while (len > 1) {
        if (ies[0] == eid && ies[1] >= match_offset + match_len &&
            memcmp(ies + 2 + match_offset, match, match_len) == 0)
            return ies;
        len -= ies[1] + 2;
        ies += ies[1] + 2;
    }
    return NULL;
}

/* ============================================================
 * ieee80211_get_channel
 * ============================================================ */
static inline struct ieee80211_channel *ieee80211_get_channel(
    struct wiphy *wiphy, int freq) {
    for (int band = 0; band < NUM_NL80211_BANDS; band++) {
        struct ieee80211_supported_band *sband = wiphy->bands[band];
        if (!sband) continue;
        for (int i = 0; i < sband->n_channels; i++) {
            if (sband->channels[i].center_freq == freq)
                return &sband->channels[i];
        }
    }
    return NULL;
}

/* ============================================================
 * ieee80211 management frame definitions
 * ============================================================ */
struct ieee80211_hdr {
    uint16_t frame_control;
    uint16_t duration_id;
    uint8_t  addr1[6];
    uint8_t  addr2[6];
    uint8_t  addr3[6];
    uint16_t seq_ctrl;
    uint8_t  addr4[6];
} __attribute__((packed));

struct ieee80211_hdr_3addr {
    uint16_t frame_control;
    uint16_t duration_id;
    uint8_t  addr1[6];
    uint8_t  addr2[6];
    uint8_t  addr3[6];
    uint16_t seq_ctrl;
} __attribute__((packed));

#define IEEE80211_FCTL_VERS         0x0003
#define IEEE80211_FCTL_FTYPE        0x000c
#define IEEE80211_FCTL_STYPE        0x00f0
#define IEEE80211_FCTL_TODS         0x0100
#define IEEE80211_FCTL_FROMDS       0x0200
#define IEEE80211_FCTL_MOREFRAGS    0x0400
#define IEEE80211_FCTL_RETRY        0x0800
#define IEEE80211_FCTL_PM           0x1000
#define IEEE80211_FCTL_MOREDATA     0x2000
#define IEEE80211_FCTL_PROTECTED    0x4000
#define IEEE80211_FCTL_ORDER        0x8000

#define IEEE80211_FTYPE_MGMT        0x0000
#define IEEE80211_FTYPE_CTL         0x0004
#define IEEE80211_FTYPE_DATA        0x0008

#define IEEE80211_STYPE_ASSOC_REQ   0x0000
#define IEEE80211_STYPE_ASSOC_RESP  0x0010
#define IEEE80211_STYPE_REASSOC_REQ 0x0020
#define IEEE80211_STYPE_REASSOC_RESP 0x0030
#define IEEE80211_STYPE_PROBE_REQ   0x0040
#define IEEE80211_STYPE_PROBE_RESP  0x0050
#define IEEE80211_STYPE_BEACON      0x0080
#define IEEE80211_STYPE_ATIM        0x0090
#define IEEE80211_STYPE_DISASSOC    0x00A0
#define IEEE80211_STYPE_AUTH        0x00B0
#define IEEE80211_STYPE_DEAUTH      0x00C0
#define IEEE80211_STYPE_ACTION      0x00D0
#define IEEE80211_STYPE_DATA        0x0000
#define IEEE80211_STYPE_QOS_DATA    0x0080
#define IEEE80211_STYPE_NULLFUNC    0x0040

#define IEEE80211_FCTL_FTYPE        0x000c
#define IEEE80211_FCTL_STYPE        0x00f0

static inline int ieee80211_is_mgmt(uint16_t fc) {
    return (fc & IEEE80211_FCTL_FTYPE) == IEEE80211_FTYPE_MGMT;
}
static inline int ieee80211_is_data(uint16_t fc) {
    return (fc & IEEE80211_FCTL_FTYPE) == IEEE80211_FTYPE_DATA;
}
static inline int ieee80211_is_ctl(uint16_t fc) {
    return (fc & IEEE80211_FCTL_FTYPE) == IEEE80211_FTYPE_CTL;
}
static inline int ieee80211_is_action(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_ACTION;
}
static inline int ieee80211_is_probe_req(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_PROBE_REQ;
}
static inline int ieee80211_is_probe_resp(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_PROBE_RESP;
}
static inline int ieee80211_is_beacon(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_BEACON;
}
static inline int ieee80211_is_auth(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_AUTH;
}
static inline int ieee80211_is_deauth(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_DEAUTH;
}
static inline int ieee80211_is_assoc_req(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_ASSOC_REQ;
}
static inline int ieee80211_is_assoc_resp(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_ASSOC_RESP;
}
static inline int ieee80211_is_reassoc_req(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_REASSOC_REQ;
}
static inline int ieee80211_is_reassoc_resp(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_REASSOC_RESP;
}
static inline int ieee80211_is_disassoc(uint16_t fc) {
    return ieee80211_is_mgmt(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_DISASSOC;
}
static inline int ieee80211_is_data_present(uint16_t fc) {
    return ieee80211_is_data(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_DATA;
}
static inline int ieee80211_is_qos_data(uint16_t fc) {
    return ieee80211_is_data(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_QOS_DATA;
}
static inline int ieee80211_is_nullfunc(uint16_t fc) {
    return ieee80211_is_data(fc) &&
        (fc & IEEE80211_FCTL_STYPE) == IEEE80211_STYPE_NULLFUNC;
}
static inline int ieee80211_has_tods(uint16_t fc) {
    return (fc & IEEE80211_FCTL_TODS) != 0;
}
static inline int ieee80211_has_fromds(uint16_t fc) {
    return (fc & IEEE80211_FCTL_FROMDS) != 0;
}
static inline int ieee80211_has_a4(uint16_t fc) {
    return (fc & (IEEE80211_FCTL_TODS | IEEE80211_FCTL_FROMDS)) ==
           (IEEE80211_FCTL_TODS | IEEE80211_FCTL_FROMDS);
}
static inline int ieee80211_has_protected(uint16_t fc) {
    return (fc & IEEE80211_FCTL_PROTECTED) != 0;
}
static inline int ieee80211_hdrlen(uint16_t fc) {
    int hdrlen = 24;
    if (ieee80211_has_a4(fc))
        hdrlen = 30;
    if (ieee80211_is_data(fc) && ieee80211_has_a4(fc))
        hdrlen = 30;
    return hdrlen;
}

/* ============================================================
 * ieee80211_mgmt — 802.11 management frame structure
 * ============================================================ */
struct ieee80211_mgmt {
    uint16_t frame_control;
    uint16_t duration;
    uint8_t  da[6];
    uint8_t  sa[6];
    uint8_t  bssid[6];
    uint16_t seq_ctrl;
    union {
        struct {
            uint64_t timestamp;
            uint16_t beacon_int;
            uint16_t capab_info;
            uint8_t  ssid[2 + 32];
            uint8_t  variable[0];
        } __attribute__((packed)) beacon;
        struct {
            uint16_t capab_info;
            uint16_t listen_interval;
            uint8_t  variable[0];
        } __attribute__((packed)) assoc_req;
        struct {
            uint16_t capab_info;
            uint16_t status_code;
            uint16_t aid;
            uint8_t  variable[0];
        } __attribute__((packed)) assoc_resp;
        struct {
            uint16_t capab_info;
            uint16_t listen_interval;
            uint8_t  current_ap[6];
            uint8_t  variable[0];
        } __attribute__((packed)) reassoc_req;
        struct {
            uint16_t capab_info;
            uint16_t status_code;
            uint16_t aid;
            uint8_t  variable[0];
        } __attribute__((packed)) reassoc_resp;
        struct {
            uint64_t timestamp;
            uint16_t beacon_int;
            uint16_t capab_info;
            uint8_t  variable[0];
        } __attribute__((packed)) probe_resp;
        struct {
            uint16_t auth_alg;
            uint16_t auth_transaction;
            uint16_t status_code;
            uint8_t  variable[0];
        } __attribute__((packed)) auth;
        struct {
            uint16_t reason_code;
            uint8_t  variable[0];
        } __attribute__((packed)) deauth;
        struct {
            uint16_t reason_code;
            uint8_t  variable[0];
        } __attribute__((packed)) disassoc;
        struct {
            uint8_t  category;
            uint8_t  variable[0];
        } __attribute__((packed)) action;
    } u;
} __attribute__((packed));

/* ieee80211_ht_cap (802.11 HT capabilities IE) */
struct ieee80211_ht_cap {
    uint16_t cap_info;
    uint8_t ampdu_params_info;
    struct ieee80211_mcs_info mcs;
    uint16_t extended_ht_cap_info;
    uint32_t tx_BF_cap_info;
    uint8_t antenna_selection_info;
} __attribute__((packed));

/* ieee80211_vht_cap (802.11 IE format, different from cfg80211's ieee80211_sta_vht_cap) */
struct ieee80211_vht_cap {
    uint32_t vht_cap_info;
    struct ieee80211_vht_mcs_info supp_mcs;
} __attribute__((packed));

/* ieee80211_vht_operation (VHT operation IE) */
struct ieee80211_vht_operation {
    uint8_t chan_width;
    uint8_t center_freq_seg0_idx;
    uint8_t center_freq_seg1_idx;
    uint16_t basic_mcs_set;
} __attribute__((packed));

enum ieee80211_vht_chanwidth {
    IEEE80211_VHT_CHANWIDTH_USE_HT     = 0,
    IEEE80211_VHT_CHANWIDTH_80MHZ      = 1,
    IEEE80211_VHT_CHANWIDTH_160MHZ     = 2,
    IEEE80211_VHT_CHANWIDTH_80P80MHZ   = 3,
};

#define IEEE80211_MAX_FRAME_LEN 2352

#define ETH_P_PAE           0x888E
#define WLAN_AUTH_OPEN      0
#define WLAN_AUTH_SHARED_KEY 1
#define WLAN_AUTH_FT        2
#define WLAN_AUTH_SAE       3

#define IEEE80211_BSS_TYPE_ESS       1
#define IEEE80211_BSS_TYPE_IBSS      2
#define IEEE80211_BSS_TYPE_MBSS      3

#define WLAN_STATUS_SUCCESS          0
#define WLAN_STATUS_UNSPECIFIED_FAILURE 1
#define WLAN_STATUS_NOT_SUPPORTED_AUTH_ALG 13

#define WLAN_EXT_CAPA5_TDLS_CH_SW_PROHIBITED 0x01

#define NL80211_EXTERNAL_AUTH_START  0
#define NL80211_EXTERNAL_AUTH_ABORT  1

/* cfg80211_scan_info */
struct cfg80211_scan_info {
    uint64_t scan_start_tsf;
    uint8_t tsf_bssid[6];
    bool aborted;
};

/* cfg80211_sched_scan_request */
struct cfg80211_sched_scan_request {
    struct wiphy *wiphy;
    struct net_device *dev;
    uint64_t reqid;
    struct cfg80211_ssid *ssids;
    int n_ssids;
    int n_channels;
    struct ieee80211_channel *channels[64];
    const uint8_t *ie;
    size_t ie_len;
    uint32_t flags;
    uint8_t mac_addr[6];
    uint8_t mac_addr_mask[6];
    int n_match_sets;
    struct { struct cfg80211_ssid ssid; } *match_sets;
    uint64_t scan_start;
};

/* cfg80211_roam_info links */
struct cfg80211_roam_info {
    struct ieee80211_channel *channel;
    const uint8_t *bssid;
    const uint8_t *req_ie;
    size_t   req_ie_len;
    const uint8_t *resp_ie;
    size_t   resp_ie_len;
    struct {
        struct ieee80211_channel *channel;
        const uint8_t *bssid;
    } links[2];
};

/* ============================================================
 * Additional types needed by rwnx_defs.h
 * ============================================================ */

/* nl80211 mesh */
enum nl80211_mesh_power_mode {
    NL80211_MESH_POWER_ACTIVE,
    NL80211_MESH_POWER_LIGHT_SLEEP,
    NL80211_MESH_POWER_DEEP_SLEEP,
};

/* Mesh types (forward decls — mesh functions are stubbed) */
struct mesh_config {
    int dot11MeshForwarding;
    int power_mode;
    int dummy;
};
struct mesh_setup;

/* Scan limits */
#define SCAN_SSID_MAX   3
#define SCAN_CHANNEL_MAX 42

/* net_device_stats */
struct net_device_stats {
    unsigned long rx_packets, tx_packets, rx_bytes, tx_bytes;
    unsigned long rx_errors, tx_errors, rx_dropped, tx_dropped;
};

/* IEEE802.11 AMPDU */
#define IEEE80211_MAX_AMPDU_BUF     256
#define IEEE80211_MAX_AMPDU_BUF_HE  256

/* IEEE802.11 HT MPDU density */
#define IEEE80211_HT_MPDU_DENSITY_NONE   0
#define IEEE80211_HT_MPDU_DENSITY_0_25   1
#define IEEE80211_HT_MPDU_DENSITY_0_5    2
#define IEEE80211_HT_MPDU_DENSITY_1      3
#define IEEE80211_HT_MPDU_DENSITY_2      4
#define IEEE80211_HT_MPDU_DENSITY_4      5
#define IEEE80211_HT_MPDU_DENSITY_8      6
#define IEEE80211_HT_MPDU_DENSITY_16     7

#define IEEE80211_NUM_TIDS            16
#define IEEE80211_MAX_AMPDU_BUF_EHT   256

/* tasklet (just a simple stub) */
struct tasklet_struct {
    void (*func)(unsigned long);
    unsigned long data;
};

/* FIF flags (used by FullMAC monitor mode) */
#define FIF_PROMISC_IN_BSS      0x0001
#define FIF_ALLMULTI            0x0002
#define FIF_FCSFAIL             0x0004
#define FIF_PLCPFAIL            0x0008
#define FIF_CONTROL             0x0010
#define FIF_OTHER_BSS           0x0020
#define FIF_PSPOLL              0x0040
#define FIF_PROBE_REQ           0x0080
#define FIF_BCN_PRBRESP_PROMISC 0x0100

/* IEEE802.11 HT capabilities */
#define IEEE80211_HT_CAP_LDPC_CODING          0x0001
#define IEEE80211_HT_CAP_SUP_WIDTH_20_40      0x0002
#define IEEE80211_HT_CAP_SM_PS                0x000C
#define IEEE80211_HT_CAP_SM_PS_SHIFT          2
#define IEEE80211_HT_CAP_GRN_FLD              0x0010
#define IEEE80211_HT_CAP_SGI_20               0x0020
#define IEEE80211_HT_CAP_SGI_40               0x0040
#define IEEE80211_HT_CAP_TX_STBC              0x0080
#define IEEE80211_HT_CAP_RX_STBC              0x0300
#define IEEE80211_HT_CAP_RX_STBC_SHIFT        8
#define IEEE80211_HT_CAP_DELAY_BA             0x0400
#define IEEE80211_HT_CAP_MAX_AMSDU            0x0800
#define IEEE80211_HT_CAP_DSSSCCK40            0x1000
#define IEEE80211_HT_CAP_LSIG_TXOP_PROT       0x8000

#define IEEE80211_HT_AMPDU_PARM_DENSITY_SHIFT 2
#define IEEE80211_HT_AMPDU_PARM_DENSITY       0x001C

/* station_parameters and link_station_parameters (from cfg80211.h) */
struct link_station_parameters {
    const uint8_t *mld_mac;
    int link_id;
    const uint8_t *link_mac;
    const uint8_t *supported_rates;
    uint8_t supported_rates_len;
    const struct ieee80211_ht_cap *ht_capa;
    const struct ieee80211_vht_cap *vht_capa;
    uint8_t opmode_notif;
    bool opmode_notif_used;
    const struct ieee80211_he_cap_elem *he_capa;
    uint8_t he_capa_len;
};

struct station_parameters {
    struct net_device *vlan;
    uint32_t sta_flags_mask, sta_flags_set;
    uint32_t sta_modify_mask;
    int listen_interval;
    uint16_t aid;
    uint16_t vlan_id;
    uint16_t peer_aid;
    uint8_t plink_action;
    uint8_t plink_state;
    uint8_t uapsd_queues;
    uint8_t max_sp;
    enum nl80211_mesh_power_mode local_pm;
    uint16_t capability;
    const uint8_t *ext_capab;
    uint8_t ext_capab_len;
    const uint8_t *supported_channels;
    uint8_t supported_channels_len;
    const uint8_t *supported_oper_classes;
    uint8_t supported_oper_classes_len;
    int support_p2p_ps;
    uint16_t airtime_weight;
    struct link_station_parameters link_sta_params;
};
/* ============================================================
 * Radiotap (simplified — enough for iterators)
 * ============================================================ */
struct ieee80211_radiotap_iterator {
    int dummy;
};

static inline int ieee80211_radiotap_iterator_init(
    struct ieee80211_radiotap_iterator *iter,
    void *radiotap_header, int max_length, void *vns) {
    return 0;
}

static inline int ieee80211_radiotap_iterator_next(
    struct ieee80211_radiotap_iterator *iter) {
    return -1;
}

/* ============================================================
 * MAC address helpers
 * ============================================================ */
static inline int ether_addr_equal(const uint8_t *a, const uint8_t *b) {
    return memcmp(a, b, 6) == 0;
}

static inline int is_zero_ether_addr(const uint8_t *a) {
    static const uint8_t zero[6] = {0};
    return memcmp(a, zero, 6) == 0;
}

static inline int is_broadcast_ether_addr(const uint8_t *a) {
    static const uint8_t bc[6] = {0xff,0xff,0xff,0xff,0xff,0xff};
    return memcmp(a, bc, 6) == 0;
}

static inline int is_multicast_ether_addr(const uint8_t *a) {
    return a[0] & 0x01;
}

static inline void eth_random_addr(uint8_t *addr) {
    for (int i = 0; i < 6; i++)
        addr[i] = rand() & 0xff;
    addr[0] &= 0xfe;
    addr[0] |= 0x02;
}

static inline void eth_zero_addr(uint8_t *addr) {
    memset(addr, 0, 6);
}

#define is_valid_ether_addr(a)  (!is_multicast_ether_addr(a) && !is_zero_ether_addr(a))

static inline int ether_addr_copy(uint8_t *dst, const uint8_t *src) {
    memcpy(dst, src, 6);
    return 0;
}

/* ============================================================
 * IP helpers
 * ============================================================ */
#define ntohs(x) be16toh(x)
#define ntohl(x) be32toh(x)
#define htons(x) htobe16(x)
#define htonl(x) htobe32(x)

/* ============================================================
 * s8_l / u8_l — little-endian struct member types used by FullMAC firmware messages
 * ============================================================ */
typedef uint8_t  u8_l;
typedef uint16_t u16_l;
typedef uint32_t u32_l;
typedef int8_t   s8_l;
typedef int16_t  s16_l;
typedef int32_t  s32_l;

/* byte array types used in firmware message structs */
/* struct mac_addr is defined by FullMAC's lmac_mac.h — don't redefine */

/* ============================================================
 * Kernel version checks for conditional compilation in FullMAC
 * ============================================================ */
#define HIGH_KERNEL_VERSION KERNEL_VERSION(6, 1, 0)

/* Config options used by FullMAC code */
#define CONFIG_SCHED_SCAN          1
/* CONFIG_RADAR_OR_IR_DETECT — disabled (radar code uses incomplete rwnx_radar struct fields) */
#undef CONFIG_RADAR_OR_IR_DETECT
#define CONFIG_TEMP_COMP           1
#define CONFIG_USE_WIRELESS_EXT    1
#define CONFIG_WPA3_FOR_OLD_KERNEL 1
#define CONFIG_PLATFORM_UBUNTU     1
#define CONFIG_SW_LA 0

/* ============================================================
 * Other preprocessor features used by FullMAC
 * ============================================================ */
#define __must_check
#define __maybe_unused  __attribute__((unused))
#define ____cacheline_aligned
#define ____cacheline_aligned_in_smp
#define L1_CACHE_BYTES 64

typedef int netdev_tx_t;
#define NETDEV_TX_OK 0
#define NETDEV_TX_BUSY 1
#define __read_mostly
#define __acquires(x)
#define __releases(x)
#define __acquire(x)    do {} while(0)
#define __release(x)    do {} while(0)
#define __printf(a, b)  __attribute__((format(printf, a, b)))
#define fallthrough     __attribute__((fallthrough))

/* access_ok & copy to/from user */
#define access_ok(type, addr, size)     1
#define copy_to_user(to, from, n)       (memcpy(to, from, n), 0)
#define copy_from_user(to, from, n)     (memcpy(to, from, n), 0)

#endif /* CFG80211_SHIM_H */
#define IEEE80211_HT_MAX_AMPDU_64K     1
#define IEEE80211_HT_MCS_TX_DEFINED     0x01
#define IEEE80211_HT_MCS_TX_RX_DIFF      0x02
#define IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT 23
#define IEEE80211_VHT_MCS_NOT_SUPPORTED  3
#define IEEE80211_VHT_MCS_SUPPORT_0_9    2
#define IEEE80211_VHT_MCS_SUPPORT_0_8    1
#define IEEE80211_VHT_MCS_SUPPORT_0_7    0

/* txrx_stypes */
#define IEEE80211_NUM_TIDS 16
struct ieee80211_txrx_stypes {
    uint16_t tx;
    uint16_t rx;
};

/* NL80211 TXQ */
#define NL80211_TXQ_Q_VO 0
#define NL80211_TXQ_Q_VI 1
#define NL80211_TXQ_Q_BE 2
#define NL80211_TXQ_Q_BK 3

/* cfg80211_beacon_data */
/* net_device_ops */
struct net_device_ops {
    int  (*ndo_open)(struct net_device *dev);
    int  (*ndo_stop)(struct net_device *dev);
    int  (*ndo_start_xmit)(struct sk_buff *skb, struct net_device *dev);
    struct net_device_stats* (*ndo_get_stats)(struct net_device *dev);
    int  (*ndo_siocdevprivate)(struct net_device *dev, void *ifr, void *data, int cmd);
    int  (*ndo_set_mac_address)(struct net_device *dev, void *addr);
    uint16_t (*ndo_select_queue)(struct net_device *dev, struct sk_buff *skb, struct net_device *sb_dev);
};

/* cfg80211_beacon_data {
    const uint8_t *head;
    size_t head_len;
    const uint8_t *tail;
    size_t tail_len;
    const uint8_t *beacon_ies;
    size_t beacon_ies_len;
    const uint8_t *proberesp_ies;
    size_t proberesp_ies_len;
    const uint8_t *assocresp_ies;
    size_t assocresp_ies_len;
    const uint8_t *probe_resp;
    size_t probe_resp_len;
};

/* WMM QoS Info */
#define IEEE80211_WMM_IE_STA_QOSINFO_AC_VO 0x000f
#define IEEE80211_WMM_IE_STA_QOSINFO_AC_VI 0x00f0
#define IEEE80211_WMM_IE_STA_QOSINFO_AC_BE 0x0f00
#define IEEE80211_WMM_IE_STA_QOSINFO_AC_BK 0xf000

/* LOGDATA log level */
#define LOGDATA 0x00


/* cfg80211_csa_settings — channel switch announcement settings */
struct cfg80211_csa_settings {
    struct cfg80211_chan_def chandef;
    uint8_t block_tx;
    uint8_t count;
    uint8_t link_id;
    uint16_t radar_required;
    struct cfg80211_beacon_data beacon_csa;
    struct cfg80211_beacon_data beacon_after;
    int n_counter_offsets_beacon;
    const uint16_t *counter_offsets_beacon;
};


/* cfg80211_mgmt_tx_params */
struct cfg80211_mgmt_tx_params {
    struct ieee80211_channel *chan;
    bool offchan;
    unsigned int wait;
    const uint8_t *buf;
    size_t len;
    bool no_cck;
    bool dont_wait_for_ack;
    int n_csa_offsets;
    const uint16_t *csa_offsets;
    int link_id;
};


/* bss_parameters */
struct bss_parameters {
    int use_cts_prot;
    int use_short_preamble;
    int use_short_slot_time;
    uint8_t basic_rates[16];
    uint8_t basic_rates_len;
    int ap_isolate;
    int ht_opmode;
    int p2p_ctwindow;
    int p2p_opp_ps;
};

/* cfg80211_update_ft_ies_params */
struct cfg80211_update_ft_ies_params {
    const uint8_t *md;
    const uint8_t *ie;
    size_t ie_len;
};

/* vif_params */
struct vif_params {
    int use_4addr;
    uint8_t macaddr[6];
};

/* Move cfg80211_beacon_data before its use */
#define EALREADY 37
#define EINPROGRESS 36
#define NL80211_STA_FLAG_TDLS_PEER (1<<9)
#define NL80211_STA_FLAG_WME (1<<0)

/* More station_parameters fields */
/* (struct station_parameters is defined above, extend with missing fields) */

/* station_del_parameters */
struct station_del_parameters {
    const uint8_t *mac;
    uint8_t subtype;
    uint16_t reason_code;
};

/* station_info */
struct rate_info {
    uint8_t flags;
    uint8_t bw;
    uint8_t he_dcm;
    uint8_t he_gi;
    uint8_t he_ru_alloc;
    uint16_t mcs;
    uint16_t legacy;
    uint8_t nss;
};

struct station_info {
    uint64_t filled;
    uint32_t connected_time;
    uint32_t inactive_time;
    uint64_t assoc_at;
    uint64_t rx_bytes;
    uint64_t tx_bytes;
    uint16_t llid;
    uint16_t plid;
    uint8_t plink_state;
    int8_t signal;
    int8_t signal_avg;
    uint8_t chains;
    int8_t chain_signal[4];
    int8_t chain_signal_avg[4];
    uint32_t rx_packets;
    uint32_t tx_packets;
    uint32_t tx_retries;
    uint32_t tx_failed;
    uint32_t rx_dropped_misc;
    int generation;
    const uint8_t *assoc_req_ies;
    size_t assoc_req_ies_len;
    uint32_t beacon_loss_count;
    int64_t t_offset;
    enum nl80211_mesh_power_mode local_pm;
    enum nl80211_mesh_power_mode peer_pm;
    enum nl80211_mesh_power_mode nonpeer_pm;
    uint32_t expected_throughput;
    uint64_t tx_duration;
    uint64_t rx_duration;
    uint64_t rx_beacon;
    uint8_t rx_beacon_signal_avg;
    uint8_t connected_to_gate;
    int8_t ack_signal;
    int8_t avg_ack_signal;
    struct rate_info txrate;
    struct rate_info rxrate;
    uint16_t airtime_weight;
};

/* More NL80211_STA_FLAG_* */
#define NL80211_STA_FLAG_AUTHORIZED     (1<<1)
#define NL80211_STA_FLAG_SHORT_PREAMBLE (1<<2)
#define NL80211_STA_FLAG_ASSOCIATED     (1<<6)
#define NL80211_STA_FLAG_AUTHENTICATED  (1<<7)
#define NL80211_STA_FLAG_MFP            (1<<12)

#define NL80211_MESH_POWER_UNKNOWN      0

/* cfg80211_match_set with ssid */
#undef cfg80211_match_set

#define ENOENT           2
#define EPIPE           32
#define NUM_NL80211_PLINK_STATES 6
#define STATION_PARAM_APPLY_PLINK_STATE (1<<3)
#define WLAN_EXT_CAPA4_TDLS_CHAN_SWITCH 0x08

/* ieee80211_max_chains */
#define IEEE80211_MAX_CHAINS 4

/* rate_info stub */
#define RATE_INFO_FLAGS_MCS 0x02
#define RATE_INFO_FLAGS_SHORT_GI 0x04


/* sta_bss_parameters */
struct sta_bss_parameters {
    uint8_t flags;
    uint16_t dtim_period;
    uint16_t beacon_interval;
};

/* nl80211_sta_flag_update */
struct nl80211_sta_flag_update {
    uint32_t mask;
    uint32_t set;
};

/* cfg80211_tid_stats */
struct cfg80211_tid_stats {
    uint32_t rx_msdu;
    uint32_t tx_msdu;
    uint32_t tx_msdu_retries;
    uint32_t tx_msdu_failed;
};


#define ENOBUFS  55
#define ENODATA  61

/* ieee80211_txq_params */
enum nl80211_ac {
    NL80211_AC_VO,
    NL80211_AC_VI,
    NL80211_AC_BE,
    NL80211_AC_BK,
    NL80211_NUM_ACS
};
struct ieee80211_txq_params {
    enum nl80211_ac ac;
    uint16_t txop;
    uint16_t cwmin;
    uint16_t cwmax;
    uint8_t aifs;
};

/* survey_info */
struct survey_info {
    struct ieee80211_channel *channel;
    uint64_t channel_time;
    uint64_t channel_time_busy;
    uint64_t channel_time_rx;
    uint64_t channel_time_tx;
    uint64_t time;
    uint64_t time_busy;
    uint32_t filled;
    int8_t noise;
};


#define RATE_INFO_BW_20      0
#define RATE_INFO_BW_40      1
#define RATE_INFO_BW_80      2
#define RATE_INFO_BW_160     3
#define RATE_INFO_BW_HE_RU   5

#define NL80211_STA_INFO_TX_BITRATE    (1<<14)
#define NL80211_STA_INFO_TX_FAILED     (1<<12)


/* More NL80211_STA_INFO_* */
#define NL80211_STA_INFO_INACTIVE_TIME  (1<<0)
#define NL80211_STA_INFO_RX_BYTES64    (1<<1)
#define NL80211_STA_INFO_TX_BYTES64    (1<<2)
#define NL80211_STA_INFO_SIGNAL        (1<<3)
#define NL80211_STA_INFO_RX_BITRATE    (1<<8)
#define NL80211_STA_INFO_RX_PACKETS    (1<<9)
#define NL80211_STA_INFO_TX_PACKETS    (1<<10)

#define RATE_INFO_FLAGS_VHT_MCS   0x08
#define RATE_INFO_FLAGS_HE_MCS    0x10

/* mpath_info stub */
struct mpath_info {
    int generation;
    uint32_t filled;
    uint8_t  dst[6];
    uint8_t  next_hop[6];
    uint32_t flags;
    uint32_t discovery_timeout;
    uint32_t discovery_retries;
};

/* rate_info HE fields */
#undef rate_info_fixed


/* More wiphy fields */
#define NL80211_FEATURE_NEED_OBSS_SCAN        (1<<22)
#define NL80211_FEATURE_SK_TX_STATUS          (1<<23)
#define NL80211_FEATURE_VIF_TXPOWER           (1<<24)
#define NL80211_FEATURE_AP_MODE_CHAN_WIDTH_CHANGE (1<<25)
#define NL80211_FEATURE_SAE                   (1<<26)
#define NL80211_FEATURE_TDLS_CHANNEL_SWITCH   (1<<27)

#define WLAN_EXT_CAPA1_EXT_CHANNEL_SWITCHING  0x10
#define WLAN_EXT_CAPA8_OPMODE_NOTIF           0x02

#define INT_MAX 2147483647

#define NL80211_FEATURE_NEED_OBSS_SCAN        (1<<22)
#define NL80211_FEATURE_SK_TX_STATUS          (1<<23) 
#define NL80211_FEATURE_VIF_TXPOWER           (1<<24)
#define NL80211_FEATURE_AP_MODE_CHAN_WIDTH_CHANGE (1<<25)
#define NL80211_FEATURE_SAE                   (1<<26)
#define NL80211_FEATURE_TDLS_CHANNEL_SWITCH   (1<<27)
#define WLAN_EXT_CAPA1_EXT_CHANNEL_SWITCHING  0x10
#define WLAN_EXT_CAPA8_OPMODE_NOTIF           0x02
#define NET_NAME_UNKNOWN 0
#define rwnx_sw_txhdr rwnx_sta_addr
