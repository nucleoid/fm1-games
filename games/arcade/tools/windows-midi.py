"""Local WinMM MIDI transport for the vendor updater; JSON lines on stdin/stdout."""
import ctypes as C
from ctypes import wintypes as W
import json
import sys
import threading
import time

winmm = C.WinDLL('winmm')
PTR = C.c_size_t
class Header(C.Structure):
    _fields_ = [('lpData', C.c_void_p), ('dwBufferLength', W.DWORD),
                ('dwBytesRecorded', W.DWORD), ('dwUser', PTR), ('dwFlags', W.DWORD),
                ('lpNext', C.c_void_p), ('reserved', PTR), ('dwOffset', W.DWORD),
                ('dwReserved', PTR * 8)]
class InCaps(C.Structure):
    _fields_ = [('mid', W.WORD), ('pid', W.WORD), ('version', W.DWORD),
                ('name', W.WCHAR * 32), ('support', W.DWORD)]
class OutCaps(C.Structure):
    _fields_ = [('mid', W.WORD), ('pid', W.WORD), ('version', W.DWORD),
                ('name', W.WCHAR * 32), ('technology', W.WORD), ('voices', W.WORD),
                ('notes', W.WORD), ('channels', W.WORD), ('support', W.DWORD)]
CALLBACK = C.WINFUNCTYPE(None, C.c_void_p, W.UINT, PTR, PTR, PTR)
for name in ['midiInPrepareHeader','midiInUnprepareHeader','midiInAddBuffer',
             'midiOutPrepareHeader','midiOutUnprepareHeader','midiOutLongMsg']:
    getattr(winmm,name).argtypes = [C.c_void_p, C.POINTER(Header), W.UINT]
for name in ['midiInStart','midiInStop','midiInReset','midiInClose','midiOutReset','midiOutClose']:
    getattr(winmm,name).argtypes = [C.c_void_p]
winmm.midiInOpen.argtypes = [C.POINTER(C.c_void_p), W.UINT, CALLBACK, PTR, W.DWORD]
winmm.midiOutOpen.argtypes = [C.POINTER(C.c_void_p), W.UINT, PTR, PTR, W.DWORD]
lock = threading.Lock()
def emit(value):
    with lock:
        print(json.dumps(value), flush=True)
def check(code):
    if code: raise RuntimeError('WinMM error ' + str(code))
def inventory():
    result = {'inputs': [], 'outputs': []}
    for kind, count, caps_type, get in [
        ('inputs',winmm.midiInGetNumDevs(),InCaps,winmm.midiInGetDevCapsW),
        ('outputs',winmm.midiOutGetNumDevs(),OutCaps,winmm.midiOutGetDevCapsW)]:
        for i in range(count):
            caps = caps_type(); check(get(i,C.byref(caps),C.sizeof(caps)))
            result[kind].append({'id':i,'name':caps.name})
    return result
hin, hout = C.c_void_p(), C.c_void_p()
buffers = []
closing = False
@CALLBACK
def received(handle, msg, instance, p1, p2):
    if msg == 0x3c4 and p1:
        h = C.cast(p1,C.POINTER(Header))
        if h.contents.dwBytesRecorded:
            emit({'event':'midi','data':list(C.string_at(h.contents.lpData,h.contents.dwBytesRecorded))})
        if not closing:
            h.contents.dwBytesRecorded = 0
            winmm.midiInAddBuffer(handle,h,C.sizeof(Header))
def close():
    global closing
    closing = True
    if hin.value:
        winmm.midiInStop(hin); winmm.midiInReset(hin)
        for data, h in buffers: winmm.midiInUnprepareHeader(hin,C.byref(h),C.sizeof(h))
        winmm.midiInClose(hin); hin.value = None; buffers.clear()
    if hout.value:
        winmm.midiOutReset(hout); winmm.midiOutClose(hout); hout.value = None
def execute(q):
    global closing
    op = q['op']
    if op == 'list': return inventory()
    if op == 'close': close(); return True
    if op == 'open':
        close(); closing = False
        check(winmm.midiInOpen(C.byref(hin),q['input'],received,0,0x30000))
        try:
            check(winmm.midiOutOpen(C.byref(hout),q['output'],0,0,0))
            for _ in range(8):
                data = C.create_string_buffer(8192)
                h = Header(lpData=C.addressof(data),dwBufferLength=len(data))
                buffers.append((data,h)); check(winmm.midiInPrepareHeader(hin,C.byref(h),C.sizeof(h)))
                check(winmm.midiInAddBuffer(hin,C.byref(h),C.sizeof(h)))
            check(winmm.midiInStart(hin))
        except Exception:
            close(); raise
        return True
    if op == 'send':
        if not hout.value: raise RuntimeError('MIDI output closed')
        data = C.create_string_buffer(bytes(q['data']))
        h = Header(lpData=C.addressof(data),dwBufferLength=len(q['data']))
        check(winmm.midiOutPrepareHeader(hout,C.byref(h),C.sizeof(h)))
        check(winmm.midiOutLongMsg(hout,C.byref(h),C.sizeof(h)))
        until = time.monotonic() + 5
        while not h.dwFlags & 1:
            if time.monotonic() > until:
                winmm.midiOutReset(hout)
                raise RuntimeError('MIDI send timed out')
            time.sleep(.001)
        check(winmm.midiOutUnprepareHeader(hout,C.byref(h),C.sizeof(h)))
        return True
    raise RuntimeError('Unknown operation')
try:
    for line in sys.stdin:
        q = json.loads(line)
        try: emit({'id':q['id'],'result':execute(q)})
        except Exception as e: emit({'id':q['id'],'error':str(e)})
finally:
    close()
