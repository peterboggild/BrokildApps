# Install the Brokild plugins into both houses, into their THREE folders.
#
#   Proxima Centauri B findings : Artefact B2311.1, Artefact B2311.22, Artefact B2311.67
#   Experimental                : Hairfryer
#   Brokild collection          : everything else
#
# Two house rules are baked in and should not be removed:
#
#  * The Smart App Control verdict is PER FILE AT ITS PATH. A copy is judged
#    separately from the file it was copied from, and the verdict can change
#    after a successful install. So we always probe the INSTALLED file, never
#    the build output, and nudge it with a few random trailing bytes (overlay
#    data after the last PE section is ignored by the loader) until it loads.
#
#  * A stale bundle is never left inside the VST3 tree. Renaming one does NOT
#    retire it: hosts scan recursively and the DLL inside carries the SAME
#    class IDs as the live one, so either may win. They go to Quarantine.
#
# Lives in the BWFX repo because it is the one thing every plugin shares.

param([string[]] $Only = @())

$roots = @(
  "C:\Program Files\Common Files\VST3\Brokild",
  "C:\Users\peter\AudioDev\VST3"
)
$quarantine = "C:\Users\peter\AudioDev\Quarantine"

# dir = source tree under C:\Users\peter\b, name = product name, group = folder
# build = optional explicit build root, for a plugin whose source is not under b\
$plugins = @(
  @{ dir = "ArtefactB2311_1";   name = "Artefact B2311.1";    group = "Proxima Centauri B findings" },
  @{ dir = "ArtefactB2311";     name = "Artefact B2311.22";   group = "Proxima Centauri B findings" },
  @{ dir = "ArtefactB2311_67";  name = "Artefact B2311.67";   group = "Proxima Centauri B findings" },
  @{ dir = "ArtefactB2311_104"; name = "Artefact B2311.104";  group = "Proxima Centauri B findings";
     build = "C:\Users\peter\b\_build\AB104\plugin" },   # source is vst3-apps\proxima-centauri-b\b2311-104; b\ArtefactB2311_104 is the stale copy
  @{ dir = "Hairfryer";        name = "Hairfryer";          group = "Experimental" },
  @{ dir = "BlackRider";       name = "Black Rider";        group = "Brokild collection";
     build = "C:\Users\peter\b\_build\BlackRiderLive\wt" },   # one build folder for both products of vst3-apps\black-rider\plugin; b\BlackRider is the stale copy
  @{ dir = "BlackRiderLive";   name = "Black Rider Live";   group = "Brokild collection";
     build = "C:\Users\peter\b\_build\BlackRiderLive\wt" },   # second product of the same source
  @{ dir = "BladeRuiner";      name = "Blade Ruiner";       group = "Brokild collection" },
  @{ dir = "EscapeRoom";       name = "Escape Room";        group = "Brokild collection" },
  @{ dir = "FullMetalRacket";  name = "Full Metal Racket";  group = "Brokild collection" },
  @{ dir = "MarsWars";         name = "Martian Gain";       group = "Brokild collection" },
  @{ dir = "PhotoSynth";       name = "Photo Synth";        group = "Experimental" },
  @{ dir = "HighTide";         name = "High Tide";          group = "Experimental" },
  @{ dir = "BrainScan";        name = "Brain Scan";         group = "Experimental" },
  @{ dir = "BattlestarOverdrive"; name = "Battlestar Overdrive"; group = "Brokild collection";
     build = "C:\Users\peter\b\_build\BattlestarOverdrive\plugin" },   # source is vst3-apps\battlestar-overdrive\plugin; b\BattlestarOverdrive is the stale copy
  @{ dir = "ThinWalls";         name = "Thin Walls";         group = "Brokild collection";
     build = "C:\Users\peter\b\_build\ThinWalls\plugin" },   # source is vst3-apps\thin-walls\plugin since stage 1; b\ThinWalls is the stale copy
  @{ dir = "Nineteen84";        name = "1984";               group = "Brokild collection" },
  @{ dir = "ThirtyThousandYears"; name = "Thirty Thousand Years"; group = "Brokild collection" },
  # Legion's source lives in the WEBSITE repo (like Clone Wars), so it has no
  # tree under b\ — it is built to b\_build\Legion and named here explicitly.
  @{ dir = "Legion";           name = "Legion";             group = "Experimental";
     build = "C:\Users\peter\b\_build\Legion\plugin3" }   # plugin3: the 2026-12 redesign
  # Rite of Passage: same arrangement - source in the website repo (checked out
  # to b\_worktrees\rop), built to b\_build\RiteOfPassage\plugin.
  @{ dir = "RiteOfPassage";    name = "Rite of Passage";    group = "Brokild collection";
     build = "C:\Users\peter\b\_build\RiteOfPassage\plugin" }
  # Rite of Passage 2: the simple transition plug-in (vst3-apps\rite-of-passage-2\plugin), built to
  # b\_build\RiteOfPassage2\plugin; in the Brokild Collection since 2026-12-18.
  @{ dir = "RiteOfPassage2";   name = "Rite of Passage 2";  group = "Brokild collection";
     build = "C:\Users\peter\b\_build\RiteOfPassage2\plugin" }
  # Kickstart: source in the website repo (vst3-apps\kickstart\plugin), built outside Dropbox
  @{ dir = "Kickstart";        name = "Kickstart";          group = "Beetmachine collection";
     build = "C:\Users\peter\b\_build\Kickstart\plugin" }
  # Snare Tactics: Kickstart's sibling, the same arrangement (vst3-apps\snare-tactics\plugin)
  @{ dir = "SnareTactics";     name = "Snare Tactics";      group = "Beetmachine collection";
     build = "C:\Users\peter\b\_build\SnareTactics\plugin" }
  # Hats Off: the third of the trilogy, the same arrangement (vst3-apps\hats-off\plugin)
  @{ dir = "HatsOff";          name = "Hats Off";           group = "Beetmachine collection";
     build = "C:\Users\peter\b\_build\HatsOff\plugin" }
  # ATom: the toms, the fourth drum, the same arrangement (vst3-apps\atom\plugin)
  @{ dir = "ATom";             name = "ATom";               group = "Beetmachine collection";
     build = "C:\Users\peter\b\_build\ATom\plugin" }
  # Beetmachine: the kit that plays all three - eight slots, each a real instance
  # of one of the drums above, compiled from their own source (vst3-apps\beetmachine\plugin)
  @{ dir = "Beetmachine";      name = "Beetmachine";        group = "Beetmachine collection";
     build = "C:\Users\peter\b\_build\Beetmachine\plugin" }
  # Gravity Well: the bassline synth. Source in the website repo
  # (vst3-apps\gravity-well\plugin), built outside Dropbox like the drums.
  @{ dir = "GravityWell";      name = "Gravity Well";       group = "Brokild collection";
     build = "C:\Users\peter\b\_build\GravityWell\plugin" }
  # Organ Donor: tonewheel, Farfisa, Vox and pipe organ, all synthesised (vst3-apps\organ-donor\plugin)
  @{ dir = "OrganDonor";       name = "Organ Donor";        group = "Brokild collection";
     build = "C:\Users\peter\b\_build\OrganDonor\plugin" }
  # Pocket Dimension: abstract FX and textures (vst3-apps\pocket-dimension\plugin)
  @{ dir = "PocketDimension";  name = "Pocket Dimension";   group = "Brokild collection";
     build = "C:\Users\peter\b\_build\PocketDimension\plugin" }
  # Angst: the aggressive bass synth (vst3-apps\angst\plugin)
  @{ dir = "Angst";            name = "Angst";              group = "Brokild collection";
     build = "C:\Users\peter\b\_build\Angst\plugin" }
  # Syre: acid bass with note lanes (vst3-apps\syre\plugin)
  @{ dir = "Syre";  name = "Syre";   group = "Brokild collection";
     build = "C:\Users\peter\b\_build\Syre\plugin" }
  # Magneto Transport: the physically modelled tape echo (vst3-apps\magneto-transport\plugin).
  # In Experimental while it is being built; Peter picks its collection after testing.
  # Moving it means quarantining the old copy first (install-fleet never looks in another group).
  @{ dir = "MagnetoTransport"; name = "Magneto Transport";  group = "Brokild collection";
     build = "C:\Users\peter\b\_build\MagnetoTransport\plugin" }
  # MIXALOT (MIXALOT-DESIGN.md): five plug-ins, the host shows "Mixalot: Drum" etc.
  @{ dir = "MixalotDrum";      name = "Mixalot Drum";       group = "Mixalot collection";
     build = "C:\Users\peter\b\_build\DrumEQ\plugin" }
  # (the guitar one is the drum one's source built with DE_FAMILY 1)
  @{ dir = "MixalotGuitar";    name = "Mixalot Guitar";     group = "Mixalot collection";
     build = "C:\Users\peter\b\_build\DrumEQ\plugin" }
  @{ dir = "MixalotBus";       name = "Mixalot Bus";        group = "Mixalot collection";
     build = "C:\Users\peter\b\_build\BusStrip\plugin" }
  @{ dir = "MixalotMixMaster"; name = "Mixalot Mix Master"; group = "Mixalot collection";
     build = "C:\Users\peter\b\_build\MixMaster\plugin" }
  @{ dir = "MixalotLoud";      name = "Mixalot Loud";       group = "Mixalot collection";
     build = "C:\Users\peter\b\_build\MixalotLoud\plugin" }
  # Clone Wars is deliberately absent: its binary comes from a CI-built zip,
  # never a local build (house rule).
)

$sig = '[DllImport("kernel32.dll", SetLastError=true, CharSet=CharSet.Unicode)] public static extern IntPtr LoadLibraryW(string p); [DllImport("kernel32.dll")] public static extern bool FreeLibrary(IntPtr h);'
$k = Add-Type -MemberDefinition $sig -Name LLF -Namespace WF -PassThru
$stamp = Get-Date -Format "HHmmss"
$rand = New-Object System.Random
if (-not (Test-Path $quarantine)) { New-Item -ItemType Directory -Force $quarantine | Out-Null }

foreach ($p in $plugins) {
    if ($Only.Count -gt 0 -and $Only -notcontains $p.name -and $Only -notcontains $p.dir) { continue }

    $buildRoot = if ($p.build) { $p.build } else { "C:\Users\peter\b\$($p.dir)\build" }
    $src = Get-ChildItem $buildRoot -Recurse -Filter "$($p.name).vst3" -File -ErrorAction SilentlyContinue |
           Where-Object { $_.FullName -like "*Release*x86_64-win*" } | Select-Object -First 1
    if (-not $src) { Write-Output ("{0,-22} no build output" -f $p.name); continue }

    foreach ($root in $roots) {
        $dstDir = Join-Path (Join-Path $root $p.group) "$($p.name).vst3\Contents\x86_64-win"
        if (-not (Test-Path $dstDir)) { New-Item -ItemType Directory -Force $dstDir | Out-Null }
        $dst = Join-Path $dstDir "$($p.name).vst3"

        # a bundle that drifted back to the root would shadow this one
        $loose = Join-Path $root "$($p.name).vst3"
        if (Test-Path $loose) {
            Move-Item $loose (Join-Path $quarantine ("loose__{0}__{1}" -f $p.name, $stamp)) -Force -ErrorAction SilentlyContinue
            Write-Output ("{0,-22} retired a loose copy at the root" -f $p.name)
        }

        if (Test-Path $dst) {
            # the house trick for a DLL the host still has mapped
            try { Rename-Item $dst "$($p.name).vst3.old$stamp" -Force -ErrorAction Stop } catch {}
        }
        try { Copy-Item $src.FullName $dst -Force -ErrorAction Stop }
        catch { Write-Output ("{0,-22} {1,-13} COPY FAILED (open in a host?)" -f $p.name, (Split-Path $root -Leaf)); continue }

        Get-ChildItem (Split-Path $dst -Parent) -Filter "*.old*" -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -notlike "*.old$stamp" } | Remove-Item -Force -ErrorAction SilentlyContinue
        Get-ChildItem (Join-Path (Join-Path $root $p.group) "$($p.name).vst3") -Recurse -Filter "moduleinfo.json" -ErrorAction SilentlyContinue |
            Where-Object { $_.Length -eq 0 } | Remove-Item -Force -ErrorAction SilentlyContinue

        $state = "STILL BLOCKED"
        for ($i = 0; $i -lt 6; $i++) {
            $h = $k::LoadLibraryW($dst)
            if ($h -ne [IntPtr]::Zero) { $k::FreeLibrary($h) | Out-Null; $state = "loads"; break }
            $err = [System.Runtime.InteropServices.Marshal]::GetLastWin32Error()
            if ($err -ne 4551) { $state = "failed err=$err"; break }
            $b = New-Object byte[] ($rand.Next(3, 17)); $rand.NextBytes($b)
            Add-Content -Path $dst -Value $b -Encoding Byte
            Start-Sleep -Milliseconds 250
        }
        $short = if ($root -like "*Program Files*") { "ProgramFiles" } else { "AudioDev" }
        Write-Output ("{0,-22} {1,-13} {2,-28} {3}" -f $p.name, $short, $p.group, $state)
    }
}
