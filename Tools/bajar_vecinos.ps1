# Baja los cinco vecinos de Microsoft Rocketbox (MIT) a Saved/Claude/rb/vecinos. Se puede repetir: sigue donde quedó.
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
$base = 'https://raw.githubusercontent.com/microsoft/Microsoft-Rocketbox/0943055db6ec570bcef9f2c8b41c9e5467c808f9/Assets/Avatars/Adults'
$d = Join-Path (Split-Path $PSScriptRoot) 'Saved/Claude/rb/vecinos'
$q = @{ Mario = @('14', 'm012'); Ruben = @('05', 'm009'); Sergio = @('08', 'm014'); Osvaldo = @('07', 'm013'); Lucas = @('16', 'm019')
        Inquilino1 = @('06', 'm011'); Inquilino2 = @('09', 'm017'); Inquilino3 = @('17', 'm022'); Inquilino4 = @('04', 'm006'); Inquilino5 = @('10', 'm024') }
foreach ($k in $q.Keys) {
    $n, $m = $q[$k]; $c = Join-Path $d $k; New-Item -ItemType Directory -Force $c | Out-Null
    $lista = @{ 'cuerpo.fbx' = "Export/Male_Adult_$n.fbx" }
    foreach ($t in 'head_color', 'head_normal', 'body_color', 'body_normal', 'opacity_color') {
        if ($t -eq 'opacity_color' -and $k -in 'Mario', 'Lucas', 'Inquilino3') { continue }
        $lista["$t.tga"] = "Textures/${m}_$t.tga"
    }
    foreach ($a in $lista.Keys) {
        $f = Join-Path $c $a
        if (Test-Path $f) { continue }
        & curl.exe -sfL --retry 3 -o "$f.parte" "$base/Male_Adult_$n/$($lista[$a])"
        if ($LASTEXITCODE -eq 0) { Move-Item -Force "$f.parte" $f } else { Add-Content (Join-Path $d 'fallas.txt') "$k $a" }
    }
}
$anim = $base -replace 'Avatars/Adults$', 'Animations'
foreach ($a in @{ walk_neutral_01 = 'xy'; run_neutral_01 = 'xy'; crouch_idle = 'static'; sit_chair_breathe_01 = 'static' }.GetEnumerator()) {
    $f = Join-Path (Split-Path $d) "AS_$($a.Key).fbx"
    if (Test-Path $f) { continue }
    & curl.exe -sfL --retry 3 -o "$f.parte" "$anim/all_animations_max_motextr_$($a.Value)/m_$($a.Key).max.fbx"
    if ($LASTEXITCODE -eq 0) { Move-Item -Force "$f.parte" $f } else { Add-Content (Join-Path $d 'fallas.txt') $a.Key }
}
Set-Content (Join-Path $d 'listo.txt') (Get-Date)
