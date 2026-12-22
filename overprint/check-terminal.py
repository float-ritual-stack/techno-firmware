#!/usr/bin/env python3
"""Exercise real terminal input, the Unix action socket, resize and cleanup."""
import fcntl, http.client, json, os, pty, select, signal, socket, struct, subprocess, termios, time
from pathlib import Path
root=Path(__file__).resolve().parents[1]
master,slave=pty.openpty()
fcntl.ioctl(slave,termios.TIOCSWINSZ,struct.pack('HHHH',24,80,0,0))
p=subprocess.Popen(['bun','overprint/cli.ts','--text','--seed','77'],cwd=root,stdin=slave,stdout=slave,stderr=slave,start_new_session=True)
os.close(slave)
path=Path.home()/'.cache/saver'/f'{p.pid}.sock'
def request(route,body=None):
 c=http.client.HTTPConnection('localhost');c.sock=socket.socket(socket.AF_UNIX,socket.SOCK_STREAM);c.sock.connect(str(path));payload=json.dumps(body) if body is not None else None
 c.request('POST' if body is not None else 'GET',route,payload,{'Content-Type':'application/json'});r=c.getresponse();data=r.read();c.close();assert r.status==200,(r.status,data);return data
output=bytearray()
def drain(seconds=.1):
 end=time.monotonic()+seconds
 while time.monotonic()<end:
  if select.select([master],[],[],.02)[0]:
   try:output.extend(os.read(master,65536))
   except OSError:return
try:
 deadline=time.monotonic()+5
 while not path.exists() and time.monotonic()<deadline:drain()
 assert path.exists(),'terminal socket did not start'
 os.write(master,b'12wedsx');drain(.25)
 state=json.loads(request('/state'));assert state['scene']['decks'][0]['phrase']==[0,1,5,6,10,9,13]
 request('/action',{'type':'gesture','name':'hold'});before=json.loads(request('/state'))['scene']
 fcntl.ioctl(master,termios.TIOCSWINSZ,struct.pack('HHHH',40,120,0,0));os.kill(p.pid,signal.SIGWINCH);drain(.25)
 after=json.loads(request('/state'))['scene'];assert before==after,'resize changed composition'
 os.write(master,b']\x1b[C');drain(.2)
 assert json.loads(request('/state'))['scene']['decks'][0]['p']['fold']>.0
 request('/action',{'type':'gesture','name':'hold'});request('/action',{'type':'session','value':True});before=json.loads(request('/state'))['scene']['decks'][0]['bitsX']
 request('/pulse',{'kind':'tool'});after=json.loads(request('/state'))['scene']['decks'][0]['bitsX'];assert before!=after
 os.write(master,b'\x03');drain(.3);p.wait(timeout=3)
 assert p.returncode==0;assert not path.exists();assert b'\x1b[?1049l' in output
 print(json.dumps({'keyboard_phrase':'pass','unix_actions':'pass','resize':'80x24 -> 120x40; state preserved','claude_pulse':'pass','terminal_restored':True,'output_bytes':len(output)},indent=2))
finally:
 if p.poll() is None:os.killpg(p.pid,signal.SIGTERM);p.wait()
 os.close(master)
