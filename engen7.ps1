# Build EnGen7 inside the Docker dev container from Windows.
#   .\engen7.ps1 editor     # EnGen7Editor.exe + engine.dll
#   .\engen7.ps1 module     # just engine.dll (hot reload)
#   .\engen7.ps1 wii        # Engine .dol
#   .\engen7.ps1 shell      # interactive shell in the container
Set-Location $PSScriptRoot
if ($args.Count -gt 0 -and $args[0] -eq 'shell') {
    docker compose run --rm dev bash
} else {
    docker compose run --rm dev engen7 @args
}
exit $LASTEXITCODE
