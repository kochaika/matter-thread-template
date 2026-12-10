#pragma once

#include <esp_err.h>
#include <esp_matter.h>

#if CHIP_DEVICE_CONFIG_ENABLE_THREAD
#include "esp_openthread_types.h"
#endif

/* ---- XIAO ESP32-C6 pins ------------------------------------------------------------------ */

/** Built-in BOOT button, active low. Short press toggles the light, hold >= 5 s factory-resets. */
#define BUTTON_GPIO 9

/** FM8625H RF switch. Reserved on the XIAO: never repurpose these two pins. */
#define RF_SWITCH_ENABLE_GPIO  3   /* drive LOW to enable the switch */
#define RF_ANTENNA_SELECT_GPIO 14  /* 0 = onboard ceramic, 1 = external U.FL */

/** The light itself: CONFIG_TEMPLATE_LED_GPIO, default 15 (built-in user LED). */
#define LED_GPIO CONFIG_TEMPLATE_LED_GPIO

/** Power state used when the attribute has never been stored. */
#define DEFAULT_POWER false

typedef void *app_driver_handle_t;

/** Configure the LED GPIO. Returns a non-NULL handle on success. */
app_driver_handle_t app_driver_light_init();

/** Create the BOOT button (single click toggles the light). Returns the iot_button handle. */
app_driver_handle_t app_driver_button_init();

/** Apply a Matter attribute change to the hardware. Called from the PRE_UPDATE callback. */
esp_err_t app_driver_attribute_update(app_driver_handle_t driver_handle, uint16_t endpoint_id, uint32_t cluster_id,
                                      uint32_t attribute_id, esp_matter_attr_val_t *val);

/** Push the stored attribute values to the hardware once Matter has started. */
esp_err_t app_driver_light_set_defaults(uint16_t endpoint_id);

#if CHIP_DEVICE_CONFIG_ENABLE_THREAD
#define ESP_OPENTHREAD_DEFAULT_RADIO_CONFIG()                                           \
    {                                                                                   \
        .radio_mode = RADIO_MODE_NATIVE,                                                \
    }

#define ESP_OPENTHREAD_DEFAULT_HOST_CONFIG()                                            \
    {                                                                                   \
        .host_connection_mode = HOST_CONNECTION_MODE_NONE,                              \
    }

#define ESP_OPENTHREAD_DEFAULT_PORT_CONFIG()                                            \
    {                                                                                   \
        .storage_partition_name = "nvs", .netif_queue_size = 10, .task_queue_size = 10, \
    }
#endif
