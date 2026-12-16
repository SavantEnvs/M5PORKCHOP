#pragma once
#include <cstdint>
#include <cstring>
#include "esp_wifi.h"
#define ESP_NOW_ETH_ALEN 6
#define ESP_NOW_KEY_LEN 16
#define ESP_NOW_MAX_DATA_LEN 250
typedef enum { ESP_NOW_SEND_SUCCESS = 0, ESP_NOW_SEND_FAIL } esp_now_send_status_t;
typedef struct {
  uint8_t peer_addr[ESP_NOW_ETH_ALEN];
  uint8_t lmk[ESP_NOW_KEY_LEN];
  uint8_t channel;
  wifi_interface_t ifidx;
  bool encrypt;
  void* priv;
} esp_now_peer_info_t;
typedef void (*esp_now_recv_cb_t)(const uint8_t* mac, const uint8_t* data, int len);
typedef void (*esp_now_send_cb_t)(const uint8_t* mac, esp_now_send_status_t status);
// The registered ESP-NOW callbacks; harnesses deliver received frames through stub_esp_now_recv_cb.
extern esp_now_recv_cb_t stub_esp_now_recv_cb;
extern esp_now_send_cb_t stub_esp_now_send_cb;
inline esp_err_t esp_now_init() { return ESP_OK; }
inline esp_err_t esp_now_deinit() { return ESP_OK; }
inline esp_err_t esp_now_set_pmk(const uint8_t*) { return ESP_OK; }
inline esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t cb) { stub_esp_now_recv_cb = cb; return ESP_OK; }
inline esp_err_t esp_now_register_send_cb(esp_now_send_cb_t cb) { stub_esp_now_send_cb = cb; return ESP_OK; }
inline esp_err_t esp_now_unregister_recv_cb() { stub_esp_now_recv_cb = nullptr; return ESP_OK; }
inline esp_err_t esp_now_unregister_send_cb() { stub_esp_now_send_cb = nullptr; return ESP_OK; }
inline esp_err_t esp_now_add_peer(const esp_now_peer_info_t*) { return ESP_OK; }
inline esp_err_t esp_now_del_peer(const uint8_t*) { return ESP_OK; }
inline bool esp_now_is_peer_exist(const uint8_t*) { return true; }
inline esp_err_t esp_now_send(const uint8_t*, const uint8_t*, size_t) { return ESP_OK; }
