idf_component_register(SRCS "main.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES 
                    LovyanGFX 
                    esp_littlefs 
                    filters 
                    esp_driver_uart
                    esp_driver_gptimer
                )
