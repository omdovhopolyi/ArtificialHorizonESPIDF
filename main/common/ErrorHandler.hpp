#ifndef ERRORHANDLER_H
#define ERRORHANDLER_H

#include "esp_err.h"

#define ErrorHandler(msg) \
ESP_LOGE("Error", #msg); \
while (true) {}

#endif
