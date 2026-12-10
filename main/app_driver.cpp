/*
 * Hardware side of the template: one on/off LED and the BOOT button.
 *
 * esp-matter's device_hal led_driver is deliberately not used. Its esp32c6 config drives a
 * WS2812 on GPIO8 (the DevKit's RGB LED), which the XIAO does not have. A plain GPIO is all
 * the built-in LED needs. Replace this file with your own driver when you build a real device.
 */

#include <esp_log.h>
#include <driver/gpio.h>

#include <esp_matter.h>
#include <app_priv.h>

#include <device.h>
#include <button_gpio.h>

using namespace chip::app::Clusters;
using namespace esp_matter;

static const char *TAG = "app_driver";
extern uint16_t light_endpoint_id;

static void led_write(bool on)
{
#if CONFIG_TEMPLATE_LED_ACTIVE_LOW
    gpio_set_level((gpio_num_t)LED_GPIO, on ? 0 : 1);
#else
    gpio_set_level((gpio_num_t)LED_GPIO, on ? 1 : 0);
#endif
}

static esp_err_t app_driver_light_set_power(esp_matter_attr_val_t *val)
{
    ESP_LOGI(TAG, "Light %s", val->val.b ? "ON" : "OFF");
    led_write(val->val.b);
    return ESP_OK;
}

static void app_driver_button_toggle_cb(void *arg, void *data)
{
    attribute_t *attr = attribute::get(light_endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id);
    esp_matter_attr_val_t val = esp_matter_invalid(NULL);
    attribute::get_val(attr, &val);
    val.val.b = !val.val.b;
    ESP_LOGI(TAG, "Button: toggling light %s", val.val.b ? "ON" : "OFF");
    /* Goes through the normal attribute path, so controllers see the change and the
     * PRE_UPDATE callback drives the LED. */
    attribute::update(light_endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id, &val);
}

esp_err_t app_driver_attribute_update(app_driver_handle_t driver_handle, uint16_t endpoint_id, uint32_t cluster_id,
                                      uint32_t attribute_id, esp_matter_attr_val_t *val)
{
    if (endpoint_id == light_endpoint_id && cluster_id == OnOff::Id &&
        attribute_id == OnOff::Attributes::OnOff::Id) {
        return app_driver_light_set_power(val);
    }
    return ESP_OK;
}

esp_err_t app_driver_light_set_defaults(uint16_t endpoint_id)
{
    attribute_t *attr = attribute::get(endpoint_id, OnOff::Id, OnOff::Attributes::OnOff::Id);
    if (!attr) {
        return ESP_ERR_NOT_FOUND;
    }
    esp_matter_attr_val_t val = esp_matter_invalid(NULL);
    attribute::get_val(attr, &val);
    return app_driver_light_set_power(&val);
}

app_driver_handle_t app_driver_light_init()
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure LED GPIO%d: %s", LED_GPIO, esp_err_to_name(err));
        return NULL;
    }
    led_write(false);
    /* A bool Kconfig option set to n is not defined at all, so it can only be tested with
     * #if / #ifdef, never used as a C expression. */
#if CONFIG_TEMPLATE_LED_ACTIVE_LOW
    ESP_LOGI(TAG, "LED on GPIO%d (active low)", LED_GPIO);
#else
    ESP_LOGI(TAG, "LED on GPIO%d (active high)", LED_GPIO);
#endif
    /* There is no driver object; any non-NULL value works as the endpoint's priv_data. */
    return (app_driver_handle_t)1;
}

app_driver_handle_t app_driver_button_init()
{
    button_handle_t handle = NULL;
    const button_config_t btn_cfg = {0};
    button_gpio_config_t btn_gpio_cfg = button_driver_get_config();
    btn_gpio_cfg.gpio_num = BUTTON_GPIO;

    if (iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &handle) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create button device");
        return NULL;
    }
    /* SINGLE_CLICK rather than PRESS_DOWN, so the long press that app_reset uses for
     * factory reset does not also toggle the light. */
    iot_button_register_cb(handle, BUTTON_SINGLE_CLICK, NULL, app_driver_button_toggle_cb, NULL);
    return (app_driver_handle_t)handle;
}
