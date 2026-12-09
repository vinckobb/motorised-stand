"""Render the .dc.html screen designs in Chromium (Playwright)."""
import base64
import json
import pathlib

from playwright.sync_api import sync_playwright

HERE = pathlib.Path(__file__).resolve().parent
DESIGN = HERE / "design"
FONTS = HERE / "fonts"

W, H = 480, 272


def _font_css():
    css = []
    for weight in (400, 500, 600, 700):
        data = base64.b64encode((FONTS / f"barlow-{weight}.ttf").read_bytes()).decode()
        css.append(
            "@font-face{font-family:'Barlow Semi Condensed';font-weight:%d;"
            "src:url(data:font/ttf;base64,%s) format('truetype');}" % (weight, data)
        )
    return "\n".join(css)


def _host_html():
    files = {p.name: p.read_text(encoding="utf-8") for p in DESIGN.glob("*.dc.html")}
    return (
        "<!doctype html><html><head><meta charset='utf-8'><style>"
        + _font_css()
        + "html,body{margin:0;padding:0;background:#0E1216}"
        "a{color:#F5A524;text-decoration:none}button{font-family:inherit;padding:0}"
        "#dc-root{width:%dpx;height:%dpx;overflow:hidden;position:relative}"
        "</style></head><body><script>window.DC_FILES=" % (W, H)
        + json.dumps(files).replace("</", "<\\/")
        + ";</script><script>"
        + (HERE / "render.js").read_text(encoding="utf-8")
        + "</script></body></html>"
    )


class Renderer:
    def __enter__(self):
        self._pw = sync_playwright().start()
        self._browser = self._pw.chromium.launch()
        self.page = self._browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=1)
        self.page.set_content(_host_html())
        self.page.evaluate("document.fonts.ready")
        return self

    def __exit__(self, *exc):
        self._browser.close()
        self._pw.stop()

    def render(self, file, props=None, state=None, css=""):
        """Render a design file; css is extra CSS applied on top (to hide parts)."""
        self.page.evaluate(
            "([f, p, s, css]) => { dcRender(f, p, s);"
            " let st = document.getElementById('dw-extra');"
            " if (!st) { st = document.createElement('style'); st.id = 'dw-extra'; document.head.appendChild(st); }"
            " st.textContent = css; }",
            [file, props or {}, state or {}, css],
        )
        self.page.evaluate("document.fonts.ready")

    def rect(self, selector, nth=0):
        """Bounding box (x, y, w, h) of an element, in screen pixels."""
        box = self.page.locator(selector).nth(nth).bounding_box()
        if box is None:
            raise RuntimeError(f"not visible: {selector}")
        return box

    def count(self, selector):
        return self.page.locator(selector).count()

    def screenshot(self, path=None):
        return self.page.screenshot(path=path, clip={"x": 0, "y": 0, "width": W, "height": H})

    def screenshot_region(self, rect):
        """PIL image of an integer (x, y, w, h) region of the screen."""
        from PIL import Image
        import io
        x, y, w, h = rect
        png = self.page.screenshot(clip={"x": x, "y": y, "width": w, "height": h})
        return Image.open(io.BytesIO(png)).convert("RGB")
