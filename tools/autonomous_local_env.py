"""Project-scoped working directories for the autonomous development subprocess tree.

Not an OS security boundary: unrestricted programs can ignore these variables.
"""
import os
from pathlib import Path


def configure(root: Path):
    base = root / 'tools' / 'cache' / 'autonomous'
    folders = {
        'TEMP': base / 'tmp', 'TMP': base / 'tmp', 'TMPDIR': base / 'tmp',
        'XDG_CACHE_HOME': base / 'cache', 'XDG_CONFIG_HOME': base / 'config',
        'XDG_DATA_HOME': base / 'data', 'npm_config_cache': base / 'npm',
        'PIP_CACHE_DIR': base / 'pip', 'PYTHONPYCACHEPREFIX': base / 'pycache',
        'CARGO_HOME': base / 'cargo', 'RUSTUP_HOME': base / 'rustup',
        'NUGET_PACKAGES': base / 'nuget', 'GRADLE_USER_HOME': base / 'gradle',
        'UV_CACHE_DIR': base / 'uv', 'HF_HOME': base / 'huggingface',
    }
    for key, folder in folders.items():
        folder.mkdir(parents=True, exist_ok=True)
        os.environ[key] = str(folder)
    return base
