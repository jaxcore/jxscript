"""Run with python3 tests/jit-constant.py build/jit/jxscript build/desktop/jxscript."""

import os
import subprocess
import sys
import unittest


class ConstantJitTest(unittest.TestCase):
    def test_native_entry_and_interpreter_agree(self):
        source = """
            function answer() { return 42; }
            function lower() { return -128; }
            function upper() { return 127; }
            function increment(n) { return n + 1; }
            console.log(answer(), answer(), lower(), upper(), increment(41));
        """
        for shell, expected_stats in [
            (jit_shell, "JXScript JIT compiled=3 native_entries=4 live_mappings=0"),
            (interpreter_shell, ""),
        ]:
            with self.subTest(shell=shell):
                result = subprocess.run(
                    [shell, "-e", source], text=True, capture_output=True,
                    env={**os.environ, "JXSCRIPT_JIT_STATS": "1"}, check=True,
                )
                self.assertEqual(result.stdout.strip(), "42 42 -128 127 42")
                self.assertEqual(result.stderr.strip(), expected_stats)


if __name__ == "__main__":
    jit_shell, interpreter_shell = sys.argv[1:]
    unittest.main(argv=sys.argv[:1])
