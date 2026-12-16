#pragma once
#include <cstdint>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
typedef enum {
  WIFI_AUTH_OPEN = 0, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA_WPA2_PSK,
  WIFI_AUTH_ENTERPRISE, WIFI_AUTH_WPA2_ENTERPRISE = WIFI_AUTH_ENTERPRISE, WIFI_AUTH_WPA3_PSK,
  WIFI_AUTH_WPA2_WPA3_PSK, WIFI_AUTH_WAPI_PSK, WIFI_AUTH_OWE, WIFI_AUTH_WPA3_ENT_192, WIFI_AUTH_MAX
} wifi_auth_mode_t;
typedef enum { WIFI_PKT_MGMT, WIFI_PKT_CTRL, WIFI_PKT_DATA, WIFI_PKT_MISC } wifi_promiscuous_pkt_type_t;
typedef enum { WIFI_SECOND_CHAN_NONE = 0, WIFI_SECOND_CHAN_ABOVE, WIFI_SECOND_CHAN_BELOW } wifi_second_chan_t;
typedef enum { WIFI_IF_STA = 0, WIFI_IF_AP } wifi_interface_t;
typedef enum { WIFI_MODE_NULL = 0, WIFI_MODE_STA, WIFI_MODE_AP, WIFI_MODE_APSTA } wifi_mode_t;
typedef enum { WIFI_PS_NONE = 0, WIFI_PS_MIN_MODEM, WIFI_PS_MAX_MODEM } wifi_ps_type_t;
// Same field set as ESP-IDF's wifi_pkt_rx_ctrl_t (only rssi/channel/sig_len are read).
typedef struct {
  signed rssi : 8;
  unsigned rate : 5;
  unsigned sig_mode : 2;
  unsigned mcs : 7;
  unsigned cwb : 1;
  unsigned channel : 4;
  unsigned secondary_channel : 4;
  signed noise_floor : 8;
  unsigned timestamp : 32;
  unsigned sig_len : 12;
  unsigned rx_state : 8;
} wifi_pkt_rx_ctrl_t;
typedef struct {
  wifi_pkt_rx_ctrl_t rx_ctrl;
  uint8_t payload[0];
} wifi_promiscuous_pkt_t;
typedef struct { uint32_t filter_mask; } wifi_promiscuous_filter_t;
#define WIFI_PROMIS_FILTER_MASK_MGMT 1
#define WIFI_PROMIS_FILTER_MASK_DATA 4
#define WIFI_PROMIS_FILTER_MASK_ALL 0xffffffff
typedef void (*wifi_promiscuous_cb_t)(void* buf, wifi_promiscuous_pkt_type_t type);
// The registered promiscuous callback; harnesses deliver frames through it, as the radio driver does.
extern wifi_promiscuous_cb_t stub_promiscuous_cb;
inline esp_err_t esp_wifi_set_promiscuous_rx_cb(wifi_promiscuous_cb_t cb) { stub_promiscuous_cb = cb; return ESP_OK; }
inline esp_err_t esp_wifi_set_promiscuous(bool) { return ESP_OK; }
inline esp_err_t esp_wifi_set_promiscuous_filter(const wifi_promiscuous_filter_t*) { return ESP_OK; }
inline esp_err_t esp_wifi_set_channel(uint8_t, wifi_second_chan_t) { return ESP_OK; }
inline esp_err_t esp_wifi_get_channel(uint8_t* p, wifi_second_chan_t* s) {
  if (p) *p = 1;
  if (s) *s = WIFI_SECOND_CHAN_NONE;
  return ESP_OK;
}
inline esp_err_t esp_wifi_80211_tx(wifi_interface_t, const void*, int, bool) { return ESP_OK; }
inline esp_err_t esp_wifi_set_mac(wifi_interface_t, const uint8_t*) { return ESP_OK; }
inline esp_err_t esp_wifi_get_mac(wifi_interface_t, uint8_t* m) { for (int i = 0; i < 6; i++) m[i] = (uint8_t)(0x10 + i); return ESP_OK; }
inline esp_err_t esp_wifi_get_mode(wifi_mode_t* m) { if (m) *m = WIFI_MODE_STA; return ESP_OK; }
inline esp_err_t esp_wifi_set_mode(wifi_mode_t) { return ESP_OK; }
inline esp_err_t esp_wifi_set_ps(wifi_ps_type_t) { return ESP_OK; }
inline esp_err_t esp_wifi_stop() { return ESP_OK; }
inline esp_err_t esp_wifi_start() { return ESP_OK; }
inline esp_err_t esp_wifi_set_max_tx_power(int8_t) { return ESP_OK; }
