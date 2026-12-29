"""What the tests share: the shell's variables, the original's memory, and the compiler."""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'build', 'test')
sys.path.append(os.path.join(ROOT, 'tools', 'map'))


def need(name, what):
    return os.environ.get(name) or sys.exit(name + ' is missing: ' + what)


def rom():
    return need('MD_ROM', 'the 16K ROM of the 48K Spectrum, as a file')


def memory():
    """The original's memory, 64K, as a file."""
    import orig
    orig.use()
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, 'memory.bin')
    with open(path, 'wb') as f:
        f.write(bytes(orig.MEM))
    return path


def listed(path):
    """The files of a .lst of the project itself."""
    folder = os.path.dirname(path)
    return [os.path.join(ROOT, folder, s) for s in open(os.path.join(ROOT, path)).read().split() if '..' not in s and '@' not in s]


def compile(name, files, *flags):
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name)
    subprocess.check_call([os.environ.get('CC', 'cc'), '-O1', '-w', '-o', path, *flags, '-I' + os.path.join(ROOT, 'src')] + files)
    return path
