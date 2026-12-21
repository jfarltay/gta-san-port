#!/usr/bin/env python3
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "app/src/main/cpp/android_platform_services.cpp"
CMAKE = ROOT / "app/src/main/cpp/CMakeLists.txt"

class AndroidPlatformServicesTests(unittest.TestCase):
    def test_platform_services_are_real_android_implementations(self):
        source = SOURCE.read_text()
        self.assertIn("clock_gettime(CLOCK_MONOTONIC", source)
        self.assertIn("CMemoryMgr::Malloc", source)
        self.assertIn("CMemoryMgr::Realloc", source)
        self.assertIn("RwMemoryFunctions *psGetMemoryFunctions()", source)
        self.assertIn("RwChar psPathGetSeparator()", source)
        self.assertIn("RwChar *psPathnameCreate", source)
        self.assertIn("void psPathnameDestroy", source)
        self.assertNotIn("windows.h", source)
        self.assertNotIn("d3d9.h", source)

    def test_android_platform_services_compile_with_upstream_game_core(self):
        cmake = CMAKE.read_text()
        self.assertIn("android_platform_services.cpp", cmake)
        self.assertIn("target_sources(gtasan_upstream_game_core PRIVATE", cmake)

if __name__ == "__main__":
    unittest.main()
