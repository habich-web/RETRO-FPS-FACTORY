from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/main.cpp').read_text()
def test_distinct_swap_timing():
    assert 'drawEnd=SDL_GetPerformanceCounter()' in S
    assert 'swapEnd=SDL_GetPerformanceCounter()' in S
    assert 'lastSwapMs=double(swapEnd-drawEnd)' in S
def test_raw_dt_is_not_clamped_in_diagnostics():
    assert 'double rawDt=' in S
    assert 'perfElapsed+=rawDt' in S
    assert 'double dt=std::clamp(rawDt,0.,.05)' in S
def test_spikes_logged():
    assert 'retro_fps_spikes.csv' in S
    assert 'rawDt>=.033' in S
def test_opt_in():
    assert 'if(perfEnabled){spikeLog.open(' in S
