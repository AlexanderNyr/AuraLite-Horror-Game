#!/usr/bin/env python3
"""Fail when CMake and Gradle disagree about the SDL2 release archive.

Run from the repository root. This intentionally checks the declarations, not
the network: CMake's URL_HASH verifies the downloaded archive during configure.
"""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
gradle = (root / "android" / "app" / "build.gradle").read_text(encoding="utf-8")

cmake_match = re.search(
    r"URL\s+https://github\.com/libsdl-org/SDL/archive/refs/tags/release-([\d.]+)\.zip\s+"
    r"URL_HASH\s+SHA256=([0-9a-f]{64})",
    cmake,
    flags=re.MULTILINE,
)
gradle_url = re.search(r"sdlUrl\s*=\s*'[^']*release-([\d.]+)\.zip'", gradle)
gradle_hash = re.search(r"expectedSha256\s*=\s*'([0-9a-f]{64})'", gradle)

if not (cmake_match and gradle_url and gradle_hash):
    print("error: could not parse SDL2 version/hash declarations", file=sys.stderr)
    sys.exit(2)

cmake_version, cmake_hash = cmake_match.groups()
gradle_version = gradle_url.group(1)
gradle_digest = gradle_hash.group(1)

if cmake_version != gradle_version or cmake_hash != gradle_digest:
    print("error: SDL2 metadata drift detected", file=sys.stderr)
    print(f"  CMake : {cmake_version} {cmake_hash}", file=sys.stderr)
    print(f"  Gradle: {gradle_version} {gradle_digest}", file=sys.stderr)
    sys.exit(1)

print(f"SDL2 metadata is synchronized: {cmake_version} ({cmake_hash})")
