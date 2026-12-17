param(
    [string]$CMake = 'cmake',
    [string[]]$SdkPrefix = @(),
    [string]$BundleId = $env:OBS_UTILS_BUNDLE_ID
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$platform = if ($IsWindows) { 'windows-x64' } elseif ($IsMacOS) { 'macos-arm64' } else { 'linux-x64' }
$architecture = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString()
$expected = if ($IsMacOS) { 'Arm64' } else { 'X64' }
if ($architecture -ne $expected) { throw "Architecture attendue pour $platform = $expected." }
if ($IsMacOS -and !$BundleId) { throw 'Renseignez OBS_UTILS_BUNDLE_ID.' }

function Run([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program a échoué ($LASTEXITCODE)." }
}
function Expand-Verified([string]$Url, [string]$Destination) {
    $name = [IO.Path]::GetFileName($Url)
    $file = Join-Path $work $name
    if (!(Test-Path -LiteralPath $file)) {
        Invoke-WebRequest $Url -OutFile "$file.partial"
        Move-Item -LiteralPath "$file.partial" -Destination $file
    }
    if ((Get-FileHash -LiteralPath $file).Hash -ne $lock[$name]) {
        throw "SHA-256 incorrect pour $file. Supprimez cette archive avant de réessayer."
    }
    New-Item -ItemType Directory -Force $Destination | Out-Null
    Push-Location $Destination
    try {
        Run $CMake @('-E', 'tar', 'xf', $file)
    } finally {
        Pop-Location
    }
}

$work = Join-Path $root "build/$platform"
New-Item -ItemType Directory -Force $work | Out-Null
$generator = if ($IsWindows) { @('-G', 'Visual Studio 17 2022', '-A', 'x64') }
             elseif ($IsMacOS) { @('-G', 'Xcode', '-DCMAKE_OSX_ARCHITECTURES=arm64') }
             else { @('-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release') }
$pluginOptions = @()
if (!$SdkPrefix) {
    $lock = Get-Content "$PSScriptRoot/dependencies.json" -Raw | ConvertFrom-Json -AsHashtable
    Expand-Verified 'https://github.com/obsproject/obs-studio/archive/refs/tags/32.2.1.zip' "$work/source"
    $pattern = if ($IsWindows) { 'windows-*-x64.zip' } elseif ($IsMacOS) { 'macos-*-arm64.tar.xz' }
    foreach ($asset in ($lock.Keys | Where-Object { $pattern -and $_ -like $pattern })) {
        $destination = Join-Path $work ([IO.Path]::GetFileNameWithoutExtension($asset))
        Expand-Verified "https://github.com/obsproject/obs-deps/releases/download/2026-07-15/$asset" $destination
        $candidates = @($destination) + @(Get-ChildItem -LiteralPath $destination -Directory |
            Select-Object -ExpandProperty FullName)
        $SdkPrefix += @($candidates | Where-Object {
            (Test-Path "$_/include") -or (Test-Path "$_/lib/cmake")
        })
    }

    $sdk = "$work/sdk"
    Run $CMake (@('-S', "$work/source/obs-studio-32.2.1", '-B', "$work/obs",
        '-DOBS_VERSION_OVERRIDE=32.2.1', '-DENABLE_FRONTEND=OFF', '-DENABLE_PLUGINS=OFF',
        '-DENABLE_SCRIPTING=OFF', '-DENABLE_WAYLAND=OFF', '-DENABLE_PULSEAUDIO=OFF',
        "-DCMAKE_PREFIX_PATH=$($SdkPrefix -join ';')") + $generator)
    Run $CMake @('--build', "$work/obs", '--config', 'Release', '--target',
        'obs-frontend-api', '--parallel')
    Run $CMake @('--install', "$work/obs", '--config', 'Release',
        '--component', 'Development', '--prefix', $sdk)
    $SdkPrefix = @($sdk) + $SdkPrefix
    if ($IsMacOS) {
        $pluginOptions += "-Dlibobs_DIR=$sdk/Frameworks/libobs.framework/Resources/cmake"
    }
}

Run $CMake (@('-S', $root, '-B', "$work/plugin",
    "-DCMAKE_PREFIX_PATH=$($SdkPrefix -join ';')", "-DOBS_UTILS_BUNDLE_ID=$BundleId") + $generator + $pluginOptions)
Run $CMake @('--build', "$work/plugin", '--config', 'Release', '--parallel')
$ctest = if ([IO.Path]::IsPathRooted($CMake)) {
    Join-Path (Split-Path $CMake) $(if ($IsWindows) { 'ctest.exe' } else { 'ctest' })
} else { 'ctest' }
$previousPath = $env:PATH
try {
    if ($IsWindows) {
        $env:PATH = (($SdkPrefix | ForEach-Object { "$_/bin" }) -join ';') + ";$previousPath"
    }
    Run $ctest @('--test-dir', "$work/plugin", '-C', 'Release', '--output-on-failure')
} finally {
    $env:PATH = $previousPath
}

$stage = Join-Path $work ("stage-" + [guid]::NewGuid().ToString('N'))
Run $CMake @('--install', "$work/plugin", '--config', 'Release', '--prefix', $stage)
$module = switch ($platform) {
    'windows-x64' { 'obs-plugin-utils/obs-plugin-utils.dll' }
    'macos-arm64' { 'obs-plugin-utils.plugin/Contents/MacOS/obs-plugin-utils' }
    'linux-x64' { 'obs-plugin-utils/obs-plugin-utils.so' }
}
$locale = if ($IsMacOS) { 'obs-plugin-utils.plugin/Contents/Resources/locale' }
          else { 'obs-plugin-utils/data/locale' }
foreach ($entry in @($module, "$locale/en-US.ini", "$locale/fr-FR.ini", 'install.txt', 'LICENSE')) {
    if (!(Test-Path -LiteralPath "$stage/$entry" -PathType Leaf)) { throw "Fichier absent : $entry." }
}

$version = (Get-Content "$work/plugin/VERSION" -Raw).Trim()
if ($version -notmatch '^[0-9]+\.[0-9]+\.[0-9]+$') {
    throw "Version de paquet invalide ($version)."
}
$package = "$root/dist/$platform/$version"
New-Item -ItemType Directory -Force $package | Out-Null
$name = "obs-plugin-utils-$version-$platform-unsigned"
$archive = "$name.zip"
if ($IsWindows) {
    Compress-Archive -Path "$stage/*" -DestinationPath "$package/$archive" -Force
} elseif ($IsMacOS) {
    Run ditto @('-c', '-k', $stage, "$package/$archive")
} else {
    Push-Location $stage
    try {
        Run $CMake @('-E', 'tar', 'cf', "$package/$archive", '--format=zip', '.')
    } finally {
        Pop-Location
    }
}
Run $CMake @('-E', 'tar', 'tf', "$package/$archive")
"$((Get-FileHash -LiteralPath "$package/$archive").Hash.ToLowerInvariant())  $archive" |
    Set-Content "$package/SHA256SUMS.txt"


if ($env:GITHUB_OUTPUT) {
    "version=$version" >> $env:GITHUB_OUTPUT
}
