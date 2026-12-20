import contextlib
import io
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

from tools import check_pdl_order


class InlineExecutor:
    def __init__(self, **kwargs):
        pass

    def __enter__(self):
        return self

    def __exit__(self, *args):
        pass

    def map(self, fn, files):
        return map(fn, files)


class FakeDump:
    def __init__(self, commands, **kwargs):
        path = commands[-1]
        offset = '0x388' if 'bad' in path else '0x380'
        self.stdout = io.StringIO(
            'Function : kernel\n'
            f'/*0000*/ MOV R2, c[0x0][{offset}];\n'
            '/*0010*/ LDG.E.CONSTANT R4, [R2];\n'
            '/*0020*/ ACQBULK;\n'
        )
        self.status = 1 if 'failed' in path else 0

    def wait(self):
        return self.status


class PdlAuditTest(unittest.TestCase):
    def audit(self, *files):
        output = io.StringIO()
        with patch.object(sys, 'argv', ['check_pdl_order', *files]), \
             patch.object(check_pdl_order, 'ProcessPoolExecutor', InlineExecutor), \
             patch.object(check_pdl_order.subprocess, 'Popen', FakeDump), \
             patch.object(check_pdl_order, 'demangle', lambda names: names), \
             patch.object(check_pdl_order, 'load_allow', lambda path: [(re.compile('kernel'), {'p+0'})]), \
             contextlib.redirect_stderr(output), contextlib.redirect_stdout(output):
            status = check_pdl_order.main()
        return status, output.getvalue()

    def test_allowed_load_passes(self):
        status, _ = self.audit('good.o')
        self.assertEqual(status, 0)

    def test_failed_disassembly_fails_even_with_a_good_object(self):
        status, output = self.audit('good.o', 'failed.o')
        self.assertEqual(status, 1)
        self.assertIn('failed.o', output)

    def test_each_duplicate_kernel_is_audited(self):
        for bad, good in [('a-bad.o', 'z-good.o'), ('z-bad.o', 'a-good.o')]:
            with self.subTest(bad=bad):
                status, output = self.audit(bad, good)
                self.assertEqual(status, 1)
                self.assertIn('p+8', output)

    def test_list_includes_loads_from_each_duplicate(self):
        status, output = self.audit('--list', 'a-bad.o', 'z-good.o')
        self.assertEqual(status, 0)
        self.assertIn('kernel p+0,p+8', output)

    @unittest.skipIf(os.name == 'nt', 'the PDL audit is registered on Unix')
    def test_cli_with_real_processes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            dumper = root / 'cuobjdump'
            dumper.write_text(
                '#!/usr/bin/env python3\n'
                'import sys\n'
                'path = sys.argv[-1]\n'
                'offset = "0x388" if "bad" in path else "0x380"\n'
                'print("Function : kernel")\n'
                'print(f"/*0000*/ MOV R2, c[0x0][{offset}];")\n'
                'print("/*0010*/ LDG.E.CONSTANT R4, [R2];")\n'
                'print("/*0020*/ ACQBULK;")\n'
                'sys.exit(1 if "failed" in path else 0)\n'
            )
            dumper.chmod(0o755)
            allow = root / 'allow'
            allow.write_text('kernel p+0\n')
            command = [sys.executable, str(Path(check_pdl_order.__file__)), '--jobs', '2',
                       '--cuobjdump', str(dumper), '--allow', str(allow)]
            for files, expected, message in [
                (['good.o'], 0, 'every one audited'),
                (['failed.o', 'good.o'], 1, 'failed.o'),
                (['a-bad.o', 'z-good.o'], 1, 'p+8'),
            ]:
                with self.subTest(files=files):
                    result = subprocess.run(command + files, capture_output=True, text=True, check=False)
                    self.assertEqual(result.returncode, expected, result.stderr)
                    self.assertIn(message, result.stdout + result.stderr)
            missing = subprocess.run(
                [sys.executable, str(Path(check_pdl_order.__file__)), '--jobs', '1',
                 '--cuobjdump', str(root / 'missing-cuobjdump'), 'good.o'],
                capture_output=True, text=True, check=False)
            self.assertEqual(missing.returncode, 1)
            self.assertIn('missing-cuobjdump', missing.stderr)


if __name__ == '__main__':
    unittest.main()
