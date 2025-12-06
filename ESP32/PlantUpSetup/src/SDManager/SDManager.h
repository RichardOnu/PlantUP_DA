#pragma once
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include "../Config.h"

class SDManager
{
public:
    bool begin();
    bool exists(const String &path);
    String readFile(const String &path);
    void writeFile(const String &path, const String &content);
    void appendFile(const String &path, const String &content);

private:
    bool initialized = false;
};
