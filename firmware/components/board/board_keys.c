#include "board_keys.h"

#include "board_pins.h"
#include "driver/gpio.h"

/* BOOT and KEY3 read LOW while pressed, PWR (via BSS138) reads HIGH; measured on the board,
 * see docs/hardware.md. */
static const int k_gpio[BOARD_KEY_COUNT] = {BOARD_KEY_BOOT_GPIO, BOARD_KEY_PWR_GPIO,
                                            BOARD_KEY_3_GPIO};
static const int k_pressed_level[BOARD_KEY_COUNT] = {0, 1, 0};

esp_err_t board_keys_init(void)
{
    /* Internal pull-ups as during the key test; GPIO16 is actively driven low at rest. */
    const gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << BOARD_KEY_BOOT_GPIO) | (1ULL << BOARD_KEY_PWR_GPIO) |
                        (1ULL << BOARD_KEY_3_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&cfg);
}

bool board_key_pressed(board_key_t key)
{
    if (key >= BOARD_KEY_COUNT) {
        return false;
    }
    return gpio_get_level(k_gpio[key]) == k_pressed_level[key];
}

const char *board_key_name(board_key_t key)
{
    static const char *const names[BOARD_KEY_COUNT] = {"BOOT", "PWR", "KEY3"};
    return key < BOARD_KEY_COUNT ? names[key] : "?";
}
