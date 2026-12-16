#pragma once
typedef int gpio_num_t;
typedef enum { GPIO_MODE_INPUT = 1, GPIO_MODE_OUTPUT = 2 } gpio_mode_t;
inline int gpio_reset_pin(gpio_num_t) { return 0; }
inline int gpio_set_direction(gpio_num_t, gpio_mode_t) { return 0; }
inline int gpio_set_level(gpio_num_t, unsigned) { return 0; }
inline int gpio_pullup_en(gpio_num_t) { return 0; }
