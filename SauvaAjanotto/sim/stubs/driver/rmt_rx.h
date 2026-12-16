#pragma once
// RMT-vastaanoton korvike: simIrFrame() syottaa kehyksen kuten IR-vastaanotin
#include "../sim.h"
typedef int esp_err_t;
#define ESP_OK 0
typedef int gpio_num_t;
enum { RMT_CLK_SRC_DEFAULT = 0 };
struct rmt_symbol_word_t { uint16_t duration0 : 15; uint16_t level0 : 1; uint16_t duration1 : 15; uint16_t level1 : 1; };
struct rmt_rx_done_event_data_t { rmt_symbol_word_t* received_symbols; size_t num_symbols; };
struct RmtChanSim;
typedef RmtChanSim* rmt_channel_handle_t;
typedef bool (*rmt_rx_done_callback_t)(rmt_channel_handle_t, const rmt_rx_done_event_data_t*, void*);
struct rmt_rx_event_callbacks_t { rmt_rx_done_callback_t on_recv_done; };
struct rmt_rx_channel_config_t { gpio_num_t gpio_num; int clk_src; uint32_t resolution_hz; size_t mem_block_symbols; };
struct rmt_receive_config_t { uint32_t signal_range_min_ns; uint32_t signal_range_max_ns; };
struct RmtChanSim { rmt_rx_done_callback_t cb = nullptr; rmt_symbol_word_t* buf = nullptr; size_t cap = 0; bool armed = false; bool enabled = false; };
inline RmtChanSim simRmt;
inline esp_err_t rmt_new_rx_channel(const rmt_rx_channel_config_t*, rmt_channel_handle_t* h) { *h = &simRmt; return ESP_OK; }
inline esp_err_t rmt_rx_register_event_callbacks(rmt_channel_handle_t h, const rmt_rx_event_callbacks_t* c, void*) { h->cb = c->on_recv_done; return ESP_OK; }
inline esp_err_t rmt_enable(rmt_channel_handle_t h) { h->enabled = true; return ESP_OK; }
inline esp_err_t rmt_receive(rmt_channel_handle_t h, void* buf, size_t bytes, const rmt_receive_config_t*) {
  h->buf = (rmt_symbol_word_t*)buf; h->cap = bytes / sizeof(rmt_symbol_word_t); h->armed = true; return ESP_OK;
}
// Kehys: pulssiparit (merkki, tauko) us. Kehys "paattyy" 8 ms viimeisen merkin jalkeen.
// Kutsuja siirtaa simUs kehyksen alkuun; funktio siirtaa ajan kehyksen loppuun + 8 ms.
inline bool simIrFrame(const std::vector<std::pair<uint16_t, uint16_t>>& pulses) {
  uint64_t d = 0; for (auto& p : pulses) d += p.first + p.second;
  simUs += d + 8000;
  if (!simRmt.armed || !simRmt.cb) return false;
  size_t n = std::min(pulses.size(), simRmt.cap);
  for (size_t i = 0; i < n; i++) {
    simRmt.buf[i].duration0 = pulses[i].first; simRmt.buf[i].level0 = 1;
    simRmt.buf[i].duration1 = pulses[i].second; simRmt.buf[i].level1 = 0;
  }
  simRmt.armed = false;
  rmt_rx_done_event_data_t ed{simRmt.buf, n};
  simRmt.cb(&simRmt, &ed, nullptr);
  return true;
}
