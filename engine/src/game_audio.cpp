#include "game_audio.hpp"
#include <filesystem>
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <cstdlib>

static void report(const std::string& msg) {
 std::fprintf(stderr,"AUDIO: %s\n",msg.c_str());
 std::ofstream file("retro_fps_audio.log",std::ios::app);
 file<<"AUDIO: "<<msg<<"\n";
}
void GameAudio::load(const std::string& directory){
 shutdown(); clips.clear();
 const char* disabled=std::getenv("RETRO_FPS_DISABLE_AUDIO");
 if(disabled && std::string(disabled)=="1"){report("Audio disabled by RETRO_FPS_DISABLE_AUDIO=1");return;}
 if(!(SDL_WasInit(SDL_INIT_AUDIO)&SDL_INIT_AUDIO)){report("Audio subsystem unavailable; continuing without sound");return;}
 report("Initializing; working directory="+std::filesystem::current_path().string());
 report(std::string("SDL audio driver: ")+(SDL_GetCurrentAudioDriver()?SDL_GetCurrentAudioDriver():"(none)"));
 for(const char* name:{"fire","impact","pickup","enemy","music"}){
  const auto path=std::filesystem::path(directory)/(std::string(name)+".wav");
  SDL_AudioSpec spec{}; Uint8* data=nullptr; Uint32 length=0;
  if(!SDL_LoadWAV(path.string().c_str(),&spec,&data,&length)){
   report("Failed to load "+path.string()+": "+SDL_GetError());continue;
  }
  Clip clip;clip.spec=spec;clip.pcm.assign(data,data+length);SDL_free(data);
  report("Loaded "+path.string()+" ("+std::to_string(length)+" bytes; "+std::to_string(spec.freq)+"Hz, "+std::to_string(spec.channels)+"ch)");
  clips.emplace(name,std::move(clip));
 }
 if(clips.empty()){report("ERROR: No audio files loaded");return;}
 // Open the default endpoint in its NATIVE format, not the arbitrary format of a WAV.
 // SDL converts each source stream to the endpoint format automatically.
 device=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,nullptr);
 if(!device){report(std::string("ERROR: Default playback device failed: ")+SDL_GetError());return;}
 SDL_AudioSpec native{};int sampleFrames=0;
 if(!SDL_GetAudioDeviceFormat(device,&native,&sampleFrames)){
  report(std::string("ERROR: Device format query failed: ")+SDL_GetError());shutdown();return;
 }
 report("Opened native playback device: "+std::to_string(native.freq)+"Hz, "+std::to_string(native.channels)+"ch, format="+std::to_string((unsigned)native.format));
 const auto makeStream=[&](const Clip& clip)->SDL_AudioStream*{
  SDL_AudioStream* stream=SDL_CreateAudioStream(&clip.spec,&native);
  if(!stream){report(std::string("Stream creation failed: ")+SDL_GetError());return nullptr;}
  if(!SDL_BindAudioStream(device,stream)){
   report(std::string("Stream bind failed: ")+SDL_GetError());SDL_DestroyAudioStream(stream);return nullptr;
  }
  return stream;
 };
 const Clip* effects=nullptr;
 for(const char* key:{"fire","impact","pickup","enemy"}){
  auto it=clips.find(key);if(it!=clips.end()){effects=&it->second;break;}
 }
 if(effects){
  // Each clip may have its own format. Convert on enqueue into the shared native format.
  constexpr int kVoices=8;
  for(int i=0;i<kVoices;++i){
   SDL_AudioStream* stream=SDL_CreateAudioStream(&native,&native);
   if(!stream){report(std::string("Voice creation failed: ")+SDL_GetError());break;}
   if(!SDL_BindAudioStream(device,stream)){
    report(std::string("Voice bind failed: ")+SDL_GetError());SDL_DestroyAudioStream(stream);break;
   }
   voices.push_back({stream});
  }
 }
 if(auto it=clips.find("music");it!=clips.end())musicStream=makeStream(it->second);
 if(voices.empty()&&!musicStream){report("ERROR: No playback streams created");shutdown();return;}
 if(!SDL_ResumeAudioDevice(device)){
  report(std::string("ERROR: Resume playback failed: ")+SDL_GetError());shutdown();return;
 }
 available=true;
 report("Playback ready; voices="+std::to_string(voices.size())+", music="+(musicStream?"yes":"no"));
 // No automatic startup playback: leave Windows endpoint idle until requested.
 updateMusic();
}
void GameAudio::updateMusic(){
 if(!available || !device || !musicStream)return;
 auto it=clips.find("music");if(it==clips.end()||it->second.pcm.empty())return;
 if(SDL_GetAudioStreamQueued(musicStream)<(int)it->second.pcm.size()){
  if(!SDL_PutAudioStreamData(musicStream,it->second.pcm.data(),(int)it->second.pcm.size())){
   report(std::string("Music queue failed; audio disabled safely: ")+SDL_GetError());
   available=false; // No automatic WASAPI reopen/reinitialization loops.
  }
 }
}
void GameAudio::play(const std::string& name){
 if(!available || !device || voices.empty())return;
 auto it=clips.find(name);if(it==clips.end()||it->second.pcm.empty())return;
 size_t selected=nextVoice%voices.size();
 for(size_t i=0;i<voices.size();++i){
  const size_t candidate=(nextVoice+i)%voices.size();
  if(SDL_GetAudioStreamQueued(voices[candidate].stream)==0){selected=candidate;break;}
 }
 SDL_AudioStream* stream=voices[selected].stream;
 SDL_ClearAudioStream(stream);
 // Conversion stream handles different WAV source formats without reopening WASAPI.
 SDL_AudioSpec native{}; int frames=0;
 if(!SDL_GetAudioDeviceFormat(device,&native,&frames)){report(std::string("Device format unavailable: ")+SDL_GetError());return;}
 SDL_AudioStream* converter=SDL_CreateAudioStream(&it->second.spec,&native);
 if(!converter){report(std::string("Converter creation failed: ")+SDL_GetError());return;}
 bool ok=SDL_PutAudioStreamData(converter,it->second.pcm.data(),(int)it->second.pcm.size())&&SDL_FlushAudioStream(converter);
 if(ok){
  const int count=SDL_GetAudioStreamAvailable(converter);
  if(count>0){std::vector<Uint8> converted((size_t)count);
   int read=SDL_GetAudioStreamData(converter,converted.data(),count);
   if(read>0)ok=SDL_PutAudioStreamData(stream,converted.data(),read);
  }
 }
 if(!ok){report(std::string("Sound queue/conversion failed; audio disabled safely: ")+SDL_GetError());available=false;}
 SDL_DestroyAudioStream(converter);
 nextVoice=(selected+1)%voices.size();
}
void GameAudio::shutdown(){
 available=false;
 // Never pause the default Windows playback endpoint during shutdown.
 // Closing only our owned device/streams avoids touching other applications.
 if(musicStream){SDL_ClearAudioStream(musicStream);SDL_DestroyAudioStream(musicStream);musicStream=nullptr;}
 for(auto& voice:voices)if(voice.stream){SDL_ClearAudioStream(voice.stream);SDL_DestroyAudioStream(voice.stream);}
 voices.clear();
 if(device){SDL_CloseAudioDevice(device);device=0;}
 nextVoice=0;
 report("Audio streams and playback device closed");
}
GameAudio::~GameAudio(){shutdown();}
