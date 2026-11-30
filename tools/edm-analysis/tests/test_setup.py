import pytest

from edm_analysis import audio, cli


@pytest.mark.parametrize("ffmpeg,code,loaded", [
    ("/opt/homebrew/bin/ffmpeg", 0, True),
    (None, 1, False),
])
def test_setup_checks_ffmpeg_and_caches_models(monkeypatch, capsys, ffmpeg, code, loaded):
    calls = []
    monkeypatch.setattr(cli.shutil, "which", lambda name: ffmpeg if name == "ffmpeg" else None)
    monkeypatch.setattr(audio, "load_models", lambda: calls.append("models"))

    assert cli.main(["setup"]) == code
    assert calls == (["models"] if loaded else [])
    if not loaded:
        assert "ffmpeg" in capsys.readouterr().err
