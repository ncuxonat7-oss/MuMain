# T-188 r5/r6: собрать тестовый EXE с вариантом A (волна) поверх кандидата r4.
# Только тестовый клиент. Рабочий клиент, DEV-сервер и релизы не трогает.
# Запуск (Lenovo, из клона MuMain на этой ветке):
#   powershell -NoProfile -File patches\t188-wave-a\Build-T188-r5.ps1
param(
    [string]$Tag = 'r6',
    # Эффект атаки BK (меч Mantra 0:41 / Equilibrium 0:29 +15): отдельная проба поверх волны, например -Tag r7 -Attack.
    [switch]$Attack,
    [string]$Source = 'C:\MuHome\agents\media\T-188\candidate-r4',
    [string]$Target = "C:\MuHome\agents\media\T-188\candidate-$Tag"
)
$Up = $Tag.ToUpperInvariant()
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = (& git -C $here rev-parse --show-toplevel).Trim()
$commit = (& git -C $here rev-parse HEAD).Trim()
$dirty = (& git -C $here status --porcelain -- patches/t188-wave-a)
if ($dirty) { throw "patches/t188-wave-a has uncommitted changes; build only from a commit" }

# r4 база, которую правит r5 (SHA EqSet179Impl.inl из candidate-r4 на 11.12).
$expectedBase = '79C0EBC8501FE6685F49CE6A1BFEE7BCE6DEE8F310E767E358A49A1C8158EDC9'
$baseSha = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $Source 'src\EqSet179Impl.inl')).Hash
if ($baseSha -ne $expectedBase) { throw "candidate-r4 EqSet179Impl.inl SHA $baseSha != $expectedBase" }
if (Test-Path -LiteralPath $Target) { throw "$Target already exists; move it to quarantine first" }

New-Item -ItemType Directory -Path $Target, "$Target\obj", "$Target\logs" | Out-Null
Copy-Item -Recurse -LiteralPath (Join-Path $Source 'src') -Destination $Target
foreach ($f in 'build.cmd', 'link.rsp', 'Run-Build.ps1') {
    $text = [IO.File]::ReadAllText((Join-Path $Source $f))
    $text = $text -replace 'candidate-r4', "candidate-$Tag" -replace 'Main_DEV_T188_R4', "Main_DEV_T188_$Up"
    [IO.File]::WriteAllText((Join-Path $Target $f), $text)
}
$overlay = @('EqSet179Impl.inl', 'EqSet188WaveA.inl')
if ($Attack) { $overlay += 'EqAttack188.inl' }
foreach ($f in $overlay) {
    Copy-Item -Force -LiteralPath (Join-Path $here "src\$f") -Destination (Join-Path $Target "src\$f")
}

if ($Attack) {
    # Два крючка в ZzzCharacter.cpp кандидата: подключение модуля и вызов после свечения якорей PR 127.
    $zc = Join-Path $Target 'src\ZzzCharacter.cpp'
    $text = [IO.File]::ReadAllText($zc)
    $inc = '#include "EqSet179Impl.inl"'
    $call = 'Equilibrium::WeaponFx::EmitBoneEffects(b,BoneTransform,Type,o);'
    foreach ($a in $inc, $call) {
        $n = ([regex]::Matches($text, [regex]::Escape($a))).Count
        if ($n -ne 1) { throw "ZzzCharacter.cpp: anchor '$a' found $n times (need 1)" }
    }
    # EquilibriumWeaponGrade.h нужен модулю раньше, чем его подключает ZzzCharacter (правка Дотика d702c18).
    $text = $text.Replace($inc, $inc + "`r`n" + '#include "EquilibriumWeaponGrade.h"' + "`r`n" + '#include "EqAttack188.inl"')
    # r8: вызов PR 127 заменяется на EmitAnchors — вне удара он вызывает штатный EmitBoneEffects,
    # во время удара делит общий лимит 10 спрайтов с нашим слоем.
    $text = $text.Replace($call, 'Attack188::EmitAnchors(b,BoneTransform,Type,o,c,f,RenderType);' + "`r`n" + '    Attack188::Emit(b,BoneTransform,Type,c,f,RenderType);')
    [IO.File]::WriteAllText($zc, $text)
}

& powershell -NoProfile -File (Join-Path $Target 'Run-Build.ps1')
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE), see $Target\logs" }

$exe = Join-Path $Target "Main_DEV_T188_$Up.exe"
$prov = [ordered]@{
    task       = "T-188 $Tag wave A (test client only)"
    repo       = 'ncuxonat7-oss/MuMain'
    commit     = $commit
    base       = @{ candidate = $Source; EqSet179Impl = $baseSha }
    attack     = [bool]$Attack
    overlay    = @(foreach ($f in $overlay + @(if ($Attack) { 'ZzzCharacter.cpp' })) {
                     @{ file = "src/$f"; sha256 = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $Target "src\$f")).Hash } })
    exe        = @{ path = $exe; sha256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $exe).Hash }
    builtAt    = (Get-Date -Format o)
    release    = $false
}
$prov | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $Target 'PROVENANCE.json') -Encoding utf8
Write-Output ("T-188 {0} built: {1}" -f $Tag, $prov.exe.sha256)
