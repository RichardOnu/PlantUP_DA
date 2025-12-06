#include "SDManager.h"

SPIClass spiSD(FSPI);

bool SDManager::begin()
{
    if (initialized)
        return true;
    spiSD.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
    initialized = SD.begin(SD_CS_PIN, spiSD);
    return initialized;
}

bool SDManager::exists(const String &path)
{
    if (!begin())
        return false;
    return SD.exists(path);
}

String SDManager::readFile(const String &path)
{
    if (!begin())
        return "";
    File file = SD.open(path);
    if (!file)
        return "";
    String data = file.readString();
    file.close();
    return data;
}

void SDManager::writeFile(const String &path, const String &content)
{
    if (!begin())
        return;
    File file = SD.open(path, FILE_WRITE);
    if (!file)
        return;
    file.print(content);
    file.close();
}

void SDManager::appendFile(const String &path, const String &content)
{
    if (!begin())
        return;
    File file = SD.open(path, FILE_APPEND);
    if (!file)
        return;
    file.print(content);
    file.close();
}
