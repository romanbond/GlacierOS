"""Test Quick Look with generated local samples. No user files or network."""
import os
from pathlib import Path
import subprocess
import tempfile
import wave
import zipfile


def pdf():
    objects = [
        b"<< /Type /Catalog /Pages 2 0 R >>",
        b"<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 200 200] /Resources << >> >>",
    ]
    buf = b"%PDF-1.4\n"
    offsets = []
    for n, obj in enumerate(objects, 1):
        offsets.append(len(buf))
        buf += f"{n} 0 obj\n".encode() + obj + b"\nendobj\n"
    start = len(buf)
    buf += b"xref\n0 4\n0000000000 65535 f \n"
    for offset in offsets:
        buf += f"{offset:010} 00000 n \n".encode()
    return buf + f"trailer\n<< /Size 4 /Root 1 0 R >>\nstartxref\n{start}\n%%EOF\n".encode()


with tempfile.TemporaryDirectory() as root:
    folder = Path(root)
    (folder / "sample.pdf").write_bytes(pdf())
    (folder / "sample.txt").write_text("Glacier preview")
    (folder / "sample.ppm").write_bytes(b"P6\n2 2\n255\n" + b"\x00\x71\xcb" * 4)
    (folder / "sample.bin").write_bytes(bytes(range(256)))
    with zipfile.ZipFile(folder / "sample.docx", "w") as z:
        z.writestr("word/document.xml", "<document><p>Read only</p></document>")
    with wave.open(str(folder / "sample.wav"), "wb") as sound:
        sound.setparams((1, 2, 8000, 0, "NONE", "NONE"))
        sound.writeframes(bytes(16000))
    for ext, expected in [("pdf", "PDF"), ("txt", "Text preview"), ("docx", "Text preview"),
                          ("ppm", "2 × 2"), ("bin", "Metadata"), ("wav", "Media")]:
        capture = folder / f"{ext}.png"
        result = subprocess.run([Path.home() / ".local/bin/glacier-preview",
                                 folder / f"sample.{ext}", "--capture", capture],
                                capture_output=True, timeout=10, check=True, text=True,
                                env=dict(os.environ, QT_QPA_PLATFORM="offscreen"))
        assert expected in result.stderr, (ext, result.stderr)
        assert capture.read_bytes()[:4] == b"\x89PNG"
        print(ext, expected)
