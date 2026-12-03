#!/usr/bin/env python3
"""Execute the offline gallery in Chromium and retain scoped UI evidence."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path


def main() -> None:
    from playwright.sync_api import sync_playwright
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gallery",type=Path,required=True)
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args()
    gallery,output=args.gallery.resolve(),args.out.resolve()
    output.mkdir(parents=True,exist_ok=True)
    manifest=json.loads((gallery/"manifest.json").read_text(encoding="utf-8"))
    receipt={"schema":1,"evidence":"offline-gallery-browser-execution","pass":False,
             "source":manifest["source"],"source_dirty":manifest["source_dirty"],"physical_cyd":"NOT-RUN"}
    errors=[]
    try:
        with sync_playwright() as api:
            browser=api.chromium.launch(headless=True)
            receipt["browser_version"]=browser.version
            context=browser.new_context(viewport={"width":1440,"height":1050},reduced_motion="reduce")
            page=context.new_page()
            page.on("pageerror",lambda error:errors.append(str(error)))
            # The gallery must work from the extracted ZIP, without a server.
            page.goto((gallery/"index.html").as_uri(),wait_until="load")
            assert page.locator("section").count()==len(manifest["scenes"])
            assert page.locator("nav a").count()==len(manifest["scenes"])
            page.locator("img").evaluate_all("images => images.forEach(image => image.loading = 'eager')")
            page.wait_for_function("Array.from(document.images).every(image => image.complete && image.naturalWidth > 0)")
            assert page.locator("section").evaluate_all("sections => sections.every(section => section.querySelectorAll('p')[1].textContent.trim().length > 0)")
            assert page.locator("#motion").inner_text()=="Show motion previews"
            assert page.locator("#motion").get_attribute("aria-pressed")=="false"
            assert page.locator("img.motion").evaluate_all("images => images.every(image => image.getAttribute('src') === image.dataset.still)")
            page.screenshot(path=str(output/"gallery-desktop.png"))
            page.locator("#motion").click()
            assert page.locator("#motion").inner_text()=="Show reference stills"
            assert page.locator("#motion").get_attribute("aria-pressed")=="true"
            page.wait_for_function("Array.from(document.querySelectorAll('img.motion')).every(image => image.complete && image.naturalWidth > 0 && image.getAttribute('src') === image.dataset.motion)")
            page.locator("#motion").click()
            page.set_viewport_size({"width":390,"height":900})
            assert page.evaluate("document.documentElement.scrollWidth <= window.innerWidth")
            first_preview=page.locator("section img").first.bounding_box()
            assert first_preview is not None and first_preview["y"] < 750
            page.screenshot(path=str(output/"gallery-mobile.png"))
            assert not errors,errors
            receipt.update({"pass":True,"scenes":len(manifest["scenes"]),"offline_images_loaded":True,
                            "reduced_motion_default":"stills","motion_toggle":"PASS","mobile_overflow":False,
                            "mobile_first_preview_top":first_preview["y"],"javascript_errors":errors})
            browser.close()
        receipt["files"]={name:{"sha256":hashlib.sha256((output/name).read_bytes()).hexdigest(),
                                "bytes":(output/name).stat().st_size}
                          for name in ("gallery-desktop.png","gallery-mobile.png")}
    except Exception as error:
        receipt.update(error=repr(error),javascript_errors=errors)
        raise
    finally:
        (output/"gallery-browser.json").write_text(json.dumps(receipt,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({"pass":True,"source":receipt["source"],"scenes":receipt["scenes"],"physical_cyd":"NOT-RUN"}))


if __name__ == "__main__": main()
