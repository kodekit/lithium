#!/usr/bin/env python3
"""Downloads the Chromium source and the host tools needed to build it.

The source comes from Google's release tarball, which is far smaller than a
git checkout. The tarball leaves out most host binaries, so this script reads
Chromium's own DEPS file and downloads exactly the versions pinned there. That
keeps version numbers out of this repository: after a Chromium update nothing
here needs to change.

Usage: tools/fetch.py <source directory> [--cache DIR] [--target-cpu x64]
"""

import argparse
import hashlib
import os
import pathlib
import platform
import shutil
import stat
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
TARBALLS = ('https://commondatastorage.googleapis.com/'
            'chromium-browser-official')
CIPD = 'https://chrome-infra-packages.appspot.com/dl'
PGO = ('https://storage.googleapis.com/chromium-optimization-profiles/'
       'pgo_profiles')

# What a build uses and the tarball does not include: a directory holding a
# DEPS file, and the names of entries in that file. Entries whose DEPS
# condition does not match this machine are skipped.
NEEDED = {
    '.': [
        'src/buildtools/linux64',
        'src/buildtools/mac',
        'src/build/linux/debian_bullseye_amd64-sysroot',
        'src/third_party/llvm-build/Release+Asserts',
        'src/third_party/llvm-libclang',
        'src/third_party/ninja',
        'src/third_party/node/linux',
        'src/third_party/node/mac',
        'src/third_party/node/mac_arm64',
        'src/third_party/rust-toolchain',
        'src/third_party/typescript/linux-amd64/src',
        'src/third_party/typescript/mac-amd64/src',
        'src/third_party/typescript/mac-arm64/src',
        'src/ui/gl/resources/angle-metal',
    ],
    'third_party/dawn': [
        'tools/golang/linux-amd64',
        'tools/golang/mac-amd64',
        'tools/golang/mac-arm64',
    ],
    'third_party/devtools-frontend/src': [
        'third_party/esbuild',
    ],
}


def log(message):
    print(message, flush=True)


def host():
    system = {'Linux': 'linux', 'Darwin': 'mac'}[platform.system()]
    machine = platform.machine().lower()
    cpu = 'arm64' if machine in ('arm64', 'aarch64') else 'x64'
    return system, cpu


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as f:
        while chunk := f.read(1 << 20):
            digest.update(chunk)
    return digest.hexdigest()


def download(url, target, expected=None):
    """Downloads `url` to `target`, verifying SHA-256 when it is known."""
    if target.exists() and (expected is None or sha256(target) == expected):
        return target
    target.parent.mkdir(parents=True, exist_ok=True)
    partial = target.with_name(target.name + '.part')
    for attempt in range(1, 6):
        try:
            with urllib.request.urlopen(url, timeout=120) as response, \
                 open(partial, 'wb') as out:
                shutil.copyfileobj(response, out, 1 << 20)
            if expected and sha256(partial) != expected:
                raise OSError('checksum mismatch')
            partial.replace(target)
            return target
        except OSError as error:
            log(f'  attempt {attempt} failed: {error}')
    sys.exit(f'could not download {url}')


def unzip(archive, target):
    """Extracts a zip file, keeping permissions and symbolic links."""
    with zipfile.ZipFile(archive) as z:
        for info in z.infolist():
            mode = info.external_attr >> 16
            path = target / info.filename
            if not path.resolve().is_relative_to(target.resolve()):
                sys.exit(f'unsafe path in {archive}: {info.filename}')
            if stat.S_ISLNK(mode):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.unlink(missing_ok=True)
                path.symlink_to(z.read(info).decode())
            else:
                z.extract(info, target)
                if mode:
                    path.chmod(stat.S_IMODE(mode) | 0o200)


def untar(archive, target, strip=False):
    target.mkdir(parents=True, exist_ok=True)
    command = ['tar', '-xf', str(archive), '-C', str(target)]
    if strip:
        command.append('--strip-components=1')
    subprocess.run(command, check=True)


def fetch_source(source, version, cache):
    if (source / 'chrome/VERSION').exists():
        log(f'Source is already in {source}')
        return
    name = f'chromium-{version}-lite.tar.xz'
    hashes = download(f'{TARBALLS}/{name}.hashes', cache / f'{name}.hashes')
    expected = None
    for line in hashes.read_text().splitlines():
        fields = line.split()
        if fields and fields[0] == 'sha256':
            expected = fields[1]
    if not expected:
        sys.exit(f'{name}.hashes has no sha256 line')
    log(f'Downloading {name}')
    archive = download(f'{TARBALLS}/{name}', cache / name, expected)
    log('Extracting the source')
    untar(archive, source, strip=True)


class Deps:
    """The parts of a gclient DEPS file that this script needs."""

    def __init__(self, path, target_cpu):
        self.host_os, self.host_cpu = host()
        # Repeated names are resolved by format() below, as gclient does.
        scope = {'Var': lambda name: '{%s}' % name, 'Str': str}
        exec(compile(path.read_text(), str(path), 'exec'), scope)
        self.vars = dict(scope['vars'])
        self.deps = scope['deps']
        self.condition_vars = {
            'host_os': self.host_os,
            'host_cpu': self.host_cpu,
            'non_git_source': True,
            'mac': 'mac',
            f'checkout_{self.host_os}': True,
            f'checkout_{target_cpu}': True,
        }

    def matches(self, condition):
        if not condition:
            return True
        names = compile(condition, 'DEPS', 'eval').co_names
        values = {n: self.condition_vars.get(n, False) for n in names}
        return bool(eval(condition, {'__builtins__': {}}, values))

    def expand(self, text):
        arch = 'amd64' if self.host_cpu == 'x64' else 'arm64'
        text = text.replace('${{platform}}', f'{self.host_os}-{arch}')
        text = text.replace('${{arch}}', arch)
        text = text.replace('${{os}}', self.host_os)
        for _ in range(5):
            if '{' not in text:
                break
            text = text.format(**self.vars)
        return text


def fetch_cipd(deps, entry, target, cache):
    for package in entry['packages']:
        name = deps.expand(package['package'])
        version = deps.expand(package['version'])
        log(f'  {name} {version}')
        file_name = f'{name}-{version}.zip'.replace('/', '_').replace(':', '_')
        archive = download(f'{CIPD}/{name}/+/{version}', cache / file_name)
        target.mkdir(parents=True, exist_ok=True)
        unzip(archive, target)


def fetch_gcs(deps, entry, target, cache):
    bucket = entry['bucket']
    for obj in entry['objects']:
        if not deps.matches(obj.get('condition')):
            continue
        name = obj['object_name']
        # Tools for editors, coverage and code search are not part of a build.
        if any(tool in name for tool in
               ('clang-tidy', 'clangd', 'coverage', 'android')):
            continue
        log(f'  {name}')
        archive = download(f'https://storage.googleapis.com/{bucket}/{name}',
                           cache / name.replace('/', '_'), obj['sha256sum'])
        output = obj.get('output_file', '')
        if tarfile.is_tarfile(archive):
            untar(archive, target)
        else:
            target.mkdir(parents=True, exist_ok=True)
            shutil.copy(archive, target / (output or pathlib.Path(name).name))


def fetch_entry(deps, path, entry, target, cache):
    # The marker records the pinned version, so updates are picked up.
    marker = target / '.lithium-fetched'
    wanted = deps.expand(repr(sorted(
        (p['package'], p['version']) for p in entry.get('packages', []))))
    wanted += repr([o['object_name'] for o in entry.get('objects', [])])
    if marker.exists() and marker.read_text() == wanted:
        return
    log(f'Fetching {path}')
    if entry['dep_type'] == 'cipd':
        fetch_cipd(deps, entry, target, cache)
    else:
        fetch_gcs(deps, entry, target, cache)
    marker.write_text(wanted)


def fetch_tools(source, cache, target_cpu):
    for directory, paths in NEEDED.items():
        deps = Deps(source / directory / 'DEPS', target_cpu)
        for path in paths:
            entry = deps.deps.get(path)
            if entry is None:
                sys.exit(f'{path} is no longer in {directory}/DEPS; '
                         'update tools/fetch.py')
            if deps.matches(entry.get('condition')):
                target = source / directory / path.removeprefix('src/')
                fetch_entry(deps, path, entry, target, cache)

    # GN runs every script with this interpreter. Any recent Python will do.
    python = source / 'third_party/cpython3/host/bin/python3'
    if not python.exists():
        python.parent.mkdir(parents=True, exist_ok=True)
        python.unlink(missing_ok=True)
        python.symlink_to(os.path.realpath(sys.executable))


def fetch_pgo(source, cache, target_cpu):
    if host()[0] != 'mac':
        return
    name = 'mac-arm' if target_cpu == 'arm64' else 'mac'
    profile = (source / f'chrome/build/{name}.pgo.txt').read_text().strip()
    target = source / 'chrome/build/pgo_profiles' / profile
    if not target.exists():
        log(f'Fetching {profile}')
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(download(f'{PGO}/{profile}', cache / profile), target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=pathlib.Path)
    parser.add_argument('--cache', type=pathlib.Path,
                        help='where downloads are kept')
    parser.add_argument('--target-cpu', default='x64',
                        choices=('x64', 'arm64'))
    options = parser.parse_args()
    source = options.source.resolve()
    cache = (options.cache or source.parent / 'downloads').resolve()
    version = (ROOT / 'CHROMIUM_VERSION').read_text().strip()

    fetch_source(source, version, cache)
    fetch_tools(source, cache, options.target_cpu)
    fetch_pgo(source, cache, options.target_cpu)
    log('Done')


if __name__ == '__main__':
    main()
