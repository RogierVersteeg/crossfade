<#
.SYNOPSIS
  Moves the CrossFade patch series onto a newer CrossPoint release.

.DESCRIPTION
  CrossFade is kept as a short, linear series of commits on top of an upstream CrossPoint tag.
  The tag it currently sits on is recorded in .crossfade-base. This script replays the series
  onto a newer tag with `git rebase --onto`, and records the new base when it succeeds.

  git rerere is switched on, so a conflict you resolve once is resolved automatically the next time.

.EXAMPLE
  ./scripts/crossfade-update.ps1 2.1.0
  ./scripts/crossfade-update.ps1 -Continue     # after resolving conflicts and `git rebase --continue`
#>
param(
  [Parameter(Position = 0)][string]$NewBase,
  [string]$UpstreamUrl = "https://github.com/crosspoint-reader/crosspoint-reader.git",
  [switch]$Continue
)
$ErrorActionPreference = "Stop"
Set-Location (git rev-parse --show-toplevel)

$baseFile = ".crossfade-base"
$pendingFile = ".git/crossfade-pending-base"

function Save-Base($tag) {
  Set-Content -Path $baseFile -Value $tag -Encoding ascii -NoNewline
  git add $baseFile
  git commit --quiet -m "chore: CrossFade now based on CrossPoint $tag"
  Write-Host "CrossFade is now based on CrossPoint $tag."
  Write-Host "Next: build (pio run -e default), test on the device, then push with --force-with-lease."
}

if ($Continue) {
  if (Test-Path ".git/rebase-merge") { throw "A rebase is still in progress: resolve conflicts and run 'git rebase --continue' first." }
  if (-not (Test-Path $pendingFile)) { throw "Nothing to finish: no update is pending." }
  $tag = (Get-Content $pendingFile -Raw).Trim()
  Remove-Item $pendingFile
  Save-Base $tag
  return
}

if (-not $NewBase) { throw "Usage: crossfade-update.ps1 <new upstream tag>, e.g. crossfade-update.ps1 2.1.0" }
if (git status --porcelain) { throw "Working tree is not clean: commit or stash your changes first." }

$oldBase = (Get-Content $baseFile -Raw).Trim()
if (-not (git remote | Select-String -Quiet "^upstream$")) { git remote add upstream $UpstreamUrl }
git fetch --quiet upstream --tags
git rev-parse --verify --quiet "refs/tags/$NewBase" | Out-Null
if ($LASTEXITCODE -ne 0) { throw "Upstream has no tag '$NewBase'. Available: $((git tag --list --sort=-creatordate | Select-Object -First 8) -join ', ')" }

git config rerere.enabled true
git config merge.conflictstyle zdiff3

# Keep the pre-update state reachable, so the update can always be undone.
$backup = "backup/crossfade-on-$oldBase"
git branch --force $backup HEAD
Write-Host "Rebasing CrossFade from $oldBase onto $NewBase (previous state kept on branch '$backup')..."

Set-Content -Path $pendingFile -Value $NewBase -Encoding ascii -NoNewline
git rebase --onto "refs/tags/$NewBase" "refs/tags/$oldBase"
if ($LASTEXITCODE -ne 0) {
  Write-Host ""
  Write-Host "Conflicts: see CROSSFADE.md ('Where CrossFade touches upstream files') for what each hook does."
  Write-Host "Resolve them, 'git add' the files, run 'git rebase --continue' until it finishes, then:"
  Write-Host "  ./scripts/crossfade-update.ps1 -Continue"
  Write-Host "To give up instead: git rebase --abort"
  exit 1
}
Remove-Item $pendingFile
git submodule update --init --recursive --quiet
Save-Base $NewBase
