"""Real loopback host + guest. Drop oversized datagrams before forwarding."""
import socket, subprocess, time
from pathlib import Path

exe = Path(__file__).resolve().parents[1]/"build/direct.exe"
for limit in (0, 1200, 1000):
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as relay:
        relay.bind(("127.0.0.1",0))
        relay.settimeout(.05)
        target=("127.0.0.1",47000)
        endpoint=relay.getsockname() if limit else target
        with subprocess.Popen([exe,"direct-test","host"]) as host:
            time.sleep(.15)
            with subprocess.Popen([exe,"direct-test","%s:%d"%endpoint]) as guest:
                client=None
                sizes=[0,0]
                while limit and (host.poll() is None or guest.poll() is None):
                    try:
                        data,addr=relay.recvfrom(4096)
                    except (socket.timeout, ConnectionResetError):
                        continue
                    forward=addr!=target
                    if forward: client=addr
                    sizes[forward]=max(sizes[forward],len(data))
                    if len(data)<=limit and client: relay.sendto(data,target if forward else client)
                assert guest.wait(timeout=8)==0 and host.wait(timeout=8)==0
                if limit: assert min(sizes)>0 and max(sizes)<=limit
                print("PASS direct UDP",limit or "no relay","peak relay bytes",sizes)
