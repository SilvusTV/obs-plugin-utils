param(
    [Parameter(Mandatory)][string]$Ref,
    [string]$Repository,
    [string]$Destination = 'artifacts'
)
$ErrorActionPreference = 'Stop'
if (!(Get-Command gh -ErrorAction SilentlyContinue)) { throw 'Installez GitHub CLI puis utilisez gh auth login.' }
function Invoke-Gh {
    & gh @args
    if ($LASTEXITCODE -ne 0) { throw "GitHub CLI a échoué ($LASTEXITCODE)." }
}
Invoke-Gh auth status
if (!$Repository) {
    $Repository = Invoke-Gh repo view --json nameWithOwner --jq .nameWithOwner
}
$request = [guid]::NewGuid().ToString('N')
Invoke-Gh workflow run build.yml --repo $Repository --ref $Ref -f "request=$request"
$id = $null
for ($attempt = 0; $attempt -lt 60 -and !$id; ++$attempt) {
    $runs = Invoke-Gh run list --repo $Repository --workflow build.yml --event workflow_dispatch --limit 50 --json databaseId,displayTitle
    $id = ($runs | ConvertFrom-Json | Where-Object displayTitle -EQ "Paquets $request").databaseId
    if (!$id) { Start-Sleep -Seconds 5 }
}
if (!$id) { throw "Exécution introuvable pour la demande $request." }
Invoke-Gh run watch $id --repo $Repository --exit-status
$folder = Join-Path $Destination $id
Invoke-Gh run download $id --repo $Repository --dir $folder
Write-Host "Paquets téléchargés dans $folder."
