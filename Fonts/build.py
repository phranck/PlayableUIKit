#!/usr/bin/env python3
"""Builds the bundled fonts of the books from the open originals of Google Fonts.

Every font becomes one fixed weight, keeps only the characters books need and gets a neutral name,
because the license of some of them reserves the original one for the unchanged file.

Run from this folder: uv run --with fonttools python3 build.py <folder with the originals> [<name of a font>...]
The originals are the files of https://github.com/google/fonts named in FONTS and TITLES, in any folder below the given one.
With names it builds only these fonts. The script also lists the copyright lines of all fonts in Licenses/OFL.txt and
Licenses/Apache-2.0.txt.

The font of the captions on the player is built on its own from InterTight-Medium.ttf of https://github.com/rsms/inter-tight:
uv run --with fonttools python3 build.py --captions <that file>
"""
import glob
import os
import sys

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

RESOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Sources", "LWBooks", "Assets")
OFL = os.path.join(RESOURCES, "Licenses", "OFL.txt")
APACHE = os.path.join(RESOURCES, "Licenses", "Apache-2.0.txt")
CAPTIONS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Captions", "InterTight-Medium.ttf")

# What stands between the copyright lines and the text of a license, and where that text begins
LICENSE_TEXTS = {
    OFL: ("This Font Software is licensed under the SIL Open Font License, Version 1.1.\n"
          "This license is copied below, and is also available with a FAQ at:\nhttps://openfontlicense.org\n\n\n",
          "-" * 59 + "\nSIL OPEN FONT LICENSE"),
    APACHE: ("These fonts are licensed under the Apache License, Version 2.0. The files are changed: they have fewer characters\n"
             "and a name of their own. This license is copied below.\n\n\n", " " * 33 + "Apache License"),
}
# Every other font is under the OFL
UNDER_APACHE = {"luckiest", "worn-typewriter"}

# Keep asset paths stable when a filename contains a word from its Reserved Font Name.
FAMILY_NAMES = {
    "brush-script": "brush-letter",
    "fat-slab": "fat-type",
    "lively-script": "lively-letter",
    "lora": "leaf",
    "playfair": "headline",
    "soft-round": "soft-curve",
    "source-serif": "reader-serif",
}


def span(*pairs):
    """All code points of several inclusive ranges."""
    return {c for a, b in pairs for c in range(a, b + 1)}


def encoded(codec, first, last):
    """Characters of an East Asian character set whose first byte lies in a range."""
    found = set()
    for a in range(first, last + 1):
        for b in range(0x40, 0xFF):
            try:
                text = bytes([a, b]).decode(codec)
            except UnicodeDecodeError:
                continue
            if len(text) == 1:
                found.add(ord(text))
    return found


LATIN = span((0x20, 0x7E), (0xA0, 0x17F), (0x192, 0x192), (0x1A0, 0x1A1), (0x1AF, 0x1B0), (0x1CD, 0x1DC), (0x1E6, 0x1E7),
             (0x1FA, 0x1FF), (0x218, 0x21B), (0x1E00, 0x1EFF), (0x2010, 0x2015), (0x2018, 0x201E), (0x2020, 0x2022),
             (0x2026, 0x2026), (0x2030, 0x2030), (0x2032, 0x2033), (0x2039, 0x203A), (0x2044, 0x2044), (0x20AC, 0x20AC),
             (0x2116, 0x2116), (0x2122, 0x2122), (0x2212, 0x2212), (0x2190, 0x2193), (0x221E, 0x221E), (0x2248, 0x2248),
             (0x2260, 0x2260), (0x2264, 0x2265))
GREEK_CYRILLIC = span((0x370, 0x52F), (0x1F00, 0x1FFF))
CAPITALS = span((0x20, 0x20), (0x23, 0x26), (0x30, 0x39), (0x40, 0x5A), (0xC0, 0xDF), (0x391, 0x3A9), (0x400, 0x42F)) | {
    c for c in LATIN if chr(c).isupper()}
HAN = (span((0x3000, 0x30FF), (0xFF01, 0xFFEF)) | encoded("gb2312", 0xB0, 0xD7) | encoded("euc_jp", 0xB0, 0xCF)
       | encoded("big5", 0xA4, 0xC6))
HANGUL = encoded("euc_kr", 0xB0, 0xC8)

# File in the package, original, fixed axes, characters
FONTS = [
    ("source-serif", "SourceSerif4[opsz,wght].ttf", {"wght": 600, "opsz": 24}, LATIN | GREEK_CYRILLIC),
    ("gelasio", "Gelasio[wght].ttf", {"wght": 700}, LATIN),
    ("baskervville", "Baskervville[wght].ttf", {"wght": 700}, LATIN),
    ("vollkorn", "Vollkorn[wght].ttf", {"wght": 650}, LATIN),
    ("garamond", "EBGaramond[wght].ttf", {"wght": 700}, LATIN),
    ("lora", "Lora[wght].ttf", {"wght": 700}, LATIN),
    ("playfair", "PlayfairDisplay[wght].ttf", {"wght": 600}, LATIN),
    ("inter", "Inter[opsz,wght].ttf", {"wght": 700, "opsz": 28}, LATIN | GREEK_CYRILLIC),
    ("figtree", "Figtree[wght].ttf", {"wght": 740}, LATIN),
    ("jost", "Jost[wght].ttf", {"wght": 700}, LATIN),
    ("cabin", "Cabin[wdth,wght].ttf", {"wght": 700, "wdth": 100}, LATIN),
    ("ysabeau", "Ysabeau[wght].ttf", {"wght": 750}, LATIN),
    ("arimo", "Arimo[wght].ttf", {"wght": 700}, LATIN),
    ("nunito", "Nunito[wght].ttf", {"wght": 800}, LATIN),
    ("rounded", "MPLUSRounded1c-ExtraBold.ttf", {}, LATIN),
    ("jetbrains-mono", "JetBrainsMono[wght].ttf", {"wght": 650}, LATIN),
    ("bitter", "Bitter[wght].ttf", {"wght": 650}, LATIN),
    ("courier-prime", "CourierPrime-Bold.ttf", {}, LATIN),
    ("italic", "SourceSerif4-Italic[opsz,wght].ttf", {"wght": 600, "opsz": 24}, LATIN),
    ("fat-slab", "AlfaSlabOne-Regular.ttf", {}, LATIN),
    ("poppins", "Poppins-Bold.ttf", {}, LATIN),
    ("archivo-black", "ArchivoBlack-Regular.ttf", {}, LATIN),
    ("barlow-bold", "BarlowCondensed-Bold.ttf", {}, LATIN),
    ("barlow-medium", "BarlowCondensed-Medium.ttf", {}, LATIN),
    ("humanist", "Lato-Black.ttf", {}, LATIN),
    ("heavy-round", "PaytoneOne-Regular.ttf", {}, LATIN),
    ("narrow", "PathwayGothicOne-Regular.ttf", {}, LATIN),
    ("bebas", "BebasNeue-Regular.ttf", {}, LATIN),
    ("pixel", "PressStart2P-Regular.ttf", {}, LATIN),
    ("bangers", "Bangers-Regular.ttf", {}, LATIN),
    ("fjalla", "FjallaOne-Regular.ttf", {}, LATIN),
    ("chunky", "TitanOne-Regular.ttf", {}, LATIN),
    ("initial-serif", "SourceSerif4[opsz,wght].ttf", {"wght": 900, "opsz": 60}, CAPITALS),
    ("initial-sans", "Figtree[wght].ttf", {"wght": 900}, CAPITALS),
    ("text", "Figtree[wght].ttf", {"wght": 400}, LATIN),
    ("text-more", "Inter[opsz,wght].ttf", {"wght": 400, "opsz": 14}, LATIN | GREEK_CYRILLIC),
    ("han", "NotoSansSC[wght].ttf", {"wght": 600}, HAN),
    ("hangul", "NotoSansKR[wght].ttf", {"wght": 600}, HANGUL),
]

# Fonts that only a title in the look of its cover has. Letters they lack come from the font of the binding.
# A name may hold no word that the license of its font reserves.
# `more_titles` in Sources/UIBooks/assets.c gives them their numbers. The tests of the kit open every file it names.
TITLE_LATIN = span((0x20, 0x7E), (0xA0, 0x24F), (0x2013, 0x2014), (0x2018, 0x201E), (0x2026, 0x2026), (0x20AC, 0x20AC), (0x2122, 0x2122))
TITLES = [
    ("asap-bold", "Asap[wdth,wght].ttf", {"wght": 700, "wdth": 100}),
    ("archivo-narrow", "ArchivoNarrow[wght].ttf", {"wght": 700}),
    ("afacad-heavy", "AfacadFlux[slnt,wght].ttf", {"slnt": 0, "wght": 800}),
    ("montserrat", "Montserrat[wght].ttf", {"wght": 700}),
    ("hanuman", "Hanuman[wght].ttf", {"wght": 800}),
    ("red-hat", "RedHatDisplay[wght].ttf", {"wght": 800}),
    ("barlow-black", "BarlowCondensed-Black.ttf", {}),
    ("fredoka", "Fredoka[wdth,wght].ttf", {"wght": 700, "wdth": 100}),
    ("asap-narrow", "Asap[wdth,wght].ttf", {"wght": 700, "wdth": 87.5}),
    ("google-narrow", "GoogleSansFlex[ROND,opsz,slnt,wdth,wght].ttf", {"opsz": 144, "wdth": 25, "wght": 500, "ROND": 0, "slnt": 0}),
    ("grotesk-narrow", "MonaSans[wdth,wght].ttf", {"wdth": 75, "wght": 800}),
    ("golos", "GolosText[wght].ttf", {"wght": 800}),
    ("clean-sans", "MavenProVFBeta.ttf", {"wght": 700}),
    ("chiron", "ChironHeiHK[wght].ttf", {"wght": 400}),
    ("titillium", "TitilliumWeb-Black.ttf", {}),
    ("alegreya-small", "AlegreyaSC-Black.ttf", {}),
    ("office-sans", "Carlito-Bold.ttf", {}),
    ("mulish", "Mulish[wght].ttf", {"wght": 900}),
    ("square-narrow", "SairaCondensed-SemiBold.ttf", {}),
    ("zilla", "ZillaSlab-SemiBold.ttf", {}),
    ("barlow-wide", "Barlow-Bold.ttf", {}),
    ("machine-mono", "IBMPlexMono-Bold.ttf", {}),
    ("old-serif", "TaiHeritagePro-Regular.ttf", {}),
    ("finlandica", "FinlandicaHeadline[wght].ttf", {"wght": 700}),
    ("luckiest", "LuckiestGuy-Regular.ttf", {}),
    ("barlow-half", "BarlowSemiCondensed-Black.ttf", {}),
    ("cal", "CalSans[GEOM,SHRP,opsz,wght].ttf", {"opsz": 48, "GEOM": 0, "wght": 600, "SHRP": 0}),
    ("rasa", "Rasa[wght].ttf", {"wght": 400}),
    ("soft-round", "VarelaRound-Regular.ttf", {}),
    ("archivo-wide", "Archivo[wdth,wght].ttf", {"wght": 500, "wdth": 112.5}),
    ("exo-italic", "Exo2-Italic[wght].ttf", {"wght": 400}),
    ("inria", "InriaSans-Bold.ttf", {}),
    ("humanist-heavy", "Lato-ExtraBold.ttf", {}),
    ("gothic-slanted", "ScienceGothic[CTRS,slnt,wdth,wght].ttf", {"CTRS": 0, "slnt": -10, "wdth": 50, "wght": 600}),
    ("texturina-italic", "Texturina-Italic[opsz,wght].ttf", {"wght": 800, "opsz": 72}),
    ("anybody-narrow", "Anybody[wdth,wght].ttf", {"wdth": 50, "wght": 500}),
    ("cabin-narrow", "Cabin[wdth,wght].ttf", {"wght": 600, "wdth": 87.5}),
    ("roboto-display", "RobotoFlex[GRAD,opsz,slnt,wdth,wght].ttf", {"opsz": 144, "wght": 500, "GRAD": 0, "wdth": 100, "slnt": 0}),
    ("rubik-one", "RubikOne-Regular.ttf", {}),
    ("anybody", "Anybody[wdth,wght].ttf", {"wdth": 100, "wght": 700}),
    ("crimson", "CrimsonText-SemiBold.ttf", {}),
    ("atkinson", "AtkinsonHyperlegibleNext[wght].ttf", {"wght": 400}),
    ("inconsolata", "Inconsolata[wdth,wght].ttf", {"wght": 500, "wdth": 100}),
    ("grotesk-italic", "MonaSans-Italic[wdth,wght].ttf", {"wdth": 75, "wght": 700}),
    ("georama-narrow", "Georama[wdth,wght].ttf", {"wdth": 62.5, "wght": 700}),
    ("battambang", "Battambang-Regular.ttf", {}),
    ("anek-wide", "AnekBangla[wdth,wght].ttf", {"wght": 600, "wdth": 125}),
    ("worn-typewriter", "SpecialElite-Regular.ttf", {}),
    ("comic", "ComicRelief-Bold.ttf", {}),
    ("style-script", "StyleScript-Regular.ttf", {}),
    ("retro-script", "GrandHotel-Regular.ttf", {}),
    ("carattere", "Carattere-Regular.ttf", {}),
    ("ribbon-script", "Niconne-Regular.ttf", {}),
    ("great-vibes", "GreatVibes-Regular.ttf", {}),
    ("pacifico", "Pacifico-Regular.ttf", {}),
    ("bold-script", "Lobster-Regular.ttf", {}),
    ("caveat", "Caveat[wght].ttf", {"wght": 700}),
    ("lively-script", "DancingScript[wght].ttf", {"wght": 700}),
    ("brush-script", "KaushanScript-Regular.ttf", {}),
]


def flatten_kerning(font):
    """Unpacks extension lookups, which stb_truetype does not read."""
    lookups = font["GPOS"].table.LookupList.Lookup if "GPOS" in font and font["GPOS"].table.LookupList else []
    for lookup in lookups:
        if lookup.LookupType == 9:
            lookup.SubTable = [t.ExtSubTable for t in lookup.SubTable]
            lookup.LookupType = lookup.SubTable[0].LookupType


def cut(font, characters, names):
    """Keeps only some characters of a font with their kerning, and the entries of its name table with these numbers."""
    options = subset.Options(layout_features=["kern"], hinting=False, name_IDs=names, notdef_outline=False,
                             glyph_names=False, drop_tables=["STAT", "DSIG", "MVAR", "HVAR", "GDEF", "GSUB", "vhea", "vmtx", "BASE", "VORG"])
    cutter = subset.Subsetter(options)
    cutter.populate(unicodes=characters)
    cutter.subset(font)
    flatten_kerning(font)


def write(font, path):
    """Saves a font. The same input always gives the same file."""
    font["head"].modified = font["head"].created
    font.recalcTimestamp = False
    font.save(path)


def set_book_names(font, name):
    """Names the subset without changing the original copyright or license."""
    family = FAMILY_NAMES.get(name, name)
    for name_id, text in ((1, "Book " + family), (2, "Regular"), (4, "Book " + family), (6, "Book-" + family)):
        font["name"].setName(text, name_id, 3, 1, 0x409)


def build(name, source, axes, characters):
    """Writes one font of the package."""
    font = TTFont(source)
    if axes:
        # An axis nobody names stays at its default, or the file would keep it with all its data
        usual = {axis.axisTag: axis.defaultValue for axis in font["fvar"].axes}
        font = instancer.instantiateVariableFont(font, usual | axes)
    cut(font, characters, [0, 13, 14])
    set_book_names(font, name)
    path = os.path.join(RESOURCES, name + ".ttf")
    write(font, path)
    print(f"{name:16} {os.path.getsize(path):9} bytes {len(font.getBestCmap()):6} characters")


def build_captions(source):
    """Writes the font of the captions on the player. Its license reserves no name, so it keeps its own."""
    font = TTFont(source)
    cut(font, LATIN, [0, 1, 2, 4, 6, 13, 14, 16, 17])
    write(font, CAPTIONS)


def credit():
    """Writes the copyright line of every font above the license text it shares with others."""
    owners = {OFL: {}, APACHE: {}}
    for path in sorted(glob.glob(os.path.join(RESOURCES, "*.ttf"))):
        name = os.path.basename(path)
        lines = owners[APACHE if name.removesuffix(".ttf") in UNDER_APACHE else OFL]
        lines.setdefault(TTFont(path)["name"].getDebugName(0), []).append(name)
    for license_file, lines in owners.items():
        introduction, first_line = LICENSE_TEXTS[license_file]
        with open(license_file, encoding="utf-8") as file:
            text = file.read()
        with open(license_file, "w", encoding="utf-8") as file:
            file.write("".join(f"{', '.join(names)}\n{line}\n\n" for line, names in lines.items()))
            file.write(introduction + text[text.index(first_line):])


if __name__ == "__main__":
    if sys.argv[1] == "--captions":
        build_captions(sys.argv[2])
        sys.exit()
    originals = {name: os.path.join(place, name) for place, _, names in os.walk(sys.argv[1]) for name in names if name.endswith(".ttf")}
    wanted = sys.argv[2:]
    for entry in FONTS + [(*title, TITLE_LATIN) for title in TITLES]:
        if not wanted or entry[0] in wanted:
            build(entry[0], originals[entry[1]], entry[2], entry[3])
    credit()
