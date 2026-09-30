#!/usr/bin/env python3
"""Start an isolated broker and run the real TCP client capacity regression."""
import pathlib
import socket
import subprocess
import sys
import tempfile
import time

broker, client = (str(pathlib.Path(arg).resolve()) for arg in sys.argv[1:3])
with tempfile.TemporaryDirectory(prefix="bitmq-network-") as directory:
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    with tempfile.TemporaryFile(mode="w+t") as log:
        process = subprocess.Popen([broker, str(port), directory + "/data"], cwd=directory,
                                   stdout=log, stderr=subprocess.STDOUT)
        try:
            for _ in range(100):
                if process.poll() is not None:
                    raise RuntimeError("broker exited during startup")
                try:
                    with socket.create_connection(("127.0.0.1", port), timeout=0.1):
                        break
                except OSError:
                    time.sleep(0.05)
            else:
                raise RuntimeError("broker did not listen within five seconds")
            subprocess.run([client, str(port)], cwd=directory, check=True, timeout=25)
        except Exception:
            log.seek(0)
            print(log.read(), file=sys.stderr)
            raise
        finally:
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
