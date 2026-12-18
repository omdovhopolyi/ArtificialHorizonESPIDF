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
