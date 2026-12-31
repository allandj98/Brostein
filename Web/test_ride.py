"""Run the shipped HTML in an isolated Chrome profile with a local test host."""
import re
import unittest
from pathlib import Path

from playwright.sync_api import expect, sync_playwright

ORIGIN = "http://127.0.0.1"
GAME = Path(__file__).with_name("DRIV-Nett.html")
HOST = """<!doctype html><meta charset="utf-8">
<style>body{margin:0}iframe{display:block;border:0;width:100vw;height:100vh}</style>
<script>
addEventListener('message', event => {
  if (event.origin !== location.origin || event.source !== frames[0]) return;
  if (event.data.type === 'driv:ready') {
    frames[0].postMessage({type:'driv:init', lang:'nb',
      userId:'00000000-0000-4000-8000-000000000009'}, location.origin);
  }
});
</script>
<iframe src="/DRIV-Nett.html"></iframe>"""


def serve(route):
    # Fulfil both documents in memory. Never fall through to a real server.
    if route.request.url == ORIGIN + "/":
        route.fulfill(content_type="text/html", body=HOST)
    elif route.request.url == ORIGIN + "/DRIV-Nett.html":
        route.fulfill(content_type="text/html", path=GAME)
    else:
        route.abort()


class RideJourney(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        playwright = sync_playwright().start()
        cls.addClassCleanup(playwright.stop)
        cls.browser = playwright.chromium.launch(channel="chrome")
        cls.addClassCleanup(cls.browser.close)

    def test_diary_moves(self):
        context = self.browser.new_context(viewport={"width": 390, "height": 844})
        self.addCleanup(context.close)
        context.set_default_timeout(8000)
        user = "00000000-0000-4000-8000-000000000009"
        key = "driv.web.v1." + user
        page = context.new_page()
        page.on("dialog", lambda dialog: dialog.accept())
        page.add_init_script("""window.rides = 0; addEventListener('message', e => {
          if (e.data?.type === 'driv:ride') window.rides++;
        })""")
        game = page.frame_locator("iframe")
        old = {"i": 0, "m": 700, "sec": 130, "date": 123, "w": 251, "h": 40,
               "trace": [0, 5, 10], "lapSec": 130, "completed": True}
        profile = {"kg": 80, "watts": 251, "completed": [0], "history": [old], "credit": 23}

        def visit(port, identity=user, seed=None):
            origin = ORIGIN + ":" + str(port)

            def host(route):
                if route.request.url == origin + "/":
                    route.fulfill(content_type="text/html", body=HOST.replace(user, identity))
                elif route.request.url == origin + "/DRIV-Nett.html":
                    route.fulfill(content_type="text/html", path=GAME)
                else:
                    route.abort()

            context.unroute("**/*")
            context.route("**/*", host)
            page.goto(origin)
            if seed:
                page.evaluate("([k,v]) => localStorage.setItem(k, JSON.stringify(v))", [key, seed])
                page.reload()
            game.get_by_role("button", name="Dagbok").click()

        def backup():
            with page.expect_download() as result:
                game.locator('[data-a="backup"]').click()
            return result.value.path().read_bytes()

        def restore(data, message):
            with page.expect_file_chooser() as result:
                game.locator('[data-a="restore"]').click()
            result.value.set_files({"name": "diary.json", "mimeType": "application/json", "buffer": data})
            expect(game.locator("#toast")).to_contain_text(message)
            self.assertEqual(page.evaluate("window.rides"), 0)

        def stored():
            return page.evaluate("k => JSON.parse(localStorage.getItem(k))", key)

        visit(8011, seed=profile)
        data = backup()
        for private in [user.encode(), b'"credit"', b'"kg"', b'"watts"']:
            self.assertNotIn(private, data)
        visit(8012, "")
        expect(game.locator('[data-a="backup"],[data-a="restore"]')).to_have_count(0)
        visit(8012, user[:-1] + "8")
        restore(data, "Sjekk filen")
        self.assertEqual(page.evaluate("localStorage.length"), 0)
        newer = dict(old, date=456, i=1)
        target = dict(profile, history=[newer], kg=91, completed=[1])
        visit(8012, seed=target)
        restore(b"{", "Sjekk filen")
        self.assertEqual(stored(), target)
        restore(data, "hentet inn")
        restore(data, "allerede oppdatert")
        self.assertEqual(stored(), dict(target, history=[newer, old], completed=[1, 0]))
        second = backup()
        visit(8013)
        restore(second, "hentet inn")
        visit(8013)
        expect(game.locator(".rideEntry")).to_have_count(2)
        self.assertEqual(stored()["history"], [newer, old])
        full = dict(profile, history=[dict(old, date=i) for i in range(50)])
        visit(8014, seed=full)
        restore(second, "Over 50")
        self.assertEqual(stored(), full)
        visit(8011)
        self.assertEqual(stored(), profile)

    def test_tryvann(self):
        self.ride("Tryvann", 390, 844)

    def test_kongsveien(self):
        self.ride("Kongsveien", 1366, 768)

    def test_dalsnibba(self):
        self.ride("Dalsnibba", 1440, 810)

    def test_trollstigen(self):
        self.ride("Trollstigen", 1366, 768)

    def ride(self, name, width, height):
        context = self.browser.new_context(viewport={"width": width, "height": height})
        self.addCleanup(context.close)
        context.route("**/*", serve)
        context.set_default_timeout(10000)
        page = context.new_page()
        page.goto(ORIGIN)
        game = page.frame_locator("iframe")
        selector = game.locator("#routeSelect")
        expect(selector).to_be_visible()
        selector.select_option(label=name)
        game.locator("#watts").fill("251")
        game.locator('[data-a="start"]').click()
        expect(game.locator("#status strong")).to_have_text(name)
        expect(game.locator("#liveW")).to_have_value("251")
        clock = game.locator("#status > span, #status .alpineHead > span")
        expect(clock).to_have_text(re.compile(r"00:00:(?:0[2-9]|[1-5]\d)"), timeout=15000)
        game.locator("#pause").click()
        expect(game.get_by_role("heading", name="På pause")).to_be_visible()
        finish = game.locator('[data-a="finish"]')
        expect(finish).to_be_enabled()
        paused = game.locator("#panel .big").nth(1).inner_text().strip()
        self.assertRegex(paused, r"^\d{2}:\d{2}:\d{2}$")
        game.locator('[data-a="resume"]').click()
        expect(clock).to_be_visible()
        self.assertGreaterEqual(clock.inner_text().split()[0], paused)
        expect(clock).not_to_contain_text(paused, timeout=10000)
        self.assertGreater(clock.inner_text().split()[0], paused)
        game.locator("#pause").click()
        finish.click()
        entry = game.locator(".rideEntry")
        expect(entry).to_have_count(1)
        expect(entry.locator("b")).to_have_text(name)
        expect(entry).to_contain_text("251 W")
        with page.expect_download() as download:
            entry.get_by_role("button", name="Last ned FIT", exact=True).click()
        activity = download.value
        self.assertTrue(activity.suggested_filename.endswith(".fit"))
        data = activity.path().read_bytes()
        self.assertEqual(data[8:12], b".FIT")
        self.assertEqual(len(data), 16 + int.from_bytes(data[4:8], "little"))
        with page.expect_download() as strava:
            entry.get_by_role("button", name="Last ned FIT for Strava").click()
        self.assertTrue(strava.value.suggested_filename.startswith("DRIV-Strava-"))
        compact = strava.value.path().read_bytes()
        self.assertEqual(compact[8:12], b".FIT")
        self.assertNotEqual(compact, data)
        saved = entry.locator("b, span.fine, strong").all_inner_texts()

        # A new document must recover the entry without the previous JS heap.
        page.close()
        reopened = context.new_page()
        reopened.goto(ORIGIN)
        diary = reopened.frame_locator("iframe")
        diary.get_by_role("button", name="Dagbok").click()
        entries = diary.locator(".rideEntry")
        expect(entries).to_have_count(1)
        self.assertEqual(entries.locator("b, span.fine, strong").all_inner_texts(), saved)
        expect(diary.locator('[data-a^="fit"]')).to_have_count(0)


if __name__ == "__main__":
    unittest.main()
