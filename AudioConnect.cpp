#include "AudioConnect.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <AL/alc.h>

struct AudioConnect::Impl {
	ALCdevice*  device  = nullptr;
	ALCcontext* context = nullptr;

	Impl();
   ~Impl();

	void legitcheck_(int function = 0); // проверки после шагов конструктора
};

void AudioConnect::Impl::legitcheck_(int function) {

	if (device == nullptr && function == 1) {
		std::cout << "Ошибка 1 (" << std::endl;
		throw std::runtime_error("Error: there is no device connected");
	}

	if (context == nullptr && function == 2) {
		alcCloseDevice(device);
		std::cout << "Ошибка 2 (" << std::endl;
		throw std::runtime_error("Error: there is no context created");
	}

	if (alcGetCurrentContext() != context && function == 3) {
		alcDestroyContext(context);
		alcCloseDevice(device);
		std::cout << "Ошибка 3 (" << std::endl;
		throw std::runtime_error("Error: context is not current");
	}
}

AudioConnect::Impl::Impl() {

	device = alcOpenDevice(nullptr); // устройство по умолчанию
	legitcheck_(1);

	context = alcCreateContext(device, nullptr); // контекст на устройстве
	legitcheck_(2);

	alcMakeContextCurrent(context); // делаем контекст текущим
	legitcheck_(3);

	std::string devicename = alcGetString(device, ALC_DEVICE_SPECIFIER);

	std::cout << devicename << std::endl;
}

AudioConnect::Impl::~Impl() {
	if (alcGetCurrentContext() == context) {
		alcMakeContextCurrent(nullptr);
		alcDestroyContext(context);
		alcCloseDevice(device);
	} else {
		alcDestroyContext(context);
		alcCloseDevice(device);
	}
}

AudioConnect::AudioConnect() : pimpl_(std::make_unique<Impl>()) { }

AudioConnect::~AudioConnect() = default; 