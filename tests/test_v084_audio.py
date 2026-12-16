import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]

class AudioRepairContract(unittest.TestCase):
    def test_native_device_format_and_shared_endpoint(self):
        source = (ROOT / 'engine/src/game_audio.cpp').read_text()
        self.assertIn('SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,nullptr)', source)
        self.assertIn('SDL_GetAudioDeviceFormat(device,&native,&sampleFrames)', source)
        self.assertIn('SDL_BindAudioStream(device,stream)', source)
        self.assertNotIn('SDL_OpenAudioDeviceStream', source)

    def test_conversion_and_cleanup(self):
        source = (ROOT / 'engine/src/game_audio.cpp').read_text()
        self.assertIn('SDL_CreateAudioStream(&it->second.spec,&native)', source)
        self.assertIn('SDL_CloseAudioDevice(device)', source)
        self.assertIn('SDL_ResumeAudioDevice(device)', source)

if __name__ == '__main__': unittest.main()
