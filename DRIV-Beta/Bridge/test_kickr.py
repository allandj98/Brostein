"""Offline tests. All BLE clients and network output are in-memory doubles."""

import asyncio
import struct
import sys
import unittest
from types import SimpleNamespace
from unittest.mock import AsyncMock, Mock, patch

if __package__:
    from . import kickr as k
else:
    import kickr as k


def bike_sample(watts=250, pulse=135):
    return struct.pack("<HhB", 1 | 64 | 512, watts, pulse)


def local_game(external_heart=False):
    game = k.LocalGame(external_heart)
    game.connection_made(Mock(is_closing=lambda: False))
    return game


class Parsing(unittest.TestCase):
    def test_heart_formats(self):
        self.assertEqual(k.heart_bpm(bytes([0, 146])), 146)
        self.assertEqual(k.heart_bpm(bytes([7, 175, 0])), 175)
        self.assertEqual(k.heart_bpm(bytes([30, 160, 5, 0, 44, 1, 64, 1])), 160)

    def test_bad_or_unavailable_heart_sample(self):
        for raw in ([], [0], [1, 150], [1, 35, 1], [4, 160], [0, 255],
                    [8, 160, 0], [16, 160], [16, 160, 3]):
            with self.subTest(raw=raw):
                self.assertEqual(k.heart_bpm(bytes(raw)), 0)

    def test_bike_sample_with_speed_and_cadence(self):
        raw = struct.pack("<HHHhB", 4 | 64 | 512, 2500, 182, 309, 149)
        self.assertEqual(k.bike_fields(raw), {"watts": 309, "rpm": 91, "bpm": 149})
        with self.assertRaises(ValueError):
            k.bike_fields(raw[:-1])

    def test_split_bike_data_and_zero_watts(self):
        game = local_game()
        game.notify(None, struct.pack("<HH", 1 | 4, 182))
        game.notify(None, b"")
        game.transport.sendto.assert_not_called()
        game.notify(None, bike_sample(0))
        game.transport.sendto.assert_called_once_with(b"DRIV,0,91,135", k.GAME)
        game.notify(None, bike_sample(70, 255))
        game.transport.sendto.assert_called_with(b"DRIV,70,91,0", k.GAME)

    def test_explicit_sensor_replaces_trainer_pulse_and_expires(self):
        game = local_game(True)
        with patch.object(k, "time") as clock:
            clock.monotonic.return_value = 50
            game.heart_notify(None, bytes([0, 145]))
            game.transport.sendto.assert_not_called()
            game.notify(None, bike_sample())
            game.transport.sendto.assert_called_with(b"DRIV,250,0,145", k.GAME)
            clock.monotonic.return_value += k.STALE
            game.notify(None, bike_sample())
            game.transport.sendto.assert_called_with(b"DRIV,250,0,0", k.GAME)
            game.heart_notify(None, bytes([0, 155]))
            game.heart_notify(None, bytes([4, 155]))
            game.notify(None, bike_sample())
            game.transport.sendto.assert_called_with(b"DRIV,250,0,0", k.GAME)


class HeartConnection(unittest.IsolatedAsyncioTestCase):
    async def test_default_has_no_extra_scan_or_control_writes(self):
        bike = SimpleNamespace(name="KICKR CORE", address="first")
        scanner = AsyncMock(return_value=bike)
        client = SimpleNamespace(services=Mock(), is_connected=False, start_notify=AsyncMock())
        connection = AsyncMock()
        connection.__aenter__.return_value = client
        bleak = SimpleNamespace(BleakClient=Mock(return_value=connection),
                                BleakScanner=SimpleNamespace(find_device_by_filter=scanner))
        args = SimpleNamespace(device=None, heart=None, control=False)
        loop = asyncio.get_running_loop()
        with (patch.dict(sys.modules, bleak=bleak), patch("builtins.print"),
              patch.object(loop, "create_datagram_endpoint", return_value=(Mock(), None)),
              patch.object(k, "stream_heart", new_callable=AsyncMock) as heart):
            with self.assertRaisesRegex(RuntimeError, "Bluetooth"):
                await k.run(args)
        scanner.assert_awaited_once()
        heart.assert_not_called()
        client.start_notify.assert_awaited_once()
        self.assertEqual(client.start_notify.await_args.args[0], k.BIKE)

    async def test_named_sensor_is_read_only_and_late_packets_are_ignored(self):
        game = local_game(True)
        sensor = SimpleNamespace(name="Belt 42", address="second")
        advertisement = SimpleNamespace(local_name=None)

        async def scan(matches, timeout):
            self.assertFalse(matches(SimpleNamespace(name="Belt 42", address="first"), advertisement))
            self.assertFalse(matches(sensor, SimpleNamespace(local_name="Belt 420")))
            self.assertTrue(matches(sensor, advertisement))
            return sensor

        def make_client(device, timeout, disconnected_callback):
            self.assertIs(device, sensor)

            async def subscribe(uuid, callback):
                self.assertEqual(uuid, k.HEART_MEASUREMENT)
                callback(None, bytes([0, 170]))
                game.notify(None, bike_sample())
                game.transport.sendto.assert_called_with(b"DRIV,250,0,170", k.GAME)
                disconnected_callback(None)
                callback(None, bytes([0, 174]))
                game.notify(None, bike_sample())
                game.transport.sendto.assert_called_with(b"DRIV,250,0,0", k.GAME)

            cm = AsyncMock()
            cm.__aenter__.return_value = SimpleNamespace(services=Mock(), start_notify=subscribe)
            return cm

        bleak = SimpleNamespace(BleakClient=make_client, BleakScanner=SimpleNamespace(find_device_by_filter=scan))
        with patch.dict(sys.modules, bleak=bleak), patch("builtins.print") as output:
            await asyncio.wait_for(k.stream_heart("belt 42", "first", game), 1)
        self.assertNotIn("bpm", game.values)
        self.assertEqual(game.transport.sendto.call_count, 2)
        self.assertTrue(output.call_args.args[0].startswith("Pulssensor frakoblet"))


class TrainerControl(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        self.writes = []
        self.answer = 1
        self.game = local_game(True)
        self.control = k.Controller(SimpleNamespace(is_connected=True, write_gatt_char=self.write))
        time_patch = patch.object(k, "time")
        self.clock = time_patch.start()
        self.addCleanup(time_patch.stop)
        self.clock.monotonic.return_value = 50
        quiet = patch("builtins.print")
        quiet.start()
        self.addCleanup(quiet.stop)

    async def write(self, characteristic, data, response):
        self.assertEqual(characteristic, k.CONTROL)
        self.assertTrue(response)
        self.writes.append(data)
        self.control.indication(None, bytes([128, data[0], self.answer]))

    async def test_admission_ramp_clamps_and_stop(self):
        self.game.notify(None, bike_sample())
        self.game.datagram_received(b"DRIV,20", ("127.0.0.1", 1))
        self.game.datagram_received(b"DRIV,nan", k.GAME)
        await self.control.tick(self.game)
        self.assertFalse(self.writes)
        self.game.datagram_received(b"DRIV,20", k.GAME)
        self.assertEqual(self.game.grade, 1600)
        await self.control.tick(self.game)
        self.assertEqual(self.writes, [b"\x00", struct.pack("<BhhBB", 17, 0, 0, 40, 32)])
        await self.control.tick(self.game)
        self.assertEqual(len(self.writes), 2)
        self.clock.monotonic.return_value += 0.5
        await self.control.tick(self.game)
        self.assertEqual(self.control.grade, 50)
        self.game.datagram_received(b"DRIV,-5", k.GAME)
        self.assertEqual(self.game.grade, -200)
        self.game.datagram_received(b"DRIV,STOP", k.GAME)
        await self.control.tick(self.game)
        self.assertEqual(self.writes[-1], b"\x01")
        self.assertFalse(self.control.owned)

    async def test_gravel_is_separate_from_grade_and_resets_on_return(self):
        self.game.notify(None, bike_sample())
        for packet in (b"DRIV,0.0,", b"DRIV,0.0,255", b"DRIV,0.0,100,100", b"DRIV,STOP,100"):
            self.game.datagram_received(packet, k.GAME)
        await self.control.tick(self.game)
        self.assertFalse(self.writes)
        self.game.datagram_received(b"DRIV,0.9,100", k.GAME)
        await self.control.tick(self.game)
        self.assertEqual(self.writes[-1], struct.pack("<BhhBB", 17, 0, 0, 40, 32))
        for grade, crr in [(0, 90), (40, 100), (90, 100), (90, 50), (90, 40)]:
            self.clock.monotonic.return_value += 0.5
            if crr == 50:
                self.game.datagram_received(b"DRIV,0.9", k.GAME)
            await self.control.tick(self.game)
            self.assertEqual(self.writes[-1], struct.pack("<BhhBB", 17, 0, grade, crr, 32))
        self.game.datagram_received(b"DRIV,-2.0,100", k.GAME)
        self.assertEqual((self.game.grade, self.game.crr), (-200, 100))
        self.game.datagram_received(b"DRIV,STOP", k.GAME)
        await self.control.tick(self.game)
        self.assertEqual(self.writes[-1], b"\x01")
        self.assertEqual((self.control.grade, self.control.crr), (0, 40))

    async def test_heart_loss_cannot_stop_or_keep_control_alive(self):
        self.game.notify(None, bike_sample())
        self.game.datagram_received(b"DRIV,3.1", k.GAME)
        await self.control.tick(self.game)
        self.game.clear_heart()
        await self.control.tick(self.game)
        self.assertTrue(self.control.owned)
        self.clock.monotonic.return_value += k.STALE
        self.game.heart_notify(None, bytes([0, 140]))
        self.game.datagram_received(b"DRIV,3.1", k.GAME)
        await self.control.tick(self.game)
        self.assertEqual(self.writes[-1], b"\x01")
        self.assertFalse(self.control.owned)

    async def test_control_refusal_never_writes_grade(self):
        self.game.notify(None, bike_sample())
        self.game.datagram_received(b"DRIV,4", k.GAME)
        self.answer = 5
        with self.assertRaises(RuntimeError):
            await self.control.tick(self.game)
        self.assertEqual(self.writes, [b"\x00"])
        self.assertFalse(self.control.owned)


class WattlockTests(unittest.IsolatedAsyncioTestCase):
    async def test_lock_adjust_unlock_pause(self):
        c = k.Controller(SimpleNamespace(is_connected=True))
        c.command = AsyncMock()
        game = SimpleNamespace(active=lambda: True, grade=800, crr=40)
        await c.tick(game)
        panel = k.Wattlock.__new__(k.Wattlock)
        panel.controller, panel.options, panel.watts = c, range(50, 601), 250
        panel.enable()
        for target in (250, 255):
            c.last_write = k.NEVER
            await c.tick(game)
            c.command.assert_awaited_with(struct.pack("<Bh", 5, target))
            self.assertEqual(c.confirmed, target)
            panel.adjust(5)
        panel.unlock()
        await c.tick(game)
        self.assertEqual(c.command.await_args.args[0][0], 17)
        panel.enable()
        c.last_write = k.NEVER
        await c.tick(game)
        game.active = lambda: False
        await c.tick(game)
        c.command.assert_awaited_with(bytes([1]))
        self.assertIsNone(c.target)
        self.assertIsNone(c.confirmed)


if __name__ == "__main__":
    unittest.main()
