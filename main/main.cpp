#include <cstdio>
#include <LovyanGFX.h>
#include <esp_littlefs.h>
#include "esp_timer.h"
#include "driver/uart.h"
#include "driver/i2c_master.h"
#include "driver/gptimer.h"
#include "esp_log.h"
#include "esp_err.h"

#include "common/Config.hpp"

#include "scheduler/Scheduler.hpp"

extern "C" void app_main(void)
{
    ah::Scheduler roundRobinScheduler;
    roundRobinScheduler.Init();
    roundRobinScheduler.OnReset();

    while (true) {
        roundRobinScheduler.Update();
    }
}
