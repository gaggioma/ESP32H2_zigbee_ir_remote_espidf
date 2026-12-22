/*
 * SPDX-FileCopyrightText: 2021-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once

#define ZIGBEE_CHANNEL 25 
#define ESP_ZIGBEE_PRIMARY_CHANNEL_MASK   (1U << ZIGBEE_CHANNEL)

//Log tag
#define LOG_TAG "IR_REMOTE"

//Tx Rx GPIO
#define TX_GPIO 5
#define RX_GPIO 10

//Samsung command
/*#define ON_SEQUENCE 0xE0E09966UL
#define OFF_SEQUENCE 0xE0E019E6UL
#define POWER_SEQUENCE 0xE0E040BFUL
#define CH_UP 0xE0E048B7UL
#define CH_DOWN 0xE0E008F7UL
#define VOL_UP 0xE0E0E01FUL
#define VOL_DOWN 0xE0E0D02FUL
#define VOL_MUTE 0xE0E0F00FUL
*/

//LED pin
#define LED_BLUE_PIN 13

//Used to convert gpio number to 2 ^ GPIO_NUMBER in hex
#define BUTTON_PIN_BITMASK(GPIO) (1ULL << GPIO)

#define ESP_ZIGBEE_STORAGE_PARTITION_NAME "nvs"

#define ESP_MANUFACTURER_NAME "\x0b""Marco Corp."
#define ESP_MODEL_IDENTIFIER  "\x0d""esp-ir-remote"
#define ESP_DEVICE_ID (0xff01)

//Remember to enable CONFIG_ZB_ZED=y in sdkconfig to use End Device
#define ESP_ZIGBEE_ZED_CONFIG()                         \
    {                                                   \
        .device_type = EZB_NWK_DEVICE_TYPE_END_DEVICE,  \
        .install_code_policy = false,                   \
        .zed_config = {                                 \
            .ed_timeout = EZB_NWK_ED_TIMEOUT_64MIN,     \
            .keep_alive = 4000,                         \
        },                                              \
    }

//Make sure CONFIG_ZB_ZCZR=y in sdkconfig
#define ESP_ZIGBEE_ZCZR_CONFIG()                          \
{                                                   \
    .device_type = EZB_NWK_DEVICE_TYPE_ROUTER, \
    .install_code_policy = false,                   \
    .zczr_config = {                                \
        .max_children = 10,                         \
    },                                              \
}

#if CONFIG_SOC_IEEE802154_SUPPORTED
#define ESP_ZIGBEE_PLATFORM_CONFIG()                                 \
    {                                                                \
        .storage_partition_name = ESP_ZIGBEE_STORAGE_PARTITION_NAME, \
        .radio_config = {                                            \
            .radio_mode = ESP_ZIGBEE_RADIO_MODE_NATIVE,              \
        },                                                           \
    }
#else
#warning "The example is not for IEEE 802.15.4-disabled SoC usage, please refer to esp_zigbee_gateway for RCP configuration"
#endif

#define ESP_ZIGBEE_DEFAULT_CONFIG()                      \
    {                                                    \
        .device_config = ESP_ZIGBEE_ZCZR_CONFIG(),        \
        .platform_config = ESP_ZIGBEE_PLATFORM_CONFIG(), \
    };
