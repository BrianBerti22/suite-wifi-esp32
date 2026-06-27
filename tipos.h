#pragma once

typedef struct {
  uint8_t bssid[6];
  char    ssid[33];
  int8_t  rssi;
  uint8_t channel;
  bool    m1Seen;
  bool    pmkidPresent;
  bool    used;
} ap_t;

typedef struct {
  uint8_t mac[6];
  uint8_t bssid[6];
  bool    associated;
  int8_t  rssi;
  uint8_t channel;
  bool    randomized;
  bool    used;
} station_t;

typedef struct {
  uint8_t pmkid[16];
  uint8_t apMac[6];
  uint8_t staMac[6];
  char    essid[33];
  bool    used;
} pmkid_rec_t;