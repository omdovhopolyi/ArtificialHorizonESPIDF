#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "common/Component.hpp"
#include "connection/Connection.hpp"
#include "telemetry/Telemetry.hpp"
#include "display/Display.hpp"
#include "common/TelemetryData.hpp"

#include "common/FileSystem.hpp"

#include "driver/gptimer.h"
#include <array>

namespace ah
{
    // RoundRobinScheduler
    class Scheduler
    {
    public:
        void Init();
        void Update();

        void OnReset();

    private:
        void GatherComponents();
        void InitTimer();

        void UpdateEveryTickComponents();
        void UpdateComponentsByIndex();

        static bool /*IRAM_ATTR*/ OnTimer(gptimer_handle_t timer, const gptimer_alarm_event_data_t* edata, void* user_ctx);

    private:
        Connection _connection;
        Telemetry _telemetry;
        Display _display;

        std::array<Component*, 3> _components;
        
        gptimer_handle_t _timer = nullptr;
        size_t _index = 0;

        TelemetryData _telemetryData;

        static volatile bool sNeedUpdate;
    };
}

#endif
