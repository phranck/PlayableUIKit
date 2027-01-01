#!/usr/bin/env python3
"""Builds the dot patterns of the displays from the drawn letters beside this file.

Each lettering is drawn in a file of its own: small.txt, tiny.txt, and names.txt for the large letters of a name. Letters of a name with
marks are put together here, so every mark is drawn once. A mark that would leave the rows of a line, or a letter whose rows differ in
width, ends the script.

Run from anywhere: python3 build.py [folder for the results]
It needs nothing but Python 3.
"""
import os
import sys
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
RESULT = os.path.join(HERE, "..", "Sources", "UIDisplays")

# Rows a pattern has room for, and how many of them a name has above the line of its letters: DISPLAY_NAME_ROWS and
# DISPLAY_NAME_BASE in letters.h
ROWS, BASE = 20, 15
# Rows above that line in the small and the tiny lettering
SMALL_BASE = 7
# Columns of every small letter, of a tiny blank, and the empty ones behind a letter of both
SMALL_CELL, TINY_BLANK, SMALL_GAP = 5, 3, 1
# Greatest number of columns of a letter, because a row is a number with 16 bits
WIDEST = 16
# Height of small letters without the parts that reach above them
SMALL = 10
# Upper row of a mark above a small letter, and of a ring, which is a row taller
MARK, RING = SMALL + 3, SMALL + 4
# Upper row of a mark that belongs to the letter, and of one below it
ATTACHED, BELOW = 0, -1
# Upper row of the apostrophe beside a tall letter
CAPITAL = 13
# Empty columns behind a letter, and behind one that is open on its right side
GAP, OPEN_GAP, OPEN = 2, 1, "EFL"
# Columns of a blank with its gap
BLANK = 5

MARKS = {
    "\u0300": "grave", "\u0301": "acute", "\u0302": "circumflex", "\u0303": "tilde", "\u0304": "macron", "\u0306": "breve",
    "\u0307": "dot", "\u0308": "diaeresis", "\u0309": "hook", "\u030A": "ring", "\u030B": "double-acute", "\u030C": "caron",
    "\u031B": "horn", "\u0323": "low-dot", "\u0326": "low-comma", "\u0327": "cedilla", "\u0328": "ogonek",
}
# Letters whose marks look different from what Unicode calls them: Latvian writes commas, Czech and Slovak an apostrophe
OTHER_MARKS = {**dict.fromkeys("ĢĶķĻļŅņŖŗ", "low-comma"), "ģ": "turned-comma", **dict.fromkeys("ďťľĽ", "apostrophe")}
ATTACHED_MARKS = ("cedilla", "ogonek")
# The ring stands directly on these capitals, because no row is left between them
TOUCHED = "ÅŮ"
# First column of a mark below a letter whose tail takes the place under its middle
BESIDE_TAIL = {"y": 5}
# Letters with a horn are drawn whole. The number is the width without the horn, over which further marks stand
HORNS = {"O": ("Ơ", 7), "o": ("ơ", 7), "U": ("Ư", 7), "u": ("ư", 6)}
# Letters that lose their dot under a mark, with the first column of the stem the mark stands over
DOTLESS = {"i": ("ı", 0), "j": ("ȷ", 2)}


def rows_of(words):
    """The rows of a pattern, with `row*n` written out."""
    rows = []
    for word in words:
        row, _, times = word.partition("*")
        rows += [row] * int(times or 1)
    if len({len(row) for row in rows}) != 1:
        sys.exit(f"error: The rows of {' '.join(words)} differ in width.")
    return rows


def sign_of(word):
    """A sign, which may be written as its code."""
    return chr(int(word[2:], 16)) if word.startswith("U+") else word


def dots_of(rows, left, top):
    """The lit dots of a pattern as pairs of column and row, with its upper left corner at a place."""
    return {(left + column, top - down) for down, row in enumerate(rows) for column, sign in enumerate(row) if sign == "#"}


def width_of(dots):
    """Columns from the first one to the last lit one."""
    return max(column for column, _ in dots) + 1


def height_of(dots):
    """The highest lit row."""
    return max(row for _, row in dots)


def touches(dots, others):
    """Whether a dot lies on one of the others or directly beside it, also across a corner."""
    return any((column + right, row + up) in others for column, row in dots for right in (-1, 0, 1) for up in (-1, 0, 1))


def is_open(sign):
    """Whether the right side of a letter is open. A mark above or below changes nothing about it, an apostrophe closes it."""
    return unicodedata.normalize("NFD", sign)[0] in OPEN and OTHER_MARKS.get(sign) != "apostrophe"


def shortened(dots):
    """A tall letter without the uppermost row that repeats the one below it, so that a mark has its place."""
    rows = {}
    for column, row in dots:
        rows.setdefault(row, set()).add(column)
    cut = next(row for row in range(max(rows) - 2, 1, -1) if rows[row] == rows[row - 1])
    return {(column, row - 1 if row > cut else row) for column, row in dots if row != cut}


class Lettering:
    """The drawn letters of one file."""

    def __init__(self, path):
        """Reads the file."""
        self.drawn, self.marks, self.composed, self.pairs, self.same = {}, {}, "", {}, {}
        part = ""
        with open(path, encoding="utf-8") as file:
            for line in file.read().splitlines():
                if not line or line.startswith("#"):
                    continue
                if line[1:-1] in ("drawn", "marks", "composed", "pairs", "same"):
                    part = line[1:-1]
                    continue
                word, *rest = line.split(" ")
                if part == "drawn":
                    self.drawn[sign_of(word)] = dots_of(rows_of(rest[1:]), 0, int(rest[0]))
                elif part == "marks":
                    self.marks[word] = [rows_of(half.split()) for half in " ".join(rest).split("|")]
                elif part == "composed":
                    self.composed += line
                else:
                    (self.pairs if part == "pairs" else self.same)[sign_of(word)] = sign_of(rest[0])

    def mark(self, name, columns):
        """The pattern of a mark for a letter of a width: the second one, where there is one, fits an odd width."""
        patterns = self.marks[name]
        return patterns[-1] if columns % 2 else patterns[0]

    def compose(self, letter):
        """The dots of a letter with marks."""
        base, *found = unicodedata.normalize("NFD", letter)
        names = [OTHER_MARKS[letter]] if letter in OTHER_MARKS else [MARKS[mark] for mark in found]
        above = [name for name in names if not name.startswith("low") and name not in (*ATTACHED_MARKS, "apostrophe", "horn")]
        first, columns = 0, None
        if "horn" in names:
            names.remove("horn")
            base, columns = HORNS[base]
        elif above and base in DOTLESS:
            base, first = DOTLESS[base]
        dots = self.drawn[base]
        columns = (columns or width_of(dots)) - first
        tall = height_of(dots) > SMALL + 1
        if above and tall:
            dots = shortened(dots)
        if len(above) == 2:
            # Vietnamese has two marks on a letter. The second one stands to the right of the first
            left, right = (self.marks["small-" + name][0] for name in above)
            rows = [one + "." + other for one, other in zip(left, right)]
            dots = dots | dots_of(rows, first + (columns - len(rows[0]) + 1) // 2, BASE if tall else MARK)
            names = [name for name in names if name not in above]
        for name in names:
            rows = self.mark(name, columns)
            spare = columns - len(rows[0])
            left, top = first + spare // 2, BASE if tall else RING if name == "ring" else MARK
            if spare % 2 and name in ("acute", "double-acute", "hook"):
                left += 1
            if name in ATTACHED_MARKS:
                top = ATTACHED
                if name == "ogonek":
                    left = first + spare
            elif name.startswith("low"):
                top = BELOW
                left = BESIDE_TAIL.get(base, left)
            elif name == "apostrophe":
                # Beside a stem, and over the foot of an L
                left, top = width_of(dots) + (-2 if base == "L" else 1), CAPITAL
            lit = dots_of(rows, left, top)
            if letter not in TOUCHED and name not in ATTACHED_MARKS and touches(lit, dots):
                sys.exit(f"error: The {name} of {letter} touches it.")
            dots = dots | lit
        begin = min(column for column, _ in dots)
        return {(column - begin, row) for column, row in dots}

    def letters(self):
        """Every sign with its dots."""
        letters = dict(self.drawn)
        letters.update((letter, self.compose(letter)) for letter in self.composed)
        for sign, (one, other) in self.pairs.items():
            begin = width_of(letters[one]) + GAP
            letters[sign] = letters[one] | {(begin + column, row) for column, row in letters[other]}
        letters.update((sign, letters[other]) for sign, other in self.same.items())
        return letters


class Face:
    """One lettering of the displays and the file its letters go to."""

    def __init__(self, name, brief, base, letters):
        """Takes the name of the source and of the result, what the result is, the rows above the line of the letters, and the letters."""
        self.name, self.brief, self.base, self.letters = name, brief, base, letters

    def write(self, folder):
        """Writes the patterns as C, in the order of their codes."""
        lines = []
        for sign, (dots, columns, advance) in sorted(self.letters.items()):
            rows = [0] * ROWS
            for column, row in dots:
                if not 0 <= self.base - row < ROWS or column >= min(columns, WIDEST):
                    sys.exit(f"error: {sign} in {self.name} reaches beyond its line.")
                rows[self.base - row] |= 1 << column
            pattern = ", ".join(f"0x{row:04X}" for row in rows)
            lines.append(f"    {{0x{ord(sign):04X}, {columns}, {advance}, {{{pattern}}}}},")
        guard = f"DISPLAYS_{self.name.upper()}_H"
        with open(os.path.join(folder, f"{self.name}.h"), "w", encoding="utf-8") as file:
            file.write(f"/**\n * @file {self.name}.h\n * @brief {self.brief} Letterings/build.py writes this file from "
                       f"Letterings/{self.name}.txt.\n */\n#ifndef {guard}\n#define {guard}\n\n#include \"letters.h\"\n\n"
                       "/** @brief The letters in the order of their codes. */\n"
                       f"static const display_letter {self.name.upper()}[] = {{\n" + "\n".join(lines) + "\n};\n\n#endif\n")
        print(f"{len(lines)} letters in {self.name}")


def source_of(name):
    """The drawn letters of a file beside this one."""
    return Lettering(os.path.join(HERE, f"{name}.txt"))


def small_letters():
    """The small letters, each in a cell of the same width."""
    letters = {sign: (dots, SMALL_CELL, SMALL_CELL + SMALL_GAP) for sign, dots in source_of("small").letters().items()}
    return {**letters, " ": (set(), SMALL_CELL, SMALL_CELL + SMALL_GAP)}


def tiny_letters():
    """The tiny letters, each as wide as its dots."""
    letters = {sign: (dots, width_of(dots), width_of(dots) + SMALL_GAP) for sign, dots in source_of("tiny").letters().items()}
    return {**letters, " ": (set(), TINY_BLANK, TINY_BLANK + SMALL_GAP)}


def name_letters():
    """The large letters, with their marks put together."""
    letters = {sign: (dots, width_of(dots), width_of(dots) + (OPEN_GAP if is_open(sign) else GAP))
               for sign, dots in source_of("names").letters().items()}
    return {**letters, **dict.fromkeys((" ", "\u00A0"), (set(), 0, BLANK))}


if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else RESULT
    Face("small", "The small letters.", SMALL_BASE, small_letters()).write(target)
    Face("tiny", "The tiny letters.", SMALL_BASE, tiny_letters()).write(target)
    Face("names", "The large letters of a name.", BASE, name_letters()).write(target)
