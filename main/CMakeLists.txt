idf_component_register(
    SRCS 
        "main.cpp"
        "connection/Connection.cpp"
        "display/Display.cpp"
        "display/LGFXDevice.cpp"
        "telemetry/Telemetry.cpp"
        "scheduler/Scheduler.cpp"
        "common/FileSystem.cpp"

    INCLUDE_DIRS 
        "."
        "common"
        "connection"
        "display"
        "scheduler"
        "telemetry"
                        
    REQUIRES 
        LovyanGFX 
        esp_littlefs 
        filters 
        esp_driver_uart
        esp_driver_gptimer
)
