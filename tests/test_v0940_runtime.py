from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
S=(ROOT/'engine/src/main.cpp').read_text()

def test_title_rate_limited():
    assert 'now-titleLast>=SDL_GetPerformanceFrequency()/4' in S
    assert S.count('SDL_SetWindowTitle(')==1

def test_perf_opt_in():
    assert 'RETRO_FPS_PERF_LOG' in S
    assert 'if(perfEnabled)' in S
    assert 'retro_fps_performance.csv' in S

def test_runtime_safeguards_preserved():
    for token in ['double dt=std::clamp(rawDt,0.,.05)', 'SDL_GetWindowRelativeMouseMode', 'audio.updateMusic()', 'renderScene(world,player,combat', 'SDL_GL_SwapWindow(win)']:
        assert token in S

def test_no_hotfix_launcher_inherited():
    assert not (ROOT/'NEW_GAME_AND_LAUNCH.bat').exists()
