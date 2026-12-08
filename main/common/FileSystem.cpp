#include "common/FileSystem.hpp"
#include <esp_littlefs.h>
#include "esp_log.h"

namespace ah
{
    void FileSystem::Init()
    {
        esp_vfs_littlefs_conf_t conf = {};
        conf.base_path = "/littlefs";
        conf.partition_label = "littlefs";
        conf.format_if_mount_failed = false;

        ESP_ERROR_CHECK(esp_vfs_littlefs_register(&conf));

        size_t total = 0;
        size_t used = 0;

        ESP_ERROR_CHECK(esp_littlefs_info("littlefs", &total, &used));
        ESP_LOGI("LittleFS", "Total: %u, Used: %u", static_cast<unsigned>(total), static_cast<unsigned>(used));
    }
}
