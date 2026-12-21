"""C++14 host checks with the existing q2 mock ALSA functions."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

from generate import Q2, pcm_source, player_source


ROOT = Path(__file__).resolve().parent
if len(sys.argv) > 1:
    raw = Path(sys.argv[1]).read_bytes()
    out = player_source(raw)
    assert out.endswith(raw.decode().split("static void serve()", 1)[1])
    assert "if(dry || sound || pts<start)return;" in out
    assert "sink.push(samples,as,apts,videoUs.load(),due(apts));" in out
    assert "timed.finish(!done);" in out
    assert "if(!dry && key && pts==start)" not in out
    try:
        player_source(raw+b" ")
    except ValueError:
        pass
    else:
        raise AssertionError("missing source guard")
    print("PASS R1 input guard, common timeline and unchanged local socket handler", flush=True)

stub = (Q2/"test_queue.cpp").read_text(encoding="utf8").split('#include "pcm_queue.hpp"')[0]
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work/"pcm_queue.hpp").write_text(pcm_source(), encoding="utf8")
    (work/"test.cpp").write_text(stub + '\nenum { SND_PCM_STATE_XRUN = 4 };\n' +
                                 (ROOT/"test.inc").read_text(encoding="utf8"), encoding="utf8")
    if os.name == "nt":
        exe = work/"test.exe"
        cmd = ["cl", "/nologo", "/EHsc", "/std:c++14", "/W4", "/WX", "/I"+str(ROOT), "test.cpp"]
    else:
        exe = work/"test"
        cmd = [os.environ.get("CXX", "c++"), "-std=c++14", "-Wall", "-Wextra", "-Werror",
               "-pthread", "-I"+str(ROOT), "test.cpp", "-o", str(exe)]
    subprocess.run(cmd, cwd=work, check=True, timeout=60)
    subprocess.run([str(exe)], cwd=work, check=True, timeout=12)
