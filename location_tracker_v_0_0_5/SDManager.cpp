#include "SDManager.h"

#include <FS.h>
#include <SD_MMC.h>

SDManager sdManager;

bool SDManager::begin()
{
    Serial.println("========== SD Manager ==========");

    SD_MMC.setPins(5, 4, 6);

    if (!SD_MMC.begin("/sdcard", true))
    {
        Serial.println("[FAIL] SD Mount Failed");
        return false;
    }

    if (SD_MMC.cardType() == CARD_NONE)
    {
        Serial.println("[FAIL] No SD Card");
        return false;
    }

    Serial.println("[OK] SD Mounted");

    info();

    createFolders();

    Serial.println("===============================");

    return true;
}

void SDManager::info()
{
    uint64_t total = SD_MMC.totalBytes() / (1024 * 1024);
    uint64_t used = SD_MMC.usedBytes() / (1024 * 1024);

    Serial.print("Total : ");
    Serial.print(total);
    Serial.println(" MB");

    Serial.print("Used  : ");
    Serial.print(used);
    Serial.println(" MB");

    Serial.print("Free  : ");
    Serial.print(total - used);
    Serial.println(" MB");
}

void SDManager::createFolders()
{
    const char *folders[] =
    {
        "/config",
        "/logs",
        "/logs/gps",
        "/logs/events",
        "/logs/debug",
        "/trips",
        "/update",
        "/www"
    };

    for (int i = 0; i < 8; i++)
    {
        if (!SD_MMC.exists(folders[i]))
        {
            SD_MMC.mkdir(folders[i]);
            Serial.print("[CREATE] ");
            Serial.println(folders[i]);
        }
        else
        {
            Serial.print("[EXISTS] ");
            Serial.println(folders[i]);
        }
    }
}