#ifndef ERRORHANDLER_H
#define ERRORHANDLER_H

#include "esp_err.h"

#define ErrorHandler(msg) \
ESP_LOGE(TAG, #msg); \
while (true) {}

#endif
