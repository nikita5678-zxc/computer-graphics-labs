param(
    [ValidateRange(1, 4)]
    [int]$Lab = 1
)

$ErrorActionPreference = 'Stop'
$executable = Join-Path $PSScriptRoot "build\bin\Release\CG_Lab_$Lab.exe"
if (-not (Test-Path -LiteralPath $executable)) {
    throw 'Build the labs first: .\build.cmd'
}
$process = Start-Process -FilePath $executable -WorkingDirectory (Split-Path $executable) -Wait -PassThru
if ($process.ExitCode -ne 0) {
    throw "Lab $Lab exited with code $($process.ExitCode)."
}
