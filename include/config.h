#pragma once
#include <Arduino.h>

#define SCREEN_W 480
#define SCREEN_H 480

/* Display */
#define GFX_BL 38

/* Touch GT911 */
#define TOUCH_SDA 19
#define TOUCH_SCL 45
#define TOUCH_INT -1
#define TOUCH_RST -1

/* WiFi AP for setup */
#define AP_PREFIX "MiPanel-"
#define AP_PASS   "12345678"

/* Storage */
#define CONFIG_FILE "/config.json"
#define IMG_DIR     "/images"
#define MAX_COINS   5
#define MAX_IMAGES  96

/* Defaults */
#define DEF_CITY        "Madrid"
#define DEF_LAT         40.4165f
#define DEF_LON         -3.70256f
#define DEF_COINS       "bitcoin,ethereum,solana"
#define DEF_CURRENCY    "eur"
#define DEF_WEATHER_MIN 10
#define DEF_CRYPTO_SEC  120
#define DEF_SLIDE_SEC   10
#define DEF_SCREEN_SEC  30
#define DEF_UTC_OFFSET  3600
#define DEF_TZ          "Europe/Madrid"
