"""Test the CLI using small binary inputs and exact assembly output."""

from pathlib import Path
import subprocess
import tempfile
import unittest


BIN = Path(__file__).resolve().parents[1] / "bin2asm"


class Bin2AsmTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.cwd = Path(tmp.name)
        self.src = self.cwd / "input.bin"
        self.src.write_bytes(bytes(range(32)))

    def cli(self, *args, success=True):
        result = subprocess.run([BIN, *args], cwd=self.cwd, capture_output=True, timeout=5)
        if success:
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertFalse(result.stderr)
        else:
            self.assertGreater(result.returncode, 0, result.stderr)
            self.assertTrue(result.stderr)
        return result.stdout

    def test_hex_format(self):
        self.src.write_bytes(bytes([0, 10, 127, 128, 255]))
        self.assertEqual(self.cli(self.src), b".db $00,$0A,$7F,$80,$FF\n")

    def test_line_breaks(self):
        for count in (1, 15, 16, 17, 31, 32):
            with self.subTest(count=count):
                lines = self.cli(f"--length={count}", self.src).decode().splitlines()
                self.assertEqual(len(lines), (count + 15) // 16)
                for i, line in enumerate(lines):
                    values = range(i * 16, min(count, (i + 1) * 16))
                    self.assertEqual(line, ".db " + ",".join(f"${v:02X}" for v in values))

    def test_offset_and_length(self):
        self.assertEqual(self.cli("--offset=0x10", "--length=3", self.src), b".db $10,$11,$12\n")
        self.assertEqual(self.cli("--offset=31", "--length=8", self.src), b".db $1F\n")

    def test_empty_range(self):
        self.assertEqual(self.cli("--length=0", self.src), b"")
        self.assertEqual(self.cli("--offset=35", self.src), b"")
        self.src.write_bytes(b"")
        self.assertEqual(self.cli(self.src), b"")

    def test_output_file(self):
        self.assertEqual(self.cli("--output=data.asm", "--length=2", self.src), b"")
        self.assertEqual((self.cwd / "data.asm").read_bytes(), b".db $00,$01\n")

    def test_info_options(self):
        for opt in ("--help", "--usage", "--version"):
            self.assertIn(b"bin2asm", self.cli(opt))

    def test_bad_arguments(self):
        self.cli(success=False)
        self.cli(self.src, self.src, success=False)
        self.cli("--unknown", self.src, success=False)
        for opt in ("--length", "--offset"):
            for value in ("-1", "", "abc", "10x", "9999999999999999999999"):
                with self.subTest(opt=opt, value=value):
                    self.cli(f"{opt}={value}", self.src, success=False)

    def test_input_failure_preserves_existing_output(self):
        output = self.cwd / "data.asm"
        output.write_bytes(b"existing")
        self.cli("--output=data.asm", "missing", success=False)
        self.assertEqual(output.read_bytes(), b"existing")

    def test_file_errors(self):
        self.cli(".", success=False)
        self.cli("--output=missing/data.asm", self.src, success=False)
        self.cli("--output=./input.bin", self.src, success=False)
        self.assertEqual(self.src.read_bytes(), bytes(range(32)))

    @unittest.skipUnless(Path("/dev/full").exists(), "requires /dev/full")
    def test_write_error(self):
        self.cli("--output=/dev/full", self.src, success=False)


if __name__ == "__main__":
    unittest.main()
