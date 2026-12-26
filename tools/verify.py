"""Check the release images, web payloads and the offline USB installers."""
import base64, gzip, hashlib, importlib.util, re
from pathlib import Path

root=Path(__file__).resolve().parents[1]
downloads=root/'downloads'
for language, folder in [('DE','skylight'),('EN','.work/en')]:
    src=root/folder/'app/build.py'
    spec=importlib.util.spec_from_file_location('assets_'+language,src)
    build=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(build)
    image=(root/f'skylight/Skylight-0.5-{language}.bin').read_bytes()
    assert image[0x9000:0xe000]==b'\xff'*0x5000
    assert image[65536]==233 and image[65548]==13 and len(image)<=0x340000
    assert gzip.compress(build.page(),compresslevel=9,mtime=0) in image, 'Rebuild the application with the matching Python and zlib version'
    assert build.page(True)==(downloads/f'Demo-{language}.html').read_bytes()
    for op,data in [('Update',image),('Restore-0.4',(root/'skylight/Skylight-0.4.bin').read_bytes())]:
        file=downloads/f'{op}-{language}.html'
        html=file.read_bytes()
        assert html.count(base64.b64encode(data))==1 and hashlib.sha256(data).hexdigest().encode() in html
        assert b"connect-src 'none'" in html and not re.search(rb'<script[^>]*\bsrc=',html)
        assert data[0x9000:0xe000]==b'\xff'*0x5000
        print(file.name,len(data),'verified')
for file in list(downloads.glob('*.html'))+list((root/'skylight').glob('*.bin')):
    data=file.read_bytes()
    for pattern in [rb'(?<!\d)(?:192\.168|172\.(?:1[6-9]|2\d|3[01])|10\.\d{1,3})(?:\.\d{1,3}){2}(?!\d)',rb'(?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}',rb'(?i)(?:[a-z]:\\users\\|/users/|/home/|@users.noreply.github.com|silvesda)']:
        hits=re.findall(pattern,data)
        if hits:print('Review',file.name,'pattern',pattern,'matches',len(hits))
