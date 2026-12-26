#pragma once
#include <memory>

class AudioConnect
{
private:
	struct Impl;
	std::unique_ptr<Impl> pimpl_;
	
public:
	AudioConnect();
   ~AudioConnect(); // закрываем в обратном порядке
};
