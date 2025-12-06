#include "SDManager.h"

#define SD_MISO 13
#define SD_MOSI 11
#define SD_SCK 12
#define SD_CS 10

SPIClass spiSD(FSPI);

bool SDManager::begin()
{
    if (initialized)
        return true;
    spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    initialized = SD.begin(SD_CS, spiSD);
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
