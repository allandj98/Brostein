"""Single-session FTMS to DRIV bridge. Run with Python 3.11+ and Bleak."""

import argparse
import asyncio
import math
import socket
import struct
import sys
import time


def uuid(short):
    return f"0000{short:04x}-0000-1000-8000-00805f9b34fb"


FTMS, BIKE, CONTROL, STATUS, FEATURE = map(uuid, (0x1826, 0x2AD2, 0x2AD9, 0x2ADA, 0x2ACC))
HEART_SERVICE, HEART_MEASUREMENT = map(uuid, (0x180D, 0x2A37))
GAME = ("127.0.0.1", 47639)
STALE = 3.0
INTERVAL = 0.5
NEVER = -math.inf
ASPHALT_CRR, GRAVEL_CRR = 40, 100  # FTMS rolling coefficient in 0.0001 units


def bike_fields(raw):
    """Decode Indoor Bike Data, including notifications split across records."""
    flags, = struct.unpack_from("<H", raw)
    off = 2 if flags & 1 else 4  # 'More Data' omits instantaneous speed.
    values = {}
    for bit, width in enumerate((2, 2, 2, 3, 2, 2, 2, 5, 1, 1, 2, 2), start=1):
        if not flags & (1 << bit):
            continue
        if off + width > len(raw):
            raise ValueError("Avkortet FTMS-pakke")
        if bit == 2:
            rpm = struct.unpack_from("<H", raw, off)[0] / 2
            if rpm <= 260:
                values["rpm"] = int(rpm + 0.5)
        elif bit == 6:
            watts = struct.unpack_from("<h", raw, off)[0]
            if -200 <= watts <= 3500:
                values["watts"] = max(0, watts)
        elif bit == 9:
            values["bpm"] = raw[off] if raw[off] <= 250 else 0
        off += width
    if off > len(raw):
        raise ValueError("Avkortet FTMS-pakke")
    return values


def heart_bpm(raw):
    """Decode Heart Rate Measurement. Zero denotes an unavailable sample."""
    if not raw:
        return 0
    flags = raw[0]
    if flags & 0x04 and not flags & 0x02:  # Contact supported, but lost.
        return 0
    end = 3 if flags & 1 else 2
    required = end + (2 if flags & 0x08 else 0)  # Optional energy expended.
    if len(raw) < required:
        return 0
    if flags & 0x10 and (len(raw) < required + 2 or (len(raw) - required) % 2):
        return 0  # Incomplete list of RR intervals.
    bpm = int.from_bytes(raw[1:end], "little")
    return bpm if 0 < bpm <= 250 else 0


class LocalGame(asyncio.DatagramProtocol):
    """One loopback socket for both sending telemetry and receiving grades."""

    def __init__(self, external_heart=False):
        self.values = {}
        self.external_heart = external_heart
        self.grade = 0
        self.crr = ASPHALT_CRR
        self.grade_at = NEVER
        self.stop = False
        self.transport = None

    def connection_made(self, transport):
        self.transport = transport

    def datagram_received(self, data, addr):
        if addr != GAME or len(data) > 40 or not data.startswith(b"DRIV,"):
            return
        value = data[5:].strip()
        if value == b"STOP":
            self.grade_at = NEVER
            self.stop = True
            return
        value, sep, rolling = value.partition(b",")
        if sep and rolling != b"100":
            return
        try:
            grade = float(value)
        except ValueError:
            return
        if math.isfinite(grade):
            self.grade = round(max(-2.0, min(16.0, grade)) * 100)
            self.crr = GRAVEL_CRR if sep else ASPHALT_CRR
            self.grade_at = time.monotonic()

    def error_received(self, exc):
        self.grade_at = NEVER
        self.stop = True

    def heart_notify(self, _sender, raw):
        if self.external_heart:
            self.values["bpm"] = (heart_bpm(raw), time.monotonic())

    def clear_heart(self):
        self.values.pop("bpm", None)

    def notify(self, _sender, raw):
        try:
            values = bike_fields(raw)
        except (struct.error, ValueError):
            return
        now = time.monotonic()
        for key, value in values.items():
            if key == "bpm" and self.external_heart:
                continue  # Never switch to another pulse source mid-ride.
            self.values[key] = (value, now)
        # Only a new power reading can refresh the game's watchdog. Zero
        # watts is valid while coasting. Cache split cadence/HR for next time.
        if "watts" not in values:
            return
        fields = []
        for key in ("watts", "rpm", "bpm"):
            value, seen = self.values.get(key, (0, NEVER))
            fields.append(str(value if now - seen < STALE else 0))
        if self.transport and not self.transport.is_closing():
            self.transport.sendto(("DRIV," + ",".join(fields)).encode("ascii"), GAME)

    def active(self):
        now = time.monotonic()
        power_at = self.values.get("watts", (0, NEVER))[1]
        return not self.stop and now - min(power_at, self.grade_at) < STALE


async def stream_heart(name, bike_address, game):
    """One read-only subscription, independent of the trainer control loop."""
    from bleak import BleakClient, BleakScanner

    disconnected = asyncio.Event()

    def matches(device, advertisement):
        shown = advertisement.local_name or device.name or ""
        return device.address != bike_address and shown.casefold() == name.casefold()

    def on_disconnect(_client):
        disconnected.set()
        game.clear_heart()

    def on_sample(sender, raw):
        if not disconnected.is_set():
            game.heart_notify(sender, raw)

    try:
        print("Søker etter pulssensor", name)
        device = await BleakScanner.find_device_by_filter(matches, timeout=15)
        if device is None:
            raise RuntimeError("Fant ikke pulssensoren.")
        async with BleakClient(device, timeout=18, disconnected_callback=on_disconnect) as client:
            service = client.services.get_service(HEART_SERVICE)
            if not service or not service.get_characteristic(HEART_MEASUREMENT):
                raise RuntimeError("Pulssensoren mangler Heart Rate Measurement.")
            await client.start_notify(HEART_MEASUREMENT, on_sample)
            print("Pulssensor tilkoblet", name)
            await disconnected.wait()
            print("Pulssensor frakoblet. Turen fortsetter uten puls.")
    except Exception as exc:
        print(f"Turen fortsetter uten puls. {exc}", file=sys.stderr)
    finally:
        on_disconnect(None)


class Controller:
    """Created only after --control. Only one acknowledged procedure at a time."""

    def __init__(self, client):
        self.client = client
        self.pending = None
        self.owned = self.lost = self.uncertain = False
        self.grade = 0   # hundredths of a percent
        self.crr = ASPHALT_CRR
        self.target = self.confirmed = None
        self.last_write = NEVER

    def indication(self, _sender, raw):
        if self.pending is None or len(raw) < 3:
            return
        opcode, answer = self.pending
        if raw[0] == 0x80 and raw[1] == opcode and not answer.done():
            answer.set_result(raw[2])

    def status(self, _sender, raw):
        # A voluntary reset can report control loss after its acknowledgement.
        if raw and raw[0] == 0xFF and (self.owned or (self.pending and self.pending[0] == 0)):
            self.lost = True
            self.owned = False

    async def command(self, data):
        answer = asyncio.get_running_loop().create_future()
        self.pending = (data[0], answer)
        try:
            # An ATT write acknowledgement alone does not confirm FTMS success.
            self.uncertain = True
            async with asyncio.timeout(2):
                await self.client.write_gatt_char(CONTROL, data, response=True)
                code = await answer
            self.uncertain = False
            if code != 1:
                raise RuntimeError(f"FTMS avviste kommando 0x{data[0]:02x} (svar {code}).")
        except TimeoutError as exc:
            raise RuntimeError("Rulla bekreftet ikke kommandoen. Sjekk motstanden.") from exc
        finally:
            self.pending = None

    async def release(self):
        self.target = self.confirmed = None
        if not self.owned:
            return
        self.owned = False
        if self.client.is_connected and not self.uncertain and not self.lost:
            await self.command(b"\x01")  # Reset, including release of control.
            self.grade = 0
            self.crr = ASPHALT_CRR
            print("Rulla bekreftet nullstilling.")
        else:
            print("Nullstilling ikke bekreftet. Sjekk rulla.", file=sys.stderr)

    async def tick(self, game):
        if self.lost:
            raise RuntimeError("Rulla trakk tilbake styringen. Start broen på nytt.")
        if not game.active():
            await self.release()
            game.stop = False
            return
        if not self.owned:
            await self.command(b"\x00")  # Request Control
            if self.lost:
                return
            self.owned = True
            if not game.active():
                await self.release()
                return
            next_grade, next_crr = 0, ASPHALT_CRR
            print("Motstandsstyring aktiv.")
        elif self.target is not None:
            if self.target == self.confirmed or time.monotonic() - self.last_write < INTERVAL:
                return
            watts = self.target
            await self.command(struct.pack("<Bh", 0x05, watts))
            self.confirmed = watts
            self.last_write = time.monotonic()
            return
        elif self.confirmed is not None:
            next_grade, next_crr = 0, ASPHALT_CRR
        elif ((self.grade == game.grade and self.crr == game.crr)
              or time.monotonic() - self.last_write < INTERVAL):
            return
        else:
            # The normal 0.5% load step is shared by slope and surface.
            change = max(-50, min(50, game.crr - self.crr))
            budget = 50 - abs(change)
            next_crr = self.crr + change
            next_grade = max(self.grade - budget, min(self.grade + budget, game.grade))
        # Indoor Bike Simulation Parameters: 0 m/s wind, variable Crr, Cw 0.32.
        await self.command(struct.pack("<BhhBB", 0x11, 0, next_grade, next_crr, 32))
        self.confirmed = None
        self.grade, self.crr = next_grade, next_crr
        self.last_write = time.monotonic()


class Wattlock:
    def __init__(self, controller, limits):
        import tkinter as tk
        low, high, step = struct.unpack("<hhH", limits)
        if not step or low > high:
            raise ValueError("Ugyldig effektområde fra rulla.")
        self.options = range(low, high + 1, step)
        self.options = [w for w in self.options if 50 <= w <= 600]
        if not self.options:
            raise ValueError("Ingen støttede mål mellom 50 og 600 W.")
        self.watts = min(self.options, key=lambda w: abs(w - 150))
        self.controller = controller
        self.closed = False
        self.root = tk.Tk()
        self.root.title("DRIV  /  Wattlock")
        self.root.attributes("-topmost", True)
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.label = tk.Label(self.root, bg="#102340", fg="white", font=("Arial", 14), pady=10)
        self.label.grid(row=0, column=0, columnspan=4, sticky="ew")
        for i, delta in enumerate((-25, -5, 5, 25)):
            tk.Button(self.root, text=f"{delta:+}", width=7,
                      command=lambda d=delta: self.adjust(d)).grid(row=1, column=i)
        self.lock = tk.Button(self.root, text="Lås ERG", command=self.enable)
        self.lock.grid(row=2, column=0, columnspan=2, sticky="ew")
        tk.Button(self.root, text="Tilbake til bakker", command=self.unlock).grid(
            row=2, column=2, columnspan=2, sticky="ew")

    def adjust(self, delta):
        choices = [w for w in self.options if (w - self.watts) * delta > 0]
        if choices:
            self.watts = min(choices, key=lambda w: abs(w - self.watts - delta))
            if self.controller.target is not None:
                self.enable()

    def enable(self):
        self.controller.target = self.watts

    def unlock(self):
        self.controller.target = None

    def close(self):
        self.closed = True
        self.root.destroy()

    def poll(self, game):
        c = self.controller
        active = game.active() and c.owned
        self.lock.config(state="normal" if active else "disabled")
        mode = "Venter på tur"
        if active:
            mode = "Bakker" if c.confirmed is None else f"ERG {c.confirmed} W"
            if c.target != c.confirmed:
                mode = "Venter på svar"
        measured = game.values.get("watts", (0,))[0]
        self.label.config(text=f"{mode}  ·  Mål {self.watts} W\\nMålt {measured} W")
        self.root.update()


async def run(args):
    from bleak import BleakClient, BleakScanner

    def matches(device, advertisement):
        name = (advertisement.local_name or device.name or "").casefold()
        return name == args.device.casefold() if args.device else "kickr" in name

    print("Søker etter", args.device or "KICKR", "…")
    device = await BleakScanner.find_device_by_filter(matches, timeout=15)
    if device is None:
        raise RuntimeError("Fant ikke rulla. Vekk den og sjekk Bluetooth-navnet.")

    async with BleakClient(device, timeout=18) as client:
        service = client.services.get_service(FTMS)
        if not service or not service.get_characteristic(BIKE):
            raise RuntimeError("Valgt enhet mangler FTMS Indoor Bike Data.")
        game = LocalGame(external_heart=bool(args.heart))
        transport, _ = await asyncio.get_running_loop().create_datagram_endpoint(
            lambda: game, local_addr=("127.0.0.1", 0), family=socket.AF_INET
        )
        controller = heart_task = panel = None
        try:
            await client.start_notify(BIKE, game.notify)
            print("Tilkoblet", device.name or "FTMS", "· data til 127.0.0.1:47639")
            if args.control:
                cp = service.get_characteristic(CONTROL)
                if not cp or "write" not in cp.properties or "indicate" not in cp.properties:
                    raise RuntimeError("Kontrollpunkt med FTMS-bekreftelser mangler. Prøv uten --control.")
                if service.get_characteristic(FEATURE):
                    feature = await client.read_gatt_char(FEATURE)
                    if len(feature) < 8 or not struct.unpack_from("<I", feature, 4)[0] & (1 << 13):
                        raise RuntimeError("Rulla støtter ikke FTMS-bakkesimulering. Prøv uten --control.")
                controller = Controller(client)
                if getattr(args, "wattlock", False):
                    if not service.get_characteristic(FEATURE) or not (feature[4] & 8):
                        raise RuntimeError("Rulla annonserer ikke FTMS-effektstyring.")
                    panel = Wattlock(controller, await client.read_gatt_char(uuid(0x2AD8)))
                await client.start_notify(CONTROL, controller.indication)
                if service.get_characteristic(STATUS):
                    await client.start_notify(STATUS, controller.status)
                print("Venter på wattdata og stigning fra spillet.")
            else:
                print("Kun måledata. Ingen motstandsstyring.")
            if args.heart:
                heart_task = asyncio.create_task(stream_heart(args.heart, device.address, game))
            while client.is_connected:
                if controller:
                    if panel:
                        panel.poll(game)
                        if panel.closed:
                            return
                    await controller.tick(game)
                await asyncio.sleep(0.05)
            raise RuntimeError("Bluetooth-forbindelsen ble brutt. Start broen på nytt.")
        finally:
            transport.close()
            try:
                if controller:
                    await controller.release()
            finally:
                if heart_task:
                    heart_task.cancel()
                    await asyncio.gather(heart_task, return_exceptions=True)


def main():
    parser = argparse.ArgumentParser(description="Koble en FTMS-rulle til DRIV på denne PC-en.")
    parser.add_argument("--device", metavar="NAVN", help="Hele Bluetooth-navnet. Standard er første KICKR.")
    parser.add_argument("--heart", metavar="NAVN", help="Hele Bluetooth-navnet på en egen pulssensor.")
    parser.add_argument("--control", action="store_true", help="Tillat at spillet styrer motstanden.")
    parser.add_argument("--wattlock", action="store_true", help="Åpne ERG-panel og tillat motstandsstyring.")
    args = parser.parse_args()
    args.control |= args.wattlock
    if sys.version_info < (3, 11):
        parser.error("Bruk Python 3.11 eller nyere.")
    try:
        asyncio.run(run(args))
    except KeyboardInterrupt:
        print("Avsluttet.")
    except ImportError:
        parser.exit(1, "Installer Bleak med python -m pip install bleak\n")
    except Exception as exc:
        parser.exit(1, f"Avbrutt: {exc}\n")


if __name__ == "__main__":
    main()
