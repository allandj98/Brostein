"""Copy one signing-time public client configuration. Never log its contents."""
import json
import os
from pathlib import Path
import re
import sys


def install(resources, env):
    test = env.get("BROSTEIN_TEST_ACCOUNT")
    site = env.get("BROSTEIN_WEBSITE_CLIENT")
    if not (test or site):
        print("Guest build. No account client configured.")
        return
    if test and site:
        raise ValueError("Select exactly one account environment")
    config = Path(test or site).resolve(strict=True)
    repo = Path(__file__).resolve().parents[2]
    if config.is_relative_to(repo) or config.stat().st_size > 4096:
        raise ValueError("Account client file must be outside the checkout")
    source = json.loads(config.read_bytes())
    if (not isinstance(source, dict) or set(source) != {"url", "publishable"} or
            not all(isinstance(item, str) for item in source.values()) or
            not re.fullmatch(r"https://[a-z0-9.-]+", source["url"]) or
            not re.fullmatch(r"sb_publishable_[A-Za-z0-9_-]{12,256}", source["publishable"])):
        raise ValueError("Expected HTTPS origin and public client identifier")
    # Site login never activates the beta-only RPCs.
    site_origin = re.search(r'static let origin = "([^"]+)"', (repo / "MacRide/Account.swift").read_text())[1]
    if (test and ("-prod." in source["url"] or site_origin == source["url"])) or (site and source["url"] != site_origin):
        raise ValueError("Wrong login environment")
    target = resources / ("TestBackend.json" if test else "WebsiteClient.json")
    with target.open("x", encoding="utf-8") as stream:
        json.dump(source, stream, separators=(",", ":"))


if __name__ == "__main__":
    install(Path(sys.argv[1]), os.environ)
