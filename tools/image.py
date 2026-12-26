"""Package only a clean Arduino build for a factory-fresh ESP32-C6."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]/'skylight'
source=Path(sys.argv[1])
target={'en':'Skylight-0.5-EN.bin','de':'Skylight-0.5-DE.bin'}[sys.argv[2]]
app=(source/'Skylight.ino.bin').read_bytes()
merged=(source/'Skylight.ino.merged.bin').read_bytes()
ref=(root/'Skylight-0.3.bin').read_bytes()
if (len(merged)!=8388608 or merged[:65536]!=ref[:65536] or
    merged[0x9000:0xe000]!=b'\xff'*0x5000 or merged[65536:65536+len(app)]!=app or
    len(app)>0x330000 or app[0]!=233 or app[12]!=13):
    sys.exit('Unexpected chip or flash layout')
(root/target).write_bytes(merged[:65536]+app)
