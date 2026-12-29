"""Stands in for the bleak package in test_bluetooth.py: the only board in range is the one in $FAKE_RADIO."""
import asyncio, os, types


class BleakScanner:
    @staticmethod
    async def find_device_by_filter(match, timeout, service_uuids):
        p = await asyncio.create_subprocess_exec(os.environ["FAKE_RADIO"], os.environ["BOARD_KEY"], "185", stdin=-1, stdout=-1)
        p.id = (await p.stdout.readline()).decode().strip()
        if match(p, types.SimpleNamespace(service_uuids=[p.id.upper()])):
            return p
        p.kill(); await asyncio.sleep(0.2)


class BleakClient:
    mtu_size = 185

    def __init__(self, dev, disconnected_callback):
        self.p, self.gone = dev, disconnected_callback

    async def __aenter__(self):
        self.p.stdin.write(b"open\n"); return self

    async def __aexit__(self, *_):
        if self.p.returncode is None:
            self.p.kill()

    async def start_notify(self, _, got):
        async def run():
            while line := (await self.p.stdout.readline()).strip():
                if line == b"drop" or os.path.exists(os.environ["BOARD_KEY"] + ".cut"):
                    break
                got(None, bytearray.fromhex(line.decode()))
            self.gone(self)
        self.task = asyncio.ensure_future(run())

    async def write_gatt_char(self, _, b, response):
        assert response and len(b) <= self.mtu_size - 3
        self.p.stdin.write(b.hex().encode() + b"\n"); await self.p.stdin.drain()
