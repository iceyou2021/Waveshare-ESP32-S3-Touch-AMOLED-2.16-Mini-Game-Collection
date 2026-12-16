param(
  [string]$BuildDir = "",
  [ValidatePattern('^v[0-9]+$')][string]$Version = '',
  [string]$OtaImageUrl = ''
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$otaHeader = Get-Content -Raw (Join-Path $Root 'include/ota_manifest.h')
if ($otaHeader -notmatch 'FirmwareVersion\s*=\s*(\d+)') { throw 'Missing firmware version.' }
$versionNumber = $Matches[1]
if (-not $Version) { $Version = "v$versionNumber" }
if ($Version -ne "v$versionNumber") { throw 'Version must match FirmwareVersion in include/ota_manifest.h.' }
if ($otaHeader -notmatch 'DefaultManifestUrl\s*=\s*"(https://[^\"]+)/ota/manifest\.txt"') { throw 'Missing default OTA repository URL.' }
$otaBase = $Matches[1]
if ($OtaImageUrl) {
  $uri = $null
  if ($OtaImageUrl.Length -gt 768 -or ![Uri]::TryCreate($OtaImageUrl,[UriKind]::Absolute,[ref]$uri) -or $uri.Scheme -ne 'https' -or $uri.UserInfo -or $uri.Fragment) {
    throw 'OtaImageUrl must be a public HTTPS URL without credentials or fragment.'
  }
}
if (-not $BuildDir) {
  $sha = [System.Security.Cryptography.SHA256]::Create()
  try { $hash = [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($Root))).Replace('-','').Substring(0,12) }
  finally { $sha.Dispose() }
  $BuildDir = Join-Path ([IO.Path]::GetTempPath()) "pocket-arcade-$hash-build"
}
$BuildDir = [IO.Path]::GetFullPath($BuildDir)
if ($BuildDir -match '[^\x00-\x7F]') { throw 'BuildDir must contain ASCII characters for the ESP32 linker.' }
$core = if ($env:PLATFORMIO_CORE_DIR) { $env:PLATFORMIO_CORE_DIR } else { Join-Path $HOME '.platformio' }
$esptool = Join-Path $core 'packages/tool-esptool/esptool.exe'
$bootApp = Join-Path $core 'packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'
$oldBuild = $env:PLATFORMIO_BUILD_DIR
$oldUtf8 = $env:PYTHONUTF8
Push-Location $Root
try {
  $env:PLATFORMIO_BUILD_DIR = $BuildDir
  $env:PYTHONUTF8 = '1'
  & pio run -e waveshare_216
  if ($LASTEXITCODE -ne 0) { throw 'PlatformIO build failed.' }
  if (-not (Test-Path -LiteralPath $esptool)) { throw "Missing esptool: $esptool" }
  $out = Join-Path $Root 'firmware'
  New-Item -ItemType Directory -Force -Path $out | Out-Null
  $build = Join-Path $BuildDir 'waveshare_216'
  $app = Join-Path $out "pocket-arcade-$Version-app.bin"
  $merged = Join-Path $out "pocket-arcade-$Version-merged.bin"
  Copy-Item -LiteralPath (Join-Path $build 'firmware.bin') -Destination $app -Force
  & $esptool --chip esp32s3 merge-bin --flash-mode dio --flash-freq 80m --flash-size 16MB -o $merged `
    0x0 (Join-Path $build 'bootloader.bin') 0x8000 (Join-Path $build 'partitions.bin') `
    0xe000 $bootApp 0x10000 $app
  if ($LASTEXITCODE -ne 0) { throw 'Image merge failed.' }
  $otaDir = Join-Path $Root 'ota'
  New-Item -ItemType Directory -Force -Path $otaDir | Out-Null
  $appHash = (Get-FileHash -LiteralPath $app -Algorithm SHA256).Hash.ToLowerInvariant()
  $appSize = (Get-Item -LiteralPath $app).Length
  if ($appSize -gt 0x640000) { throw 'Application exceeds the OTA partition size.' }
  # Keep in sync with ota::PartSize. Parts are served as independent files.
  $partSize = 64 * 1024
  $partDir = "$app.parts"
  New-Item -ItemType Directory -Force -Path $partDir | Out-Null
  $stream = [IO.File]::OpenRead($app)
  try {
    $buffer = [byte[]]::new($partSize)
    $index = 0
    while ($stream.Position -lt $stream.Length) {
      $count = 0
      while ($count -lt $partSize) {
        $read = $stream.Read($buffer, $count, $partSize - $count)
        if (!$read) { break }
        $count += $read
      }
      if (!$count) { throw 'Unexpected end of application image.' }
      $partPath = Join-Path $partDir ('{0:D3}.bin' -f $index)
      if ($count -eq $partSize) { [IO.File]::WriteAllBytes($partPath, $buffer) }
      else {
        $last = [byte[]]::new($count)
        [Array]::Copy($buffer, $last, $count)
        [IO.File]::WriteAllBytes($partPath, $last)
      }
      $index++
    }
  } finally { $stream.Dispose() }
  $imageUrl = if ($OtaImageUrl) { $OtaImageUrl } else { "$otaBase/firmware/pocket-arcade-$Version-app.bin" }
  $manifest = "format=1`nboard=waveshare-216`nversion=$versionNumber`nurl=$imageUrl`nsize=$appSize`nsha256=$appHash`n"
  [IO.File]::WriteAllText((Join-Path $otaDir 'manifest.txt'), $manifest, [Text.UTF8Encoding]::new($false))
  Get-ChildItem -LiteralPath $out -Filter '*.bin' -File | Get-FileHash -Algorithm SHA256 | ForEach-Object { "$($_.Hash)  $([IO.Path]::GetFileName($_.Path))" } |
    Set-Content -Encoding utf8 (Join-Path $out 'SHA256SUMS.txt')
  Write-Host "Firmware images: $out"
}
finally {
  $env:PLATFORMIO_BUILD_DIR = $oldBuild
  $env:PYTHONUTF8 = $oldUtf8
  Pop-Location
}
