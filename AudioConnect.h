#pragma once

#include <AL/alc.h>

class AudioConnect
{
private:
	ALCdevice* device_ = nullptr;
	ALCcontext* context_ = nullptr;

	void legitcheck_(int function = 0); // проверки после шагов конструктора

public:
	AudioConnect();
	~AudioConnect(); // закрываем в обратном порядке
};
