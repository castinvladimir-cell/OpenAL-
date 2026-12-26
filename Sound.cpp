#include "Sound.h"

#include <AL/al.h>
#include <sndfile.h>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <thread>
#include <vector>

struct Sound::Impl {
    struct Vec3 {    // Координаты 
        float x = 0;
        float y = 0;
        float z = 0;
    };

    static constexpr float step_        = 0.25f;        // шаг по оси X
    static constexpr int   earSteps_    = 16;          // шагов от центра до уха
    static constexpr int   oxPasses_    = 2;          // проходов слева направо
    static constexpr int   oxPause_     = 50;        // пауза между шагами, мс
    static constexpr float oxSpeed_     = step_ / (static_cast<float>(oxPause_) / 1000.0f);   // скорость слева направо, ед/с
    static constexpr float flyMult_     = 3.0f;                                              // во сколько раз пролёт быстрее
    static constexpr float oxSpeedDop_  = oxSpeed_ * flyMult_;                              // скорость пролёта, ед/с
    static constexpr float flyStartX_   = -15.0f;                                          // откуда начинается пролёт по X
    static constexpr int   flyParts_    = 3;                                              // сколько раз подряд вызывается rEar
    static constexpr float lineZ_       = -2.0f;    // линия чуть впереди слушателя
    static constexpr float radius_      = 3.0f;    // радиус круга
    static constexpr float angleStep_   = 0.25f;  // шаг угла, радианы
    static constexpr int   circleSteps_ = 50;    // шагов по кругу
    static constexpr int   circlePause_ = 100;  // пауза между шагами, мс

    ALuint TapeRec_ = 0;  // источник (магнитофон)
    ALuint Buffer_  = 0; // буфер (кассета)
    float  volumein = 0.5;
    Vec3   pos_;        // позиция источника
    Vec3   sped_;      // Скорость источника для Доплера

    std::vector<short> readFile(const std::string& fileName, SF_INFO& info); // открыть wav, прочитать звук, закрыть
    ALenum chooseFormat(int channels); // моно или стерео
    void createBuffer(const std::vector<short>& samples, ALenum format, int samplerate);
    void createSource(); // создать источник и привязать к нему буфер
    void setPosition(); // передать pos_ источнику
    void setSpeed();

    void lEar(const float otherspeed);
    void rEar(const float otherspeed);
    void nuller();

    explicit Impl(const std::string& fileName); // загружает звук из файла fileName
    ~Impl();

    float volume(float volume); // проценты в громкость от 0 до 1
    void play();
    void stop();
    void playOX();
    void aroundcircle();
    void flyBy(); // пролёт (Доплер)
};

Sound::Impl::Impl(const std::string& fileName) {   // здесь происходит логика преобразований над звуком для работы с ним
    SF_INFO info {};                              // сведения о файле, поля обнулены
    std::vector<short> samples = readFile(fileName, info); // Лежит звук
    ALenum curForm = chooseFormat(info.channels);
    createBuffer(samples, curForm, info.samplerate);
    createSource();
    // Громкость
    alSourcef(TapeRec_, AL_GAIN, volumein);
}

Sound::Impl::~Impl() {
    alDeleteSources(1, &TapeRec_);
    alDeleteBuffers(1, &Buffer_);
}

std::vector<short> Sound::Impl::readFile(const std::string& fileName, SF_INFO& info) {
    SNDFILE* curfile = sf_open(fileName.c_str(), SFM_READ, &info);
    if (curfile == nullptr) {
        throw std::runtime_error("Error: file is not exist");
    }
    std::vector<short> samples(info.frames * info.channels); // кадры умножить на каналы

    sf_count_t count = sf_readf_short(curfile, samples.data(), info.frames); // сколько кадров прочитали
    sf_close(curfile);

    if (count < 1) {
        throw std::runtime_error("Error: cannot read file");
    }
    samples.resize(count * info.channels); // оставляем только прочитанное
    return samples;
}

ALenum Sound::Impl::chooseFormat(int channels) {
    switch (channels) { // проверка формата на моно или стерео
        case 1:
            return AL_FORMAT_MONO16;
        case 2:
            return AL_FORMAT_STEREO16;
        default:
            throw std::runtime_error("Error: too much ");
    }
}

void Sound::Impl::createBuffer(const std::vector<short>& samples, ALenum format, int samplerate) {
    alGenBuffers(1, &Buffer_);                                              // создаём буфер
    ALsizei ctByte = static_cast<ALsizei>(samples.size() * sizeof(short)); // размер в байтах
    alBufferData(Buffer_, format, samples.data(), ctByte, samplerate);    // кладём звук в буфер

    if (alGetError()) { // Проверяем, получилось ли положить звук AL_NO_ERROR = 0
        alDeleteBuffers(1, &Buffer_);
        throw std::runtime_error("Error: audio not in buffer");
    }
}

void Sound::Impl::createSource() {
    alGenSources(1, &TapeRec_);
    alSourcei(TapeRec_, AL_BUFFER, Buffer_);

    if (alGetError()) { // Проверка создания источника и привязки к нему буфера
        alDeleteSources(1, &TapeRec_);
        alDeleteBuffers(1, &Buffer_);
        throw std::runtime_error("Error: something wrong");
    }
}

void Sound::Impl::setPosition() {
    alSource3f(TapeRec_, AL_POSITION, pos_.x, pos_.y, pos_.z);
}

void Sound::Impl::setSpeed() {
    alSource3f(TapeRec_, AL_VELOCITY, sped_.x, sped_.y, sped_.z);
}

float Sound::Impl::volume(float volume) { // проценты в громкость от 0 до 1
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

void Sound::Impl::play() {
    alSourcePlay(TapeRec_);
}

void Sound::Impl::stop() {
    alSourceStop(TapeRec_);
}

void Sound::Impl::lEar(const float otherspeed) {
    sped_.x = (-1) * otherspeed; 
    for (int i = 0; i < earSteps_; i++) { //Смещаем в левое ухо
        pos_.x -= otherspeed * oxPause_ / 1000.0f;              
        setPosition();
        setSpeed();
        std::this_thread::sleep_for(std::chrono::milliseconds(oxPause_));
    }
}

void Sound::Impl::rEar(const float otherspeed) {
    sped_.x = otherspeed; 
    for (int i = 0; i < earSteps_; i++) { // Смещаем в правое ухо
        pos_.x += otherspeed * oxPause_ / 1000.0f;               
        setPosition();
        setSpeed();
        std::this_thread::sleep_for(std::chrono::milliseconds(oxPause_));
    }
}

void Sound::Impl::nuller() {
    pos_  = Vec3{};
    sped_ = Vec3{};
    setPosition();
    setSpeed();
}

void Sound::Impl::playOX() {
    pos_.y = 0;
    pos_.z = lineZ_;
    for (int i = 0; i < oxPasses_; i++) {
        pos_.x = 0;        // Начинаем с нуля и идем в левое ухо
        lEar(oxSpeed_); rEar(oxSpeed_);   // Перешли в сторону (л) и вернули
        rEar(oxSpeed_); lEar(oxSpeed_);  // Перешли в сторону (р) и вернули        
    }
    nuller();
}

void Sound::Impl::aroundcircle() {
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

void Sound::Impl::flyBy() {
    pos_.y = 0;
    pos_.z = lineZ_;                        // линия чуть впереди слушателя
    pos_.x = flyStartX_;                   // начинаем далеко слева
    for (int i = 0; i < flyParts_; i++) {
        rEar(oxSpeedDop_);               // летим вправо мимо слушателя с большой скоростью
    }
    nuller();                          // обратно в центр, скорость в ноль
}

Sound::Sound(const std::string& fileName) : pimpl_(std::make_unique<Impl>(fileName)) { } // Impl загружает файл и создаёт буфер с источником
Sound::~Sound() = default; // удаляет Impl, а его деструктор удаляет источник и буфер

float Sound::volume(float volume)  { return pimpl_->volume(volume); }
void  Sound::play()                { pimpl_->play();                }
void  Sound::stop()                { pimpl_->stop();                }
void  Sound::playOX()              { pimpl_->playOX();              }
void  Sound::aroundcircle()        { pimpl_->aroundcircle();        }
void  Sound::flyBy()               { pimpl_->flyBy();               }
