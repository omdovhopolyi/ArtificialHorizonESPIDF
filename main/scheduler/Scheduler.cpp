#include "scheduler/Scheduler.hpp"
#include "common/Config.hpp"
#include "common/ErrorHandler.hpp"
#include "driver/gptimer.h"
#include "common/FileSystem.hpp"

namespace ah
{
    volatile bool Scheduler::sNeedUpdate = true;

    void Scheduler::Init()
    {
        FileSystem::Init();
        GatherComponents();
        InitTimer();
    }

    void Scheduler::Update()
    {
        UpdateEveryTickComponents();
        UpdateComponentsByIndex();
    }

    void Scheduler::OnReset()
    {
        _connection.HandleReset();
    }

    void Scheduler::GatherComponents()
    {
        _components[0] = &_telemetry;
        _components[1] = &_display;
        _components[2] = &_connection;

        for (const auto component : _components) {
            component->Init();
        }
    }

    void Scheduler::UpdateEveryTickComponents()
    {
        _telemetry.Update();
    }

    void Scheduler::UpdateComponentsByIndex()
    {
        if (sNeedUpdate) {
            sNeedUpdate = false;

            if (_index >= _components.size()) {
                ErrorHandler("[RoundRobinScheduler::Update] invalid index");
            }

            Component* component = _components[_index];
            component->HandleTelemetry(_telemetryData);

            _index++;
            _index %= _components.size();
        }
    }

    bool /*IRAM_ATTR*/ Scheduler::OnTimer(gptimer_handle_t timer, const gptimer_alarm_event_data_t* edata, void* user_ctx)
    {
        sNeedUpdate = true;
        return false;
    }

    void Scheduler::InitTimer()
    {
        gptimer_config_t timerConfig = {};
        timerConfig.clk_src = GPTIMER_CLK_SRC_DEFAULT;
        timerConfig.direction = GPTIMER_COUNT_UP;
        timerConfig.resolution_hz = Config::Timer_ResolutionHz;
        ESP_ERROR_CHECK(gptimer_new_timer(&timerConfig, &_timer));

        gptimer_alarm_config_t timerAlarm = {};
        timerAlarm.alarm_count = Config::Timer_AlarmPeriod;
        timerAlarm.reload_count = 0;
        timerAlarm.flags.auto_reload_on_alarm = true;
        ESP_ERROR_CHECK(gptimer_set_alarm_action(_timer, &timerAlarm));

        gptimer_event_callbacks_t callbacks = {};
        callbacks.on_alarm = Scheduler::OnTimer;
        ESP_ERROR_CHECK(gptimer_register_event_callbacks(_timer, &callbacks, nullptr));

        ESP_ERROR_CHECK(gptimer_enable(_timer));

        ESP_ERROR_CHECK(gptimer_start(_timer));
    }
}
