# pragma once

#include <memory>
#include <string>

class Sound {
private:
    struct Impl;                  // вся реализация и ресурсы OpenAL лежат в Sound.cpp
    std::unique_ptr<Impl> pimpl_;

public:
    explicit Sound(const std::string& fileName); // загружает звук из файла fileName
    ~Sound();

    float volume(float volume); // проценты в громкость от 0 до 1
    void  play();
    void  stop();
    void  playOX();
    void  aroundcircle();
    void  flyBy(); // пролёт (Доплер)
};
