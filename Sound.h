# pragma once

#include <AL/al.h>
#include <sndfile.h>
#include <string>
#include <vector>

struct Vec3 {    // Координаты 
    float x = 0;
    float y = 0;
    float z = 0;
};

class Sound {
private:
    static constexpr float step_      = 0.25f;        // шаг по оси X
    static constexpr int earSteps_    = 16;          // шагов от центра до уха
    static constexpr int oxPasses_    = 2;          // проходов слева направо
    static constexpr int oxPause_     = 50;        // пауза между шагами, мс
    static constexpr float oxSpeed_   = step_ / (static_cast<float>(oxPause_) / 1000.0f); // скорость слева направо, ед/с
    static constexpr float flyMult_   = 3.0f;                                            // во сколько раз пролёт быстрее
    static constexpr float oxSpeedDop_= oxSpeed_ * flyMult_;                             // скорость пролёта, ед/с
    static constexpr float flyStartX_ = -15.0f;                                          // откуда начинается пролёт по X
    static constexpr int flyParts_    = 3;                                               // сколько раз подряд вызывается rEar
    static constexpr float lineZ_     = -2.0f;    // линия чуть впереди слушателя
    static constexpr float radius_    = 3.0f;    // радиус круга
    static constexpr float angleStep_ = 0.25f;  // шаг угла, радианы
    static constexpr int circleSteps_ = 50;    // шагов по кругу
    static constexpr int circlePause_ = 100;  // пауза между шагами, мс

    ALuint TapeRec_ = 0; // источник (магнитофон)
    ALuint Buffer_  = 0; // буфер (кассета)
    float volumein  = 0.5;
    Vec3 pos_;        // позиция источника
    Vec3 sped_;      // Скорость источника для Доплера

    std::vector<short> readFile(const std::string& fileName, SF_INFO& info); // открыть wav, прочитать звук, закрыть
    ALenum chooseFormat(int channels); // моно или стерео
    void createBuffer(const std::vector<short>& samples, ALenum format, int samplerate);
    void createSource(); // создать источник и привязать к нему буфер
    void setPosition(); // передать pos_ источнику
    void setSpeed();

    void lEar(const float otherspeed);
    void rEar(const float otherspeed);
    void nuller();

public:
    explicit Sound(const std::string& fileName); // загружает звук из файла fileName
    ~Sound();

    float volume(float volume); // проценты в громкость от 0 до 1
    void play();
    void stop();
    void playOX();
    void aroundcircle();
    void flyBy(); // пролёт (Доплер)
};
