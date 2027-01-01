"""Verify the public header and symbol inventory before publishing the reference."""

from html.parser import HTMLParser
from pathlib import Path
import sys
import xml.etree.ElementTree as ET


class Reference(HTMLParser):
    """Read the generated fragment identifiers and internal links."""

    def __init__(self):
        super().__init__()
        self.anchors = set()
        self.links = set()

    def handle_starttag(self, tag, attrs):
        attributes = dict(attrs)
        anchor = attributes.get("id")
        if anchor:
            if anchor in self.anchors:
                raise ValueError(f"Duplicate anchor {anchor}")
            self.anchors.add(anchor)
        href = attributes.get("href") or ""
        if href.startswith("#") and len(href) > 1:
            self.links.add(href[1:])


def check(xml, site):
    """Compare the exported compounds to the headers, then match every declaration by ID."""
    public = {path.resolve() for path in Path("Sources").glob("UI*/include/**/*.h")}
    headers = set()
    required = set()
    for entry in ET.parse(xml / "index.xml").findall("compound"):
        if entry.get("kind") not in {"file", "struct", "union"}:
            continue
        identifier = entry.attrib["refid"]
        compound = ET.parse(xml / f"{identifier}.xml").find("compounddef")
        location = Path(compound.find("location").attrib["file"]).resolve()
        if location not in public:
            raise ValueError(f"Unexpected source in public export: {location.name}")
        if entry.get("kind") == "file":
            headers.add(location)
        required.add("c-" + identifier)
        required.update("c-" + member.attrib["refid"] for member in entry.findall("member"))
    if not public or public != headers:
        raise ValueError(f"Missing public headers: {sorted(path.name for path in public - headers)}")

    html = (site / "index.html").read_text(encoding="utf-8")
    page = Reference()
    page.feed(html)
    page.close()
    missing = (required | page.links) - page.anchors
    if missing:
        raise ValueError(f"Missing symbols or link targets: {sorted(missing)}")
    if any(fragment in html for fragment in (str(Path.cwd()), str(xml), "/shared/", "openapi.json")):
        raise ValueError("Unexpected internal path or HTTP contract in the reference")
    print(f"Verified {len(headers)} headers and {len(required) - len(headers)} declarations.")


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
