import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
I18N_DIR = ROOT / "resources" / "i18n"

FORBIDDEN_FRAGMENTS = (
    "</source>",
    "<translation",
    "<message",
    "</message>",
    "<location",
    "</context>",
)

FORBIDDEN_TYPES = {"unfinished", "vanished", "obsolete"}
PLACEHOLDER_RE = re.compile(r"%\d+")


def _load_ts_messages(path: Path):
    tree = ET.parse(path)
    root = tree.getroot()
    if root.tag != "TS":
        raise AssertionError(f"{path.name}: expected root tag TS, got {root.tag}")
    messages = []
    for ctx in root.findall("context"):
        cname = ctx.findtext("name") or ""
        for msg in ctx.findall("message"):
            messages.append((cname, msg))
    return messages


class TestI18nTsIntegrity(unittest.TestCase):
    def test_catalogs_exist(self):
        ts_files = sorted(I18N_DIR.glob("gladtranslate_*.ts"))
        self.assertGreaterEqual(len(ts_files), 2, "Expected EN and RU .ts catalogs")

    def test_each_catalog_is_valid_and_clean(self):
        ts_files = sorted(I18N_DIR.glob("gladtranslate_*.ts"))
        for path in ts_files:
            with self.subTest(catalog=path.name):
                messages = _load_ts_messages(path)
                self.assertGreater(len(messages), 0, f"{path.name} has no messages")

                for cname, msg in messages:
                    src = msg.findtext("source") or ""
                    tr = msg.find("translation")
                    self.assertIsNotNone(tr, f"{path.name} [{cname}] {src!r}: missing <translation>")
                    tr_type = tr.get("type")
                    self.assertNotIn(
                        tr_type,
                        FORBIDDEN_TYPES,
                        f"{path.name} [{cname}] {src!r}: unexpected translation type={tr_type!r}",
                    )

                    if msg.get("numerus") == "yes":
                        forms = [el.text or "" for el in tr.findall("numerusform")]
                        self.assertGreater(len(forms), 0, f"{path.name} [{cname}] {src!r}: missing <numerusform>")
                        texts = forms
                    else:
                        texts = [tr.text or ""]

                    if src.strip():
                        for text in texts:
                            self.assertTrue(
                                text.strip(),
                                f"{path.name} [{cname}] {src!r}: empty translation",
                            )

                    for text in texts:
                        for frag in FORBIDDEN_FRAGMENTS:
                            self.assertNotIn(
                                frag,
                                text,
                                f"{path.name} [{cname}] {src!r}: contains raw XML fragment {frag!r}",
                            )

                    src_placeholders = set(PLACEHOLDER_RE.findall(src))
                    if src_placeholders:
                        for text in texts:
                            tr_placeholders = set(PLACEHOLDER_RE.findall(text))
                            missing = sorted(src_placeholders - tr_placeholders)
                            self.assertEqual(
                                missing,
                                [],
                                f"{path.name} [{cname}] {src!r}: missing placeholders {missing} in {text!r}",
                            )

    def test_en_and_ru_have_identical_keys(self):
        en_keys = {
            (cname, msg.findtext("source") or "")
            for cname, msg in _load_ts_messages(I18N_DIR / "gladtranslate_en.ts")
        }
        ru_keys = {
            (cname, msg.findtext("source") or "")
            for cname, msg in _load_ts_messages(I18N_DIR / "gladtranslate_ru.ts")
        }
        self.assertEqual(
            sorted(en_keys - ru_keys),
            [],
            "Keys present in EN but missing in RU",
        )
        self.assertEqual(
            sorted(ru_keys - en_keys),
            [],
            "Keys present in RU but missing in EN",
        )


if __name__ == "__main__":
    unittest.main()
