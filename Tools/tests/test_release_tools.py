"""Exercise release helpers using disposable fixtures and the standard library."""

import codecs
import base64
from contextlib import redirect_stdout
from functools import lru_cache
import hashlib
from html.parser import HTMLParser
import importlib.util
import io
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch
from urllib.parse import unquote, urlsplit
from zipfile import ZipFile
import zlib


TOOLS = Path(__file__).resolve().parents[1]


def load_tool(name):
    spec = importlib.util.spec_from_file_location(
        f"release_tools_test_{name}", TOOLS / f"{name}.py"
    )
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


share = load_tool("share")
preview_index = load_tool("preview_index")


@lru_cache(maxsize=4)
def png_bytes(width=1600, height=900):
    """Create a complete RGB PNG, including valid chunk checksums."""
    def chunk(kind, data):
        return (
            struct.pack(">I", len(data))
            + kind
            + data
            + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
        )

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    pixels = (b"\0" + b"\0" * (width * 3)) * height
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", zlib.compress(pixels))
        + chunk(b"IEND", b"")
    )


class LinkCollector(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []

    def handle_starttag(self, tag, attrs):
        self.links.extend(
            value for name, value in attrs
            if name in {"href", "src"} and value is not None
        )


class TemporaryProjectTest(unittest.TestCase):
    def setUp(self):
        directory = TemporaryDirectory(prefix="lotus-release-tools-")
        self.addCleanup(directory.cleanup)
        self.project = Path(directory.name)

    def write(self, relative, content):
        path = self.project / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, str):
            path.write_text(content, encoding="utf-8")
        else:
            path.write_bytes(content)
        return path

    def run_quietly(self, function, *args, **kwargs):
        with redirect_stdout(io.StringIO()):
            return function(*args, **kwargs)


class ShareTests(TemporaryProjectTest):
    def setUp(self):
        super().setUp()
        self.source = self.project / "ReleaseV34/Windows"
        for relative in (
            "LotusIsle.exe",
            "Engine/Extras/Redist/en-us/vc_redist.x64.exe",
            "LotusIsle/Binaries/Win64/LotusIsle-Win64-Shipping.exe",
            "LotusIsle/Content/Paks/LotusIsle-Windows.pak",
            "LotusIsle/Content/Paks/LotusIsle-Windows.ucas",
            "LotusIsle/Content/Paks/LotusIsle-Windows.utoc",
        ):
            self.write(f"ReleaseV34/Windows/{relative}", b"fixture data")
        self.write("Content/Fonts/OFL.txt", "Fixture font license\n")
        self.write(
            "README.md",
            "# 听荷屿 V3.4\n"
            "打开 `ReleaseV34\\Windows\\LotusIsle.exe`，和栗子一起出发。\n"
            "## 开发\n这里不应进入玩法说明。\n",
        )

    def build(self):
        return self.run_quietly(share.build_share, self.project)

    def test_portable_structure_instructions_crc_and_sha256(self):
        self.write("ReleaseV34/Windows/debug.PDB", b"symbols")
        self.write("ReleaseV34/Windows/nested/trace.pdb", b"symbols")
        self.write("ReleaseV34/Windows/Manifest_UFSFiles_Win64.txt", "manifest")
        self.write("ReleaseV34/Windows/nested/mAnIfEsT_Debug.txt", "manifest")
        self.write("ReleaseV34/Windows/LotusIsle/Binaries/Win64/helper.dll", b"dll")

        result = self.build()

        self.assertEqual(result, self.project / "ReleaseV34/LotusIsle-v3.4-Win64.zip")
        with ZipFile(result) as archive:
            names = archive.namelist()
            self.assertTrue(all(name.startswith("LotusIsle/") for name in names))
            for required in share.REQUIRED:
                self.assertIn(f"LotusIsle/{required}", names)
            self.assertIn("LotusIsle/LotusIsle/Binaries/Win64/helper.dll", names)
            self.assertFalse(any(name.lower().endswith(".pdb") for name in names))
            self.assertFalse(any(Path(name).name.lower().startswith("manifest_") for name in names))
            self.assertIsNone(archive.testzip())
            self.assertEqual(archive.read("LotusIsle/version.txt"), b"LotusIsle V3.4\n")
            self.assertEqual(
                archive.read("LotusIsle/OFL.txt"),
                (self.project / "Content/Fonts/OFL.txt").read_bytes(),
            )
            raw_instructions = archive.read("LotusIsle/玩法说明.txt")
            self.assertTrue(raw_instructions.startswith(codecs.BOM_UTF8))
            instructions = raw_instructions.decode("utf-8-sig")
            self.assertIn("和栗子一起出发", instructions)
            self.assertIn("`LotusIsle.exe`", instructions)
            self.assertNotIn("ReleaseV34", instructions)
            self.assertNotIn("## 开发", instructions)
            self.assertNotIn("这里不应进入玩法说明", instructions)

        digest = hashlib.sha256(result.read_bytes()).hexdigest()
        self.assertEqual(
            result.with_suffix(".zip.sha256").read_text(encoding="ascii"),
            f"{digest}  {result.name}\n",
        )
        self.assertFalse(result.with_suffix(".zip.tmp").exists())

    def test_x64_runtime_must_exist_and_be_nonempty(self):
        runtime = self.source / "Engine/Extras/Redist/en-us/vc_redist.x64.exe"
        runtime.unlink()
        for state in ("missing", "empty"):
            with self.subTest(state=state):
                if state == "empty":
                    runtime.write_bytes(b"")
                with self.assertRaisesRegex(ValueError, "vc_redist.x64.exe"):
                    self.build()
        self.assertFalse((self.source.parent / "LotusIsle-v3.4-Win64.zip").exists())

    def test_crc_failure_preserves_existing_archive_and_checksum(self):
        result = self.build()
        original_archive = result.read_bytes()
        checksum = result.with_suffix(".zip.sha256")
        original_checksum = checksum.read_bytes()
        self.write("ReleaseV34/Windows/new-file.txt", "new content")

        with patch.object(share.ZipFile, "testzip", return_value="LotusIsle/LotusIsle.exe"):
            with self.assertRaisesRegex(ValueError, "ZIP CRC failed"):
                self.build()

        self.assertEqual(result.read_bytes(), original_archive)
        self.assertEqual(checksum.read_bytes(), original_checksum)
        self.assertFalse(result.with_suffix(".zip.tmp").exists())


class ShareV35Tests(TemporaryProjectTest):
    def setUp(self):
        super().setUp()
        for relative in share.REQUIRED:
            self.write(f"ReleaseV35/Windows/{relative}", b"V35 fixture data")
        self.write("Content/Fonts/OFL.txt", "Fixture font license\n")
        self.write("README.md", "# 听荷屿 V3.5\n打开 `ReleaseV35\\Windows\\LotusIsle.exe`。\n## 开发\n开发说明")

    def build(self):
        return self.run_quietly(share.build_share, self.project, version="35")

    def test_v35_archive_path_version_instructions_crc_and_checksum(self):
        result = self.build()
        self.assertEqual(result, self.project / "ReleaseV35/LotusIsle-v3.5-Win64.zip")
        with ZipFile(result) as archive:
            self.assertIsNone(archive.testzip())
            self.assertEqual(archive.read("LotusIsle/version.txt"), b"LotusIsle V3.5\n")
            instructions = archive.read("LotusIsle/玩法说明.txt").decode("utf-8-sig")
            self.assertIn("V3.5", instructions)
            self.assertIn("`LotusIsle.exe`", instructions)
            self.assertNotIn("ReleaseV35", instructions)
            self.assertNotIn("开发说明", instructions)
            for relative in share.REQUIRED:
                self.assertIn(f"LotusIsle/{relative}", archive.namelist())
        digest = hashlib.sha256(result.read_bytes()).hexdigest()
        self.assertEqual(result.with_suffix(".zip.sha256").read_text(encoding="ascii"),
                         f"{digest}  {result.name}\n")
        self.assertFalse((self.project / "ReleaseV34").exists())

    def test_v35_rejects_mismatched_readme_version_and_stale_paths(self):
        self.write("README.md", "# 听荷屿 V3.4\nReleaseV35/Windows/LotusIsle.exe")
        with self.assertRaisesRegex(ValueError, "identify V3.5"):
            self.build()
        self.write("README.md", "# 听荷屿 V3.5\nReleaseV35/Windows/LotusIsle.exe\nReleaseV34/Windows/LotusIsle.exe")
        with self.assertRaisesRegex(ValueError, "old release paths"):
            self.build()
        self.assertFalse((self.project / "ReleaseV35/LotusIsle-v3.5-Win64.zip").exists())

    def test_unsupported_share_version_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "Unsupported release version"):
            self.run_quietly(share.build_share, self.project, version="37")

    def test_separate_player_guide_takes_precedence(self):
        self.write("README.md", "GitHub overview")
        self.write("Docs/Play.md", "V3.5\nReleaseV35/Windows/LotusIsle.exe\n")
        with ZipFile(self.build()) as archive:
            guide = archive.read("LotusIsle/玩法说明.txt").decode("utf-8-sig")
            self.assertEqual(guide, "V3.5\nLotusIsle.exe\n")

    def test_v36_archive_includes_current_instructions(self):
        for relative in share.REQUIRED:
            self.write(f"ReleaseV36/Windows/{relative}", b"V36 fixture data")
        self.write("README.md", "# 听荷屿 V3.6\nReleaseV36/Windows/LotusIsle.exe\n读取存档\n## 开发\n")
        result = self.run_quietly(share.build_share, self.project, version="36")
        with ZipFile(result) as archive:
            self.assertEqual(archive.read("LotusIsle/version.txt"), b"LotusIsle V3.6\n")
            instructions = archive.read("LotusIsle/玩法说明.txt").decode("utf-8-sig")
            self.assertEqual(instructions, "# 听荷屿 V3.6\nLotusIsle.exe\n读取存档\n")
            self.assertEqual(archive.read("LotusIsle/LotusIsle.exe"), b"V36 fixture data")


class GalleryTests(TemporaryProjectTest):
    def setUp(self):
        super().setUp()
        self.write("README.md", "玩法说明")
        self.write("PLAN.md", "开发计划")

    def screenshot(self, relative, width=1600, height=900):
        return self.write(relative, png_bytes(width, height))

    def build(self, **kwargs):
        return self.run_quietly(preview_index.build_gallery, self.project, **kwargs)

    def test_relative_links_current_precedence_and_version_labels(self):
        self.screenshot("PreviewV33/Arrival.png")
        self.screenshot("PreviewV33/RiverStreet.png")
        self.screenshot("PreviewV34/Arrival.png")
        self.screenshot("PreviewV34/MoonPavilion.png")
        self.screenshot("PreviewV34/旅途 留影.png")
        self.screenshot("PreviewV31/Arrival.png")
        self.write("Content/Fonts/LXGWWenKai-Regular.ttf", b"fixture font")

        result = self.build()
        page = result.read_text(encoding="utf-8")
        self.assertIn("V3.4", page)
        self.assertIn("V3.3 存档", page)
        self.assertIn('src="Arrival.png"', page)
        self.assertNotIn('src="../PreviewV33/Arrival.png"', page)
        self.assertIn('src="../PreviewV33/RiverStreet.png"', page)
        self.assertIn('src="../PreviewV31/Arrival.png"', page)
        self.assertIn("其他实机截图", page)
        self.assertIn("%E6%97%85%E9%80%94%20%E7%95%99%E5%BD%B1.png", page)
        self.assertIn('url("../Content/Fonts/LXGWWenKai-Regular.ttf")', page)

        parser = LinkCollector()
        parser.feed(page)
        links = parser.links + re.findall(r'url\("([^\"]+)"\)', page)
        for link in links:
            if link.startswith("#"):
                continue
            with self.subTest(link=link):
                parsed = urlsplit(link)
                self.assertFalse(parsed.scheme)
                self.assertFalse(parsed.netloc)
                self.assertFalse(Path(unquote(parsed.path)).is_absolute())
                self.assertTrue((result.parent / unquote(parsed.path)).is_file())

    def test_missing_feature_screenshots_have_placeholders_without_links(self):
        self.screenshot("PreviewV34/Arrival.png")
        page = self.build().read_text(encoding="utf-8")
        for name in ("MoonPavilion", "FishBook", "CarryCat"):
            with self.subTest(name=name):
                self.assertIn(f"待生成实机截图 · {name}.png", page)
                self.assertNotIn(f'src="{name}.png"', page)
                self.assertNotIn(f'href="{name}.png"', page)

    def test_v33_gallery_keeps_its_version_and_excludes_v34_features(self):
        self.screenshot("PreviewV33/Arrival.png")
        self.screenshot("PreviewV34/CarryCat.png")
        result = self.build(version="33")
        page = result.read_text(encoding="utf-8")
        self.assertEqual(result, self.project / "PreviewV33/index.html")
        self.assertIn("V3.3", page)
        self.assertNotIn("V3.4", page)
        self.assertNotIn("V3.3 存档", page)
        self.assertNotIn("CarryCat", page)
        self.assertNotIn("待生成实机截图", page)

    def test_no_screenshots_is_an_error(self):
        with self.assertRaisesRegex(ValueError, "No PNG screenshots"):
            self.build()
        self.assertFalse((self.project / "PreviewV34/index.html").exists())

    def test_wrong_dimensions_and_invalid_headers_are_errors(self):
        image = self.screenshot("PreviewV34/Arrival.png", 800, 450)
        with self.assertRaisesRegex(ValueError, "Expected 1600x900"):
            self.build()
        image.write_bytes(b"not a PNG")
        with self.assertRaisesRegex(ValueError, "Invalid PNG header"):
            self.build()
        self.assertFalse((self.project / "PreviewV34/index.html").exists())

    def test_v35_merges_archives_with_accurate_source_labels_and_polish_sections(self):
        for folder, names in {
            "PreviewV33": ("Arrival", "RiverStreet", "Still4"),
            "PreviewV34": ("Arrival", "TravelMap", "Still4"),
            "PreviewV35": ("Arrival", "ControlsHelp", "Inventory", "FishingStruggle", "FloatingLotusLights"),
        }.items():
            for name in names:
                self.screenshot(f"{folder}/{name}.png")
        result = self.build(version="35")
        page = result.read_text(encoding="utf-8")
        self.assertEqual(result, self.project / "PreviewV35/index.html")
        self.assertIn("V3.5", page)
        self.assertIn("V3.4 存档", page)
        self.assertIn("V3.3 存档", page)
        self.assertIn("5 张 V3.5 截图、2 张 V3.4 存档、1 张 V3.3 存档", page)
        for source in ('src="Arrival.png"', 'src="../PreviewV34/Still4.png"',
                       'src="../PreviewV34/TravelMap.png"', 'src="../PreviewV33/RiverStreet.png"'):
            self.assertIn(source, page)
        self.assertNotIn('src="../PreviewV34/Arrival.png"', page)
        self.assertNotIn('src="../PreviewV33/Still4.png"', page)
        self.assertIn('<section id="polish">', page)
        self.assertIn('<section id="angling">', page)
        self.assertIn('class="hero" href="FloatingLotusLights.png"', page)
        self.assertIn("待生成实机截图 · FishingLanding.png", page)
        self.assertNotIn('src="FishingLanding.png"', page)
        parser = LinkCollector()
        parser.feed(page)
        for link in parser.links:
            if link.startswith("#"):
                continue
            parsed = urlsplit(link)
            self.assertFalse(parsed.scheme)
            self.assertFalse(parsed.netloc)
            self.assertTrue((result.parent / unquote(parsed.path)).is_file(), link)

    def test_v35_character_comparison_needs_two_distinct_versions(self):
        self.screenshot("PreviewV31/Arrival.png")
        self.screenshot("PreviewV34/CarryCat.png")
        self.screenshot("PreviewV34/PortraitMoon.png")
        self.screenshot("PreviewV35/Arrival.png")
        self.screenshot("PreviewV35/CarryCat.png")
        page = self.build(version="35").read_text(encoding="utf-8")
        self.assertIn('id="base" src="../PreviewV34/CarryCat.png" alt="V3.4"', page)
        self.assertIn('src="CarryCat.png" alt="V3.5"', page)
        self.assertIn('"Arrival": ["V3.1", "V3.5"]', page)
        self.assertNotIn('data-shot="PortraitMoon"', page)

    def test_v36_gallery_has_ui_shots_and_compares_with_v35(self):
        self.screenshot("PreviewV35/TravelMap.png")
        self.screenshot("PreviewV36/TravelMap.png")
        for name in preview_index.UI_SHOTS | preview_index.SCENE_SHOTS:
            self.screenshot(f"PreviewV36/{name}.png")
        page = self.build(version="36").read_text(encoding="utf-8")
        self.assertIn('class="hero" href="TravelMap.png"', page)
        self.assertIn('id="base" src="../PreviewV35/TravelMap.png" alt="V3.5"', page)
        self.assertIn('src="TravelMap.png" alt="V3.6"', page)
        old = self.build(version="35").read_text(encoding="utf-8")
        for name in preview_index.UI_SHOTS | preview_index.SCENE_SHOTS:
            self.assertIn(f'src="{name}.png"', page)
            self.assertNotIn(f'{name}.png', old)

    def test_v35_custom_folder_and_v34_do_not_mix_current_shots(self):
        self.screenshot("PreviewV34/Arrival.png")
        self.screenshot("screenshots with spaces/Inventory.png")
        result = self.build(version="35", folder=self.project / "screenshots with spaces")
        page = result.read_text(encoding="utf-8")
        self.assertEqual(result.parent, self.project / "screenshots with spaces")
        self.assertIn('src="Inventory.png"', page)
        self.assertIn('src="../PreviewV34/Arrival.png"', page)
        self.assertIn("V3.4 存档", page)
        old_page = self.build().read_text(encoding="utf-8")
        self.assertNotIn('<section id="polish">', old_page)
        self.assertNotIn("Inventory.png", old_page)
        self.assertNotIn("V3.5", old_page)

    def test_unsupported_gallery_version_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "Unsupported gallery version"):
            self.build(version="37")


class ToolCliTests(unittest.TestCase):
    def test_polish_gallery_and_required_screenshots_exist_in_game_test(self):
        tests = TOOLS.parent / "Source/LotusIsle/Tests"
        source = "\n".join(path.read_text(encoding="utf-8") for path in tests.glob("*.cpp")
                           if path.stem == "PolishTest" or "Archive" in path.stem)
        captured = set(re.findall(r'TestShot\(TEXT\("([^"\r\n]+)"\)\)', source))
        self.assertIn('shot(TEXT("UmbrellaStall"))', (tests.parent / "RiverTest.cpp").read_text(encoding="utf-8"))
        v36_extra = preview_index.UI_SHOTS | (preview_index.SCENE_SHOTS - {"UmbrellaStall"})
        self.assertTrue(preview_index.POLISH_SHOTS.isdisjoint(preview_index.UI_SHOTS))
        self.assertEqual(preview_index.POLISH_SHOTS | v36_extra, captured)
        verify = (TOOLS / "verify_release.ps1").read_text(encoding="utf-8-sig")
        required = re.search(r"'Polish'\s*\{@\(([^\r\n]+)\)\}", verify)
        self.assertIsNotNone(required)
        self.assertEqual(set(re.findall(r"'([^']+)'", required.group(1))), preview_index.POLISH_SHOTS)
        extra = re.search(r"\$requiredShots\s*\+=\s*@\(([^\r\n]+)\)", verify)
        self.assertIsNotNone(extra)
        self.assertEqual(set(re.findall(r"'([^']+)'", extra.group(1))), v36_extra)

    def test_python_clis_offer_v35_and_reject_unknown_versions(self):
        for tool in ("share", "preview_index"):
            with self.subTest(tool=tool):
                command = [sys.executable, str(TOOLS / f"{tool}.py")]
                help_result = subprocess.run(command + ["--help"], capture_output=True, text=True)
                self.assertEqual(help_result.returncode, 0, help_result.stderr)
                self.assertIn("35", help_result.stdout)
                self.assertIn("36", help_result.stdout)
                invalid = subprocess.run(command + ["--version", "37"], capture_output=True, text=True)
                self.assertEqual(invalid.returncode, 2)
                self.assertIn("invalid choice", invalid.stderr)


POWERSHELL = shutil.which("powershell.exe") or shutil.which("pwsh") or shutil.which("powershell")


@unittest.skipUnless(POWERSHELL, "PowerShell is needed to parse Windows verification tools")
class VerifyScriptTests(TemporaryProjectTest):
    @unittest.skipUnless(os.name == "nt", "Windows cmd is needed for the packaging fixture")
    def test_package_selects_v36_only_when_requested(self):
        self.write("Tools/package.cmd", (TOOLS / "package.cmd").read_bytes())
        self.write("fake UE/Engine/Build/BatchFiles/RunUAT.bat", "@echo %*\n")
        env = dict(os.environ, UE_HOME=str(self.project / "fake UE"))
        for args, version in (([], "35"), (["35"], "35"), (["36"], "36")):
            with self.subTest(args=args):
                result = subprocess.run([os.environ["ComSpec"], "/d", "/c", r"Tools\package.cmd", *args],
                                        cwd=self.project, env=env, capture_output=True, text=True, timeout=10)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertIn(f'\\ReleaseV{version}"', result.stdout)

    def run_powershell(self, script):
        encoded = base64.b64encode(script.encode("utf-16-le")).decode("ascii")
        result = subprocess.run([POWERSHELL, "-NoLogo", "-NoProfile", "-NonInteractive",
                                 "-EncodedCommand", encoded], capture_output=True,
                                text=True, encoding="utf-8", errors="replace")
        self.assertEqual(result.returncode, 0, result.stderr or result.stdout)
        return json.loads(result.stdout.lstrip("\ufeff"))

    def test_powershell_syntax_version_defaults_and_all_thirteen_result_validators(self):
        tools_path = str(TOOLS).replace("'", "''")
        result = self.run_powershell(r"""
$ErrorActionPreference='Stop'
$tools='__TOOLS__'
foreach($file in 'verify_release.ps1','verify_editor.ps1'){
    $tokens=$errors=$null
    $ast=[System.Management.Automation.Language.Parser]::ParseFile((Join-Path $tools $file),[ref]$tokens,[ref]$errors)
    if($errors.Count){throw ($errors | Out-String)}
    if($file -eq 'verify_release.ps1'){
        $definitions=$ast.FindAll({param($node) $node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -in 'Get-DefaultTestModes','Assert-ResultPattern','Assert-TestResult'},$true)
        foreach($definition in $definitions){Invoke-Expression $definition.Extent.Text}
    }
}
$fixtures=[ordered]@{
    Loop='loop_checks=82/82 crossings=20 sites=28 visits=1ff failures='
    Trail='trail_checks=39/39 creatures=17c gifts=17c photos=17c failures='
    Portrait='portrait_checks=5/5 bones=22 failures='
    LifeStory='lifestory_checks=27/27 failures='
    Shore='shore_checks=56/56 species=1ff pavilion=1 failures='
    Pose='pose_checks=31/31 failures='
    River='river_checks=31/31 mask=7fffffff route=18'
    Egret='egret_mask=511 route=12 tones=7'
    Veil='transition_mask=7'
    Studio='camera_mask=7 materials=15'
    Life='life_checks=21/21 mask=1fffff bones=22'
    Walk='bells=7 complete=1 audio=21'
    Polish='polish_checks=86/86 failures='
}
foreach($name in $fixtures.Keys){Assert-TestResult $name $fixtures[$name]}
$Version='36'
Assert-TestResult 'Polish' 'polish_checks=1000/1000 failures='
$invalid=@(
    @('Polish','polish_checks=97/97 failures='),
    @('Polish','polish_checks=85/86 failures='),
    @('Polish','polish_checks=85/85 failures='),
    @('Polish','polish_checks=86/86 failures=broken input'),
    @('Polish',''),
    @('Loop','loop_checks=82/82 crossings=19 sites=28 visits=1ff failures='),
    @('Shore','shore_checks=56/56 species=1fe pavilion=1 failures='),
    @('River','river_checks=30/31 mask=7fffffff route=18'),
    @('Life','life_checks=20/21 mask=1fffff bones=22')
)
$rejected=0
foreach($case in $invalid){try{Assert-TestResult $case[0] $case[1]}catch{$rejected++}}
if($rejected -ne $invalid.Count){throw 'Invalid result accepted'}
[pscustomobject]@{SyntaxFiles=2;Modes36=@(Get-DefaultTestModes '36');Modes35=@(Get-DefaultTestModes '35');Modes34=@(Get-DefaultTestModes '34');PassedFixtures=$fixtures.Count;RejectedFixtures=$rejected}|ConvertTo-Json -Compress
""".replace("__TOOLS__", tools_path))
        self.assertEqual(result["SyntaxFiles"], 2)
        self.assertEqual(len(result["Modes35"]), 13)
        self.assertEqual(len(set(result["Modes35"])), 13)
        self.assertIn("Polish", result["Modes35"])
        self.assertEqual(result["Modes36"], result["Modes35"])
        self.assertEqual(len(result["Modes34"]), 12)
        self.assertNotIn("Polish", result["Modes34"])
        self.assertEqual(result["PassedFixtures"], 13)
        self.assertEqual(result["RejectedFixtures"], 9)
        source = (TOOLS / "verify_release.ps1").read_text(encoding="utf-8-sig")
        self.assertIn('Version=$Version;DisplayVersion=$versionLabel;', source)
        self.assertIn('"Running $kind $versionLabel $mode', source)
        self.assertIn('"Verify$($kind)$Version-summary.json"', source)

    def test_editor_wrapper_forwards_version_and_only_explicit_modes(self):
        wrapper = self.write("Tools/verify_editor.ps1", (TOOLS / "verify_editor.ps1").read_bytes())
        self.write("Tools/verify_release.ps1", """
param([switch]$Editor,[string[]]$Modes,[int]$TimeoutSeconds,[string]$UEHome,[string]$Version)
$PSBoundParameters | ConvertTo-Json -Compress
""")
        wrapper_path = str(wrapper).replace("'", "''")
        self.assertEqual(self.run_powershell(f"& '{wrapper_path}'")["Version"], "35")
        default = self.run_powershell(f"& '{wrapper_path}' -Version '34'")
        self.assertEqual(default["Version"], "34")
        self.assertTrue(default["Editor"]["IsPresent"])
        self.assertNotIn("Modes", default)
        explicit = self.run_powershell(f"& '{wrapper_path}' -Version '35' -Modes @('River','Polish') -TimeoutSeconds 17")
        self.assertEqual(explicit["Version"], "35")
        self.assertEqual(explicit["Modes"], ["River", "Polish"])
        self.assertEqual(explicit["TimeoutSeconds"], 17)


if __name__ == "__main__":
    unittest.main()
