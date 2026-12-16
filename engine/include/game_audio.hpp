#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>
#include <vector>
// Independent playback voices allow simultaneous sounds rather than serial queueing.
class GameAudio {
 struct Clip { SDL_AudioSpec spec{}; std::vector<Uint8> pcm; };
 struct Voice { SDL_AudioStream* stream=nullptr; };
 std::unordered_map<std::string,Clip> clips;
 std::vector<Voice> voices;
 size_t nextVoice=0;
 SDL_AudioStream* musicStream=nullptr;
 SDL_AudioDeviceID device=0;
 bool available=false;
public:
 void load(const std::string& directory);
 void play(const std::string& name);
 void updateMusic();
 void shutdown();
 bool ready() const { return available; }
 ~GameAudio();
 GameAudio(const GameAudio&)=delete;
 GameAudio& operator=(const GameAudio&)=delete;
 GameAudio()=default;
};
