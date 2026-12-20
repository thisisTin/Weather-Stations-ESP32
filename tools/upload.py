"""PlatformIO upload helper pinned to the tested board, independent of macOS port number."""
from pathlib import Path
import subprocess
import sys
from usb_status import board

port = board()
print("Cổng nạp:",port)
if input("Xác nhận ESP chỉ dùng nguồn USB và đã ngắt nguồn ngoài. Gõ USB để nạp: ").strip() != "USB":
    sys.exit("Đã hủy.")
if board()!=port:
    sys.exit("Cổng đã thay đổi.")
sys.exit(subprocess.call([str(Path(sys.executable).with_name('pio')), 'run','-t','upload','--upload-port',port],cwd=Path(__file__).resolve().parents[1]))
