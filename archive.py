"""Read-only access to the release: NFOTM.ZIP inside `Tele-Mage 2.20 DOS.zip` (InfoComm's own release, 1996-04-01)."""
import io, zipfile
from hashlib import sha256
from pathlib import Path

ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Tele-Mage/'
               'Tele-Mage 2.20 DOS.zip')
ARCHIVE_SHA = '987ee8ec07a859962c66bbabd432a7917200ac1e90d41be6f69dd4bc4be01400'
SHA = {'NFOTM.DLL': 'f15da62b9a5fd7d6a15d96710b0c26799354d05768329cb8c21a2a5886817c5a',
       'NFOTM.MSG': 'b5a0d66d2bb189fb4410ff72306b6ef7383ce0328bb0b0cecb26ee00366abd9c'}


def read(name):
    assert sha256(ARCHIVE.read_bytes()).hexdigest() == ARCHIVE_SHA, 'not the expected archive'
    with zipfile.ZipFile(ARCHIVE) as outer, zipfile.ZipFile(io.BytesIO(outer.read('NFOTM.ZIP'))) as z:
        data = z.read(name)
    assert name not in SHA or sha256(data).hexdigest() == SHA[name], f'{name} is not the expected file'
    return data
