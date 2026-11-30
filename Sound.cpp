#include "Sound.h"

#include <chrono>
#include <cmath>
#include <stdexcept>
#include <thread>

Sound::Sound(const std::string& fileName) {        // здесь происходит логика преобразований над звуком для работы с ним
    SF_INFO info {};                              // сведения о файле, поля обнулены
    std::vector<short> squanch = readFile(fileName, info); // Лежит звук
    ALenum curForm = chooseFormat(info.channels);
    createBuffer(squanch, curForm, info.samplerate);
    createSource();
    // Громкость
    alSourcef(TapeRec_, AL_GAIN, volumein);
}

Sound::~Sound() {
    alDeleteSources(1, &TapeRec_);
    alDeleteBuffers(1, &Buffer_);
}

std::vector<short> Sound::readFile(const std::string& fileName, SF_INFO& info) {
    SNDFILE* curfile = sf_open(fileName.c_str(), SFM_READ, &info);
    if (curfile == nullptr) {
        throw std::runtime_error("Error: file is not exist");
    }
    std::vector<short> squanch(info.frames * info.channels); // кадры умножить на каналы

    sf_count_t count = sf_readf_short(curfile, squanch.data(), info.frames); // сколько кадров прочитали
    sf_close(curfile);

    if (count < 1) {
        throw std::runtime_error("Error: cannot read file");
    }
    squanch.resize(count * info.channels); // оставляем только прочитанное
    return squanch;
}

ALenum Sound::chooseFormat(int channels) {
    switch (channels) { // проверка формата на моно или стерео
        case 1:
            return AL_FORMAT_MONO16;
        case 2:
            return AL_FORMAT_STEREO16;
        default:
            throw std::runtime_error("Error: too much ");
    }
}

void Sound::createBuffer(const std::vector<short>& samples, ALenum format, int samplerate) {
    alGenBuffers(1, &Buffer_);                                              // создаём буфер
    ALsizei ctByte = static_cast<ALsizei>(samples.size() * sizeof(short)); // размер в байтах
    alBufferData(Buffer_, format, samples.data(), ctByte, samplerate);    // кладём звук в буфер

    if (alGetError()) { // Проверяем, получилось ли положить звук AL_NO_ERROR = 0
        alDeleteBuffers(1, &Buffer_);
        throw std::runtime_error("Error: audio not in buffer");
    }
}

void Sound::createSource() {
    // Ага. Ухты, ничего себе
    alGenSources(1, &TapeRec_);
    alSourcei(TapeRec_, AL_BUFFER, Buffer_);

    if (alGetError()) { // Проверка создания источника и привязки к нему буфера
        alDeleteSources(1, &TapeRec_);
        alDeleteBuffers(1, &Buffer_);
        throw std::runtime_error("Error: something wrong");
    }
}

void Sound::setPosition() {
    alSource3f(TapeRec_, AL_POSITION, pos_.x, pos_.y, pos_.z);
}

void Sound::setSpeed() {
    alSource3f(TapeRec_, AL_VELOCITY, sped_.x, sped_.y, sped_.z);
}

float Sound::volume(float volume) { // проценты в громкость от 0 до 1
    volumein = volume;
    if (volumein > 100) {
        volumein = 1.0;  // max vol.
    } else if (volumein < 0) {
        volumein = 0;  // min vol.
    } else {
        volumein = volumein / 100;
    }
    alSourcef(TapeRec_, AL_GAIN, volumein);
    return volumein;
}

void Sound::play() {
    alSourcePlay(TapeRec_);
}

void Sound::stop() {
    alSourceStop(TapeRec_);
}

void Sound::lEar(const float otherspeed) {
    sped_.x = (-1) * otherspeed; 
    for (int i = 0; i < earSteps_; i++) { //Смещаем в левое ухо
        pos_.x -= otherspeed * oxPause_ / 1000.0f;              
        setPosition();
        setSpeed();
        std::this_thread::sleep_for(std::chrono::milliseconds(oxPause_));
    }
}

void Sound::rEar(const float otherspeed) {
    sped_.x = otherspeed; 
    for (int i = 0; i < earSteps_; i++) { // Смещаем в правое ухо
        pos_.x += otherspeed * oxPause_ / 1000.0f;               
        setPosition();
        setSpeed();
        std::this_thread::sleep_for(std::chrono::milliseconds(oxPause_));
    }
}

void Sound::nuller() {
    pos_  = Vec3{};
    sped_ = Vec3{};
    setPosition();
    setSpeed();
}

void Sound::playOX() {
    pos_.y = 0;
    pos_.z = lineZ_;
    for (int i = 0; i < oxPasses_; i++) {
        pos_.x = 0;        // Начинаем с нуля и идем в левое ухо
        lEar(oxSpeed_); rEar(oxSpeed_);   // Перешли в сторону (л) и вернули
        rEar(oxSpeed_); lEar(oxSpeed_);  // Перешли в сторону (р) и вернули        
    }
    nuller();
}

void Sound::aroundcircle() {
    float Radik = 0; // угол, радианы
    for (int i = 0; i < circleSteps_; i++) {
        Radik += angleStep_;
        pos_.x = radius_ * std::cos(Radik);
        pos_.z = radius_ * std::sin(Radik);
        setPosition();
        std::this_thread::sleep_for(std::chrono::milliseconds(circlePause_));
    }
    nuller();
}

void Sound::flyBy() {
    pos_.y = 0;
    pos_.z = lineZ_;                        // линия чуть впереди слушателя
    pos_.x = flyStartX_;                   // начинаем далеко слева
    for (int i = 0; i < flyParts_; i++) {
        rEar(oxSpeedDop_);               // летим вправо мимо слушателя с большой скоростью
    }
    nuller();                          // обратно в центр, скорость в ноль
}   
