#!/usr/bin/env python3
"""Writes the two small fonts of ci/truetype_test.c (needs fonttools). They are
drawn here, so they carry nobody else's licence.

    python3 ci/make_fonts.py    # writes ci/fonts/*.ttf

Both have A, V and an accented A made of A and a mark (a composite glyph).
kern-gpos.ttf kerns through GPOS alone, as recent fonts do: A V by -80 (a pair of
glyphs), V A by -60 (a pair of classes). kern-table.ttf kerns A V by -70 through
the old `kern` table alone. The glyphs come last in the files, V last of them:
a parser that reads past the end of V reads past the end of the file.
"""
import io
from pathlib import Path

from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont, newTable, reorderFontTables
from fontTools.ttLib.tables._k_e_r_n import KernTable_format_0

OUT = Path(__file__).resolve().parent / "fonts"
ORDER = [".notdef", "A", "acute", "Aacute", "V"]
FEATURE = """
languagesystem DFLT dflt;
@left = [V];
@right = [A Aacute];
feature kern {
    pos A V -80;
    pos @left @right -60;
} kern;
"""


def outline(*contours):
    pen = TTGlyphPen(None)
    for first, *rest in contours:
        pen.moveTo(first)
        for point in rest:
            # Two points: the off-curve one, then the on-curve one.
            pen.qCurveTo(*point) if isinstance(point[0], tuple) else pen.lineTo(point)
        pen.closePath()
    return pen.glyph()


def glyphs():
    drawn = {
        ".notdef": outline([(50, 0), (50, 700), (450, 700), (450, 0)]),
        "A": outline([(0, 0), (250, 700), (350, 700), (600, 0), (500, 0), (300, 560), (100, 0)],
                     [(180, 200), (180, 280), (420, 280), (420, 200)]),
        "acute": outline([(250, 750), (320, 900), ((400, 900), (400, 850)), (300, 750)]),
        "V": outline([(0, 700), (100, 700), ((280, 300), (300, 140)), ((320, 300), (500, 700)), (600, 700), (350, 0), (250, 0)]),
    }
    pen = TTGlyphPen(drawn)
    pen.addComponent("A", (1, 0, 0, 1, 0, 0))
    pen.addComponent("acute", (1, 0, 0, 1, 10, 20))
    drawn["Aacute"] = pen.glyph()
    return drawn


def build(name, kern):
    fb = FontBuilder(1000, isTTF=True)
    fb.setupGlyphOrder(ORDER)
    fb.setupCharacterMap({ord("A"): "A", ord("V"): "V", 0xC1: "Aacute"})
    fb.setupGlyf(glyphs())
    fb.setupHorizontalMetrics({g: (600, 0) for g in ORDER})
    fb.setupHorizontalHeader(ascent=900, descent=-200)
    fb.setupNameTable({"familyName": name, "styleName": "Regular"})
    fb.setupOS2()
    fb.setupPost()
    fb.font["head"].created = fb.font["head"].modified = 0
    fb.font.recalcTimestamp = False
    if kern == "GPOS":
        addOpenTypeFeaturesFromString(fb.font, FEATURE)
    else:
        table = KernTable_format_0()
        table.coverage, table.version, table.tupleIndex = 1, 0, None
        table.kernTable = {("A", "V"): -70}
        fb.font["kern"] = newTable("kern")
        fb.font["kern"].version, fb.font["kern"].kernTables = 0, [table]
    saved = io.BytesIO()
    fb.save(saved)
    saved.seek(0)
    tags = [t for t in TTFont(saved).keys() if t not in ("GlyphOrder", "glyf")]
    saved.seek(0)
    ordered = io.BytesIO()
    reorderFontTables(saved, ordered, tableOrder=sorted(tags) + ["glyf"])
    OUT.mkdir(exist_ok=True)
    (OUT / f"{name}.ttf").write_bytes(ordered.getvalue())


build("kern-gpos", "GPOS")
build("kern-table", "kern")
