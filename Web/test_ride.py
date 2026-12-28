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

    def test_tryvann(self):
        self.ride("Tryvann", 390, 844)

    def test_kongsveien(self):
        self.ride("Kongsveien", 1366, 768)

    def test_monte_solerna(self):
        self.ride("Monte Solerna", 1440, 810)

    def ride(self, name, width, height):
        context = self.browser.new_context(viewport={"width": width, "height": height})
        self.addCleanup(context.close)
        context.route("**/*", serve)
        context.set_default_timeout(10000)
        page = context.new_page()
        page.goto(ORIGIN)
        game = page.frame_locator("iframe")
        title = game.locator(".routeTitle h1")
        expect(title).to_be_visible()
        seen = set()
        while (current := title.inner_text()) != name:
            self.assertNotIn(current, seen, f"Route not found: {name}")
            seen.add(current)
            game.locator('[data-a="next"]').click()
        game.locator("#watts").fill("251")
        game.locator('[data-a="start"]').click()
        expect(game.locator("#status strong")).to_have_text(name)
        expect(game.locator("#liveW")).to_have_value("251")
        clock = game.locator("#status span")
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
        saved = entry.inner_text()

        # A new document must recover the entry without the previous JS heap.
        page.close()
        reopened = context.new_page()
        reopened.goto(ORIGIN)
        diary = reopened.frame_locator("iframe")
        diary.get_by_role("button", name="Dagbok").click()
        entries = diary.locator(".rideEntry")
        expect(entries).to_have_count(1)
        self.assertEqual(entries.inner_text(), saved)


if __name__ == "__main__":
    unittest.main()
