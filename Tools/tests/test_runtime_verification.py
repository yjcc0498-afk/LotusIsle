"""Run the verification scripts with disposable outputs and a fake UE launcher.

These tests exercise PowerShell control flow. They do not start Unreal Engine or
prove rendered character contact or controller input behavior in the engine.
"""

import base64
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory
import unittest
import zlib


TOOLS = Path(__file__).resolve().parents[1]
POWERSHELL = shutil.which("powershell.exe") or shutil.which("pwsh")
MODES = [
    "Loop", "Trail", "Portrait", "LifeStory", "Shore", "Pose", "River",
    "Life", "Walk", "Studio", "Veil", "Egret", "Polish",
]
RESULTS = {
    "Loop": "loop_checks=82/82 crossings=20 sites=28 visits=1ff failures=",
    "Trail": "trail_checks=39/39 creatures=17c gifts=17c photos=17c failures=",
    "Portrait": "portrait_checks=5/5 bones=22 failures=",
    "LifeStory": "lifestory_checks=27/27 failures=",
    "Shore": "shore_checks=56/56 species=1ff pavilion=1 failures=",
    "Pose": "pose_checks=31/31 failures=",
    "River": "river_checks=31/31 mask=7fffffff route=18",
    "Egret": "egret_mask=511 route=12 tones=7",
    "Veil": "transition_mask=7",
    "Studio": "camera_mask=7 materials=15",
    "Life": "life_checks=21/21 mask=1fffff bones=22",
    "Walk": "bells=7 complete=1 audio=21",
    "Polish": "polish_checks=1000/1000 failures=",
}
SHOTS = {
    "Portrait": ["PortraitJade", "PortraitMaple", "PortraitMoon"],
    "Shore": ["MoonPavilion", "FishBook"],
    "Pose": ["CarryCat"],
    "Polish": [
        "ControlsHelp", "AdvancedHelp", "ContextActions", "Inventory",
        "MainStoryGuide", "SeaArrivalAnimation", "FishingCast", "UnderwaterFish",
        "FishingBite", "FishingEscape", "FishingStruggle", "FishingLanding", "RefinedCourtyard",
        "FloatingLotusLights",
    ],
}
UI_SHOTS = ["ActionScroll", "AtlasTabs", "UIPause", "ArchiveTitle", "ArchivePause",
            "ArchiveLoad", "ArchiveOverwrite"]
POND_SHOTS = ["BlossomPond", "SnowSpring", "TemplePond", "StarShoal", "StarShoalLater"]
SHOTS36 = dict(SHOTS, Polish=SHOTS["Polish"] + UI_SHOTS + POND_SHOTS, River=["UmbrellaStall"])
SAVE_SLOTS = [
    "Journey.txt", "Egret.txt", "GardenV2.txt", "Zhenxi.txt",
    "SaveGames/Travels34_A.sav", "SaveGames/Travels34_B.sav",
    "SaveGames/Journeys36/Journey0001_Auto_A.sav",
    "SaveGames/Journeys36/Journey0001_Manual_B.sav",
]


def png_fixture():
    def chunk(kind, payload):
        return (struct.pack(">I", len(payload)) + kind + payload
                + struct.pack(">I", zlib.crc32(kind + payload) & 0xFFFFFFFF))

    header = struct.pack(">IIBBBBB", 1600, 900, 8, 2, 0, 0, 0)
    pixels = (b"\0" + b"\0" * (1600 * 3)) * 900
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(pixels)) + chunk(b"IEND", b""))


HARNESS = r"""
$ErrorActionPreference='Stop'
[Console]::OutputEncoding=New-Object Text.UTF8Encoding($false)
$global:fixture=Get-Content -LiteralPath '__FIXTURE__' -Raw -Encoding UTF8 | ConvertFrom-Json
$global:calls=New-Object 'System.Collections.Generic.List[object]'
$global:fakeSaved='__SAVED__'
$env:LOCALAPPDATA='__LOCALAPPDATA__'

function Start-Process {
    param([string]$FilePath,[string]$ArgumentList,[string]$WorkingDirectory,
        [switch]$PassThru,[string]$WindowStyle,[string]$RedirectStandardOutput,
        [string]$RedirectStandardError)
    $mode=[regex]::Match($ArgumentList,'-(\w+)Test\b').Groups[1].Value
    if(!$fixture.Results.$mode){throw "Unexpected test mode $mode"}
    $calls.Add([pscustomobject]@{Mode=$mode;FilePath=$FilePath;Arguments=$ArgumentList;
        WorkingDirectory=$WorkingDirectory;PassThru=[bool]$PassThru;
        WindowStyle=$WindowStyle;Stdout=$RedirectStandardOutput;Stderr=$RedirectStandardError})
    [IO.Directory]::CreateDirectory($fakeSaved) | Out-Null
    $result=Join-Path $fakeSaved "$($mode)Result.txt"
    $resultText=$fixture.Results.$mode
    if($fixture.Fault -eq 'IncompleteResult'){$resultText='polish_checks=999/1000 failures='}
    [IO.File]::WriteAllText($result,$resultText)
    if($fixture.Fault -eq 'StaleResult'){(Get-Item -LiteralPath $result).LastWriteTimeUtc=[datetime]::UtcNow.AddDays(-1)}
    $bytes=[Convert]::FromBase64String($fixture.Png)
    $staleShot=switch($fixture.Fault){
        StaleShot{'FishingLanding'} StaleAdvancedHelp{'AdvancedHelp'}
        StaleFishingBite{'FishingBite'} StaleUIPause{'UIPause'} default{''}
    }
    foreach($shot in $fixture.Shots.$mode){
        $path=Join-Path $fakeSaved "$shot.png"
        [IO.File]::WriteAllBytes($path,$bytes)
        if($shot -eq $staleShot){
            (Get-Item -LiteralPath $path).LastWriteTimeUtc=[datetime]::UtcNow.AddDays(-1)
        }
    }
    $photoCount=switch($mode){Trail{6} River{2} Studio{1} default{0}}
    if($photoCount){
        $photos=Join-Path $fakeSaved 'QA\Photos'
        [IO.Directory]::CreateDirectory($photos) | Out-Null
        for($i=0;$i -lt $photoCount;$i++){
            [IO.File]::WriteAllBytes((Join-Path $photos "Lotus_$($mode)_$i.png"),$bytes)
        }
    }
    [IO.File]::WriteAllText($RedirectStandardOutput,'fixture stdout')
    [IO.File]::WriteAllText($RedirectStandardError,'')
    $engineLog=[regex]::Match($ArgumentList,'-abslog="([^"]+)"').Groups[1].Value
    $logText=if($fixture.Fault -eq 'FatalLog'){'Fatal error: fixture'}else{'fixture engine log'}
    [IO.File]::WriteAllText($engineLog,$logText)
    if($fixture.Fault -eq 'ChangedSave'){
        [IO.File]::AppendAllText((Join-Path $fakeSaved 'Journey.txt'),'changed')
    }
    if($fixture.Fault -eq 'ChangedArchive'){
        [IO.File]::AppendAllText((Join-Path $fakeSaved 'SaveGames\Journeys36\Journey0001_Manual_B.sav'),'changed')
    }
    if($fixture.Fault -eq 'NewArchive'){
        [IO.File]::WriteAllText((Join-Path $fakeSaved 'SaveGames\Journeys36\Journey0002_Auto_A.sav'),'new')
    }
    # Return a real completed Process so the production cleanup path is exercised.
    # This starts cmd.exe only. The placeholder UE executables are never launched.
    $info=New-Object Diagnostics.ProcessStartInfo
    $info.FileName=$env:ComSpec
    $exitCode=if($fixture.Fault -eq 'ExitNonzero'){7}else{0}
    $info.Arguments="/d /c exit $exitCode"
    $info.UseShellExecute=$false
    $info.CreateNoWindow=$true
    $process=New-Object Diagnostics.Process
    $process.StartInfo=$info
    $null=$process.Start()
    $process.WaitForExit()
    return $process
}

$scriptError=''
$runArgs=@{Version='__VERSION__';TimeoutSeconds=17;UEHome='__UEHOME__'}
__MODES__
try{$captured=@(& '__SCRIPT__' @runArgs)}catch{$scriptError=$_.Exception.Message}
if(!(Test-Path -LiteralPath '__REPORT__')){throw "Verifier stopped before writing report. $scriptError"}
$report=Get-Content -LiteralPath '__REPORT__' -Raw -Encoding UTF8 | ConvertFrom-Json
[pscustomobject]@{Report=$report;Calls=@($calls.ToArray());ScriptError=$scriptError} |
    ConvertTo-Json -Depth 10 -Compress
"""


@unittest.skipUnless(os.name == "nt" and POWERSHELL,
                     "Windows PowerShell is needed for the process fixtures")
class VerificationRuntimeTests(unittest.TestCase):
    def execute(self, *, editor=False, version="35", modes=None, fault=""):
        temporary = TemporaryDirectory(prefix="lotus-runtime-verification-")
        self.addCleanup(temporary.cleanup)
        project = Path(temporary.name) / "project with spaces"
        local = Path(temporary.name) / "local data"
        ue = Path(temporary.name) / "fake UE"
        project.mkdir()
        (project / "Tools").mkdir()
        for name in ("verify_release.ps1", "verify_editor.ps1"):
            shutil.copyfile(TOOLS / name, project / "Tools" / name)
        (project / "LotusIsle.uproject").write_text("{}", encoding="utf-8")
        executable = (
            ue / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe" if editor else
            project / f"ReleaseV{version}/Windows/LotusIsle/Binaries/Win64/LotusIsle-Win64-Shipping.exe"
        )
        executable.parent.mkdir(parents=True)
        executable.write_bytes(b"placeholder, never executed")
        saved = project / "Saved" if editor else local / "LotusIsle/Saved"
        expected_hashes = []
        for index, slot in enumerate(SAVE_SLOTS):
            path = saved / slot
            path.parent.mkdir(parents=True, exist_ok=True)
            data = f"original slot {index}\n".encode("ascii")
            path.write_bytes(data)
            expected_hashes.append(slot.replace("/", "\\") + "="
                                   + hashlib.sha256(data).hexdigest().upper())
        fixture = Path(temporary.name) / "fixture.json"
        fixture.write_text(json.dumps({
            "Results": RESULTS, "Shots": SHOTS36 if version == "36" else SHOTS, "Fault": fault,
            "Png": base64.b64encode(png_fixture()).decode("ascii"),
        }), encoding="utf-8")
        kind = "Editor" if editor else "Release"
        script_path = project / "Tools" / f"verify_{kind.lower()}.ps1"
        report_path = project / f"PreviewV{version}/Verify{kind}{version}-summary.json"
        replacements = {
            "FIXTURE": fixture, "SAVED": saved, "LOCALAPPDATA": local,
            "VERSION": version, "UEHOME": ue, "SCRIPT": script_path,
            "REPORT": report_path,
        }
        script = HARNESS
        for key, value in replacements.items():
            script = script.replace(f"__{key}__", str(value).replace("'", "''"))
        modes_expression = ""
        if modes is not None:
            modes_expression = "$runArgs.Modes=@(" + ",".join(
                "'" + mode.replace("'", "''") + "'" for mode in modes) + ")"
        script = script.replace("__MODES__", modes_expression)
        encoded = base64.b64encode(script.encode("utf-16-le")).decode("ascii")
        # Windows PowerShell must rebuild its module search path when the Python
        # test runner was itself launched from PowerShell 7.
        environment = {key: value for key, value in os.environ.items()
                       if key.casefold() != "psmodulepath"}
        completed = subprocess.run(
            [POWERSHELL, "-NoLogo", "-NoProfile", "-NonInteractive",
             "-EncodedCommand", encoded], capture_output=True, text=True,
            encoding="utf-8", errors="replace", timeout=60, env=environment,
        )
        self.assertEqual(completed.returncode, 0, completed.stderr or completed.stdout)
        result = json.loads(completed.stdout.lstrip("\ufeff"))
        return result, project, saved, executable, expected_hashes

    def assert_success(self, run, *, editor, version, modes):
        result, project, saved, executable, hashes = run
        report = result["Report"]
        self.assertEqual(result["ScriptError"], "")
        self.assertEqual(report["Kind"], "Editor" if editor else "Release")
        self.assertEqual(report["Version"], version)
        self.assertEqual(report["DisplayVersion"], f"V3.{version[1:]}")
        self.assertEqual(report["RequestedModes"], modes)
        self.assertEqual(report["Passed"], len(modes))
        self.assertEqual(report["Failed"], 0)
        self.assertEqual(report["Skipped"], 0)
        self.assertTrue(report["PlayerSavesUnchanged"])
        self.assertEqual(report["SaveDirectory"], str(saved))
        self.assertEqual(report["SaveHashesBefore"], hashes)
        self.assertEqual(report["SaveHashesAfter"], hashes)
        self.assertEqual([entry["Mode"] for entry in report["Tests"]], modes)
        self.assertTrue(all(entry["Status"] == "PASS" for entry in report["Tests"]))
        self.assertEqual([call["Mode"] for call in result["Calls"]], modes)
        expected_working = project if editor else project / f"ReleaseV{version}/Windows"
        required_flags = ["-windowed", "-RenderOffScreen", "-ForceRes", "-ResX=1600",
                          "-ResY=900", "-NoScreenMessages", "-nosplash", "-nosound",
                          "-unattended", "-stdout", "-FullStdOutLogOutput"]
        output = project / f"PreviewV{version}"
        for call in result["Calls"]:
            self.assertEqual(call["FilePath"], str(executable))
            self.assertEqual(call["WorkingDirectory"], str(expected_working))
            self.assertEqual(call["WindowStyle"], "Hidden")
            self.assertTrue(call["PassThru"])
            args = call["Arguments"]
            self.assertIn(f'-{call["Mode"]}Test ', args)
            for flag in required_flags:
                self.assertIn(flag, args.split())
            self.assertRegex(args, r'-abslog="[^"]+\.engine\.log"$')
            if editor:
                self.assertTrue(args.startswith(f'"{project / "LotusIsle.uproject"}" -game '))
            else:
                self.assertNotIn(" -game ", args)
            self.assertTrue(Path(call["Stdout"]).is_file())
            self.assertTrue(Path(call["Stderr"]).is_file())
            self.assertEqual((output / f'{call["Mode"]}Result.txt').read_text(),
                             RESULTS[call["Mode"]])
            for shot in (SHOTS36 if version == "36" else SHOTS).get(call["Mode"], []):
                self.assertEqual((output / f"{shot}.png").read_bytes(), png_fixture())
        if "River" in modes:
            self.assertTrue((output / "RiverPhoto.png").is_file())
        if "Studio" in modes:
            self.assertTrue((output / "PhotoControl.png").is_file())

    def test_editor_v35_default_runs_all_thirteen_modes(self):
        self.assert_success(self.execute(editor=True), editor=True, version="35", modes=MODES)

    def test_release_v35_default_runs_all_thirteen_modes(self):
        self.assert_success(self.execute(), editor=False, version="35", modes=MODES)

    def test_v36_runs_thirteen_modes_and_collects_ui_shots(self):
        for editor in (False, True):
            with self.subTest(editor=editor):
                self.assert_success(self.execute(editor=editor, version="36"),
                                    editor=editor, version="36", modes=MODES)

    def test_v36_rejects_stale_ui_shots(self):
        result, *_ = self.execute(version="36", modes=["Polish"], fault="StaleUIPause")
        self.assertEqual(result["Report"]["Failed"], 1)
        self.assertIn("Missing fresh output", result["Report"]["Tests"][0]["Detail"])
        self.assertIn("UIPause.png", result["Report"]["Tests"][0]["Detail"])

    def test_release_v34_default_keeps_twelve_modes(self):
        self.assert_success(self.execute(version="34"), editor=False,
                            version="34", modes=MODES[:-1])

    def test_editor_honors_explicit_mode_order(self):
        modes = ["Polish", "Pose"]
        self.assert_success(self.execute(editor=True, modes=modes), editor=True,
                            version="35", modes=modes)

    def test_verification_failures_are_reported(self):
        cases = {
            "IncompleteResult": "checks incomplete",
            "StaleResult": "Missing fresh output",
            "StaleShot": "Missing fresh output",
            "StaleAdvancedHelp": "Missing fresh output",
            "StaleFishingBite": "Missing fresh output",
            "FatalLog": "recorded a failure",
            "ExitNonzero": "exited with code 7",
        }
        for fault, detail in cases.items():
            with self.subTest(fault=fault):
                result, _, _, _, _ = self.execute(modes=["Polish"], fault=fault)
                report = result["Report"]
                self.assertIn("regression failed", result["ScriptError"])
                self.assertEqual(report["Passed"], 0)
                self.assertEqual(report["Failed"], 1)
                self.assertEqual(report["Skipped"], 0)
                self.assertTrue(report["PlayerSavesUnchanged"])
                self.assertIn(detail, report["Tests"][0]["Detail"])

    def test_v36_detects_changed_and_new_archives(self):
        for fault in ("ChangedArchive", "NewArchive"):
            with self.subTest(fault=fault):
                result, *_ = self.execute(version="36", modes=["Polish", "River"], fault=fault)
                self.assertFalse(result["Report"]["PlayerSavesUnchanged"])
                self.assertEqual(result["Report"]["Skipped"], 1)

    def test_changed_player_save_stops_following_modes(self):
        result, _, _, _, hashes = self.execute(modes=["Polish", "Pose"], fault="ChangedSave")
        report = result["Report"]
        self.assertFalse(report["PlayerSavesUnchanged"])
        self.assertEqual(report["SaveHashesBefore"], hashes)
        self.assertNotEqual(report["SaveHashesAfter"], hashes)
        self.assertEqual(report["Passed"], 0)
        self.assertEqual(report["Failed"], 1)
        self.assertEqual(report["Skipped"], 1)
        self.assertEqual([call["Mode"] for call in result["Calls"]], ["Polish"])
        self.assertIn("Player save changed", report["Tests"][0]["Detail"])


class FishingInteractionGuardTests(unittest.TestCase):
    """Check the source guard and its expression without emulating UE input."""

    def expression(self):
        source = (TOOLS.parent / "Source/LotusIsle/Isle.cpp").read_text(encoding="utf-8")
        snapshot = source.index("const bool wasCasting=cast>0.;")
        life_input = source.index("LifeInput(dt);", snapshot)
        match = re.search(r"if\((!afloat[^\r\n]+)\)\{\s*if\(!speech", source[life_input:])
        self.assertIsNotNone(match, "Locate the contextual E/Space interaction branch")
        expression = match.group(1)
        self.assertIn("!wasCasting", expression)
        self.assertLess(snapshot, life_input)
        expression = expression.replace("tap(EKeys::E)", "pressed_e")
        expression = expression.replace("tap(EKeys::SpaceBar)", "pressed_space")
        expression = expression.replace("Busy()", "busy")
        expression = expression.replace("&&", " and ").replace("||", " or ")
        return re.sub(r"!(?!=)", " not ", expression).strip()

    def test_early_e_cancel_cannot_dispatch_context_actions_in_same_tick(self):
        expression = self.expression()
        for phase in ("Casting", "Waiting"):
            with self.subTest(phase=phase):
                after_cancel = dict(afloat=False, busy=False, cast=0,
                                    wasCasting=True, pressed_e=True, pressed_space=False)
                self.assertFalse(eval(expression, {"__builtins__": {}}, after_cancel))

    def test_fresh_interaction_still_dispatches_and_other_blocks_remain(self):
        expression = self.expression()
        normal = dict(afloat=False, busy=False, cast=0, wasCasting=False,
                      pressed_e=True, pressed_space=False)
        self.assertTrue(eval(expression, {"__builtins__": {}}, normal))
        for blocked in ({"afloat": True}, {"busy": True}, {"cast": .5},
                        {"pressed_e": False}):
            with self.subTest(blocked=blocked):
                self.assertFalse(eval(expression, {"__builtins__": {}}, normal | blocked))
        self.assertTrue(eval(expression, {"__builtins__": {}},
                             normal | {"pressed_e": False, "pressed_space": True}))


if __name__ == "__main__":
    unittest.main()
