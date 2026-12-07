/**
 * BLIP — a minimal, acknowledged ESP-NOW link layer.
 *
 * Framing, CRC, ACK/retry, dedupe and peer pairing on top of esp_now.
 * See docs/protocol.md for the wire format.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BLIP_VERSION       1
#define BLIP_HEADER_LEN    16
#define BLIP_MAX_PAYLOAD   200
#define BLIP_NODE_ID_LEN   6

typedef enum {
    BLIP_MSG_PAIR_REQ = 1,
    BLIP_MSG_PAIR_ACK = 2,
    BLIP_MSG_EVENT    = 3,
    BLIP_MSG_ACK      = 4,
    BLIP_MSG_BEACON   = 5,
} blip_msg_t;

#define BLIP_FLAG_ACK_REQ (1u << 0)
#define BLIP_FLAG_RETRY   (1u << 1)

typedef struct {
    uint8_t        src[6];
    uint8_t        type;
    bool           retry;
    int8_t         rssi;
    uint32_t       seq;
    uint32_t       uptime_ms;
    uint8_t        len;
    const uint8_t *payload;
} blip_rx_t;

typedef void (*blip_rx_cb_t)(const blip_rx_t *rx, void *ctx);

/** Bring up Wi-Fi (station, no connect), ESP-NOW and the reply worker. */
esp_err_t blip_init(const char *node_name);

/** Both ends must use the same channel (default CONFIG_BLIP_CHANNEL). */
esp_err_t blip_set_channel(uint8_t channel);

/** Send a frame. want_ack: retry until an ACK for this seq arrives. */
esp_err_t blip_send(const uint8_t mac[6], uint8_t type, const void *payload,
                    uint8_t len, bool want_ack);

/** Same, to the peer stored in NVS. */
esp_err_t blip_send_peer(uint8_t type, const void *payload, uint8_t len, bool want_ack);

/**
 * Pair with the first board that answers, or return immediately if a peer is
 * already stored. Both ends may call this simultaneously; it is symmetric.
 * On success the peer MAC is copied to out_mac and persisted in NVS.
 */
esp_err_t blip_pair(uint32_t window_ms, uint8_t out_mac[6]);

esp_err_t blip_peer_load(uint8_t mac[6]);
esp_err_t blip_peer_save(const uint8_t mac[6]);
esp_err_t blip_peer_clear(void);
bool      blip_peer_present(void);

void     blip_set_rx_cb(blip_rx_cb_t cb, void *ctx);
int8_t   blip_last_rssi(void);
uint32_t blip_tx_count(void);
uint32_t blip_rx_count(void);
void     blip_self_mac(uint8_t mac[6]);

#ifdef __cplusplus
}
#endif
