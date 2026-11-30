param(
    [Parameter(Mandatory)]
    [string]$ToolchainBin
)

$ErrorActionPreference = 'Stop'
$toolchain = (Resolve-Path -LiteralPath $ToolchainBin).Path
$cxx = Join-Path $toolchain 'g++.exe'
$windres = Join-Path $toolchain 'windres.exe'
$objdump = Join-Path $toolchain 'objdump.exe'
$env:Path = "$toolchain;$env:Path"

Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path 'build/xp-x64','build/xp-objects' -Force | Out-Null
    foreach ($app in 'Merger','Viewer','Plotter') {
        $exe = "build/xp-x64/Ralvioli $app.exe"
        $resources = "build/xp-objects/${app}_res.o"
        & $windres "-DRALVIOLI_XP" "Ralvioli$app.rc" -O coff -o $resources
        if ($LASTEXITCODE -ne 0) { throw "Could not compile $app resources." }

        $libs = @('-lcomdlg32','-lgdi32','-lcomctl32','-luser32','-lshell32','-ladvapi32')
        if ($app -eq 'Plotter') { $libs += '-lsetupapi' }
        & $cxx -std=c++17 -O2 -s -DUNICODE -D_UNICODE '-D_WIN32_WINNT=0x0502' '-DWINVER=0x0502' `
            -mwindows -static -static-libgcc -static-libstdc++ `
            '-Wl,--major-os-version,5,--minor-os-version,2,--major-subsystem-version,5,--minor-subsystem-version,2' `
            -o $exe "Ralvioli$app.cpp" $resources @libs
        if ($LASTEXITCODE -ne 0) { throw "Could not build $app." }

        $pe = (& $objdump -p $exe) -join "`n"
        if ($LASTEXITCODE -ne 0 -or $pe -notmatch 'pei-x86-64' -or
            $pe -notmatch 'MajorSubsystemVersion\s+5\b' -or $pe -notmatch 'MinorSubsystemVersion\s+2\b' -or
            $pe -notmatch 'DLL Name: msvcrt\.dll' -or $pe -match 'DLL Name: (api-ms-|ucrtbase|winusb\.dll)') {
            throw "$app failed the XP x64 PE and runtime checks. Use a GCC x86_64 MinGW-w64 MSVCRT toolchain."
        }
        Write-Output "Built $exe"
    }

    Copy-Item -LiteralPath 'drivers/Algotex_USB_Plotter/libusbK.dll' -Destination 'build/xp-x64/libusbK.dll' -Force
    if (!(Test-Path -LiteralPath 'build/xp-x64/Ralvioli Plotter.ini')) {
        Copy-Item -LiteralPath 'RalvioliPlotter.ini' -Destination 'build/xp-x64/Ralvioli Plotter.ini'
    }
}
finally {
    Pop-Location
}
