"""The classic view of `homm2 clean`: integer enums, written-out Russian text and
the files it builds with."""
from __future__ import annotations

import importlib.util
from pathlib import Path
import tempfile
import unittest

from homm2.clean import clean_source


def classic_build():
    spec = importlib.util.spec_from_file_location(
        "classic_build", clean_source.CLASSIC_PROJECT / "build.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class ClassicSourceTests(unittest.TestCase):
    def classicize(self, text, relative="src/SOURCE/X.cpp", domains=None):
        return clean_source.classicize(text, domains or {}, relative, {})

    def test_fields_become_their_storage(self):
        text = self.classicize("H2OpenCodeStorage<MapTriggerCode, u8> a;\n"
                               "H2EnumStorage<Side, i16> b;\nH2SteppedEnumStorage<Side, u8> c;\n")
        self.assertEqual(text, "u8 a;\ni16 b;\nu8 c;\n")

    def test_a_raw_field_is_read_directly(self):
        self.assertEqual(self.classicize("x = (cell->m_triggerType).value();\n"),
                         "x = (cell->m_triggerType);\n")

    def test_operator_macros_of_a_domain_disappear(self):
        text = self.classicize("ENABLE_ENUM_FLAGS(Side)\nENABLE_ENUM_STEPS(Side)\n"
                               "ENABLE_ENUM_INDEX_OFFSETS(Side)\nint x;\n", domains={"Side": "i32"})
        self.assertEqual(text.strip(), "int x;")

    def test_the_trigger_code_takes_the_integer_side(self):
        relative = "include/SOURCE/kbTypes.h"
        source = clean_source.clean((clean_source.REPO / relative).read_text(), relative)
        self.assertIn("class MapTriggerCode {", source)
        text = clean_source.classicize(source, clean_source.classic_domains(), relative, {})
        self.assertNotIn("class MapTriggerCode", text)
        self.assertNotIn("H2OpenCodeStorage", text)
        self.assertIn("typedef i32 MapTriggerCode;", text)
        self.assertIn("#define MAP_ACTION_TRIGGER(object) (MAP_TRIGGER_ACTION_FLAG | (object))", text)

    def test_a_source_tree_of_another_commit_is_refused(self):
        with self.assertRaisesRegex(SystemExit, "not made from this checkout"):
            self.classicize("class MapTriggerCode { int changed; };\n",
                            "include/SOURCE/kbTypes.h")


class ClassicBuildTests(unittest.TestCase):
    def test_text_becomes_the_original_bytes(self):
        escaped = classic_build().escaped
        self.assertEqual(escaped('"Герой\\n%d"'), '"\\303\\345\\360\\356\\351\\n%d"')
        readable, count = clean_source.materialize_cp1251_literals(escaped('"Герой 1"'))
        self.assertEqual((readable, count), ('"Герой 1"', 5))

    def test_the_project_is_russian_only(self):
        project = clean_source.REPO / "scripts/homm2/clean/project"
        with tempfile.TemporaryDirectory() as scratch:
            out = Path(scratch)
            for unit in clean_source.PROGRAMS:
                (out / unit[2]).parent.mkdir(parents=True, exist_ok=True)
            from homm2.manifest import all_units
            for unit in all_units():
                path = (out / unit["source"]).with_suffix(".cpp")
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("")
            clean_source.write_classic_project(project, out)
            flake, ninja = (out / "flake.nix").read_text(), (out / "build.ninja").read_text()
        self.assertNotIn("-en =", flake)
        for package in ("game", "editor", "all"):
            self.assertIn(f'{package} = programFor "{package}" "ru";', flake)
        self.assertIn("command = python3 build.py --prepare --ru", ninja)
        self.assertNotIn("catalog", ninja)
        self.assertIn("-Wno-deprecated-enum-enum-conversion", ninja)


if __name__ == "__main__":
    unittest.main()
