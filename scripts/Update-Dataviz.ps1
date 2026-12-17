param([Parameter(Mandatory=$true)][string]$InstallDir,[int]$AppPid=0,[switch]$SilentIfCurrent)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
function Show-Notice([string]$Message,[string]$Title='Dataviz Updates',[string]$Kind='Information') {
    $icon = [System.Windows.Forms.MessageBoxIcon]::Information
    if ($Kind -eq 'Error') { $icon = [System.Windows.Forms.MessageBoxIcon]::Error }
    [void][System.Windows.Forms.MessageBox]::Show($Message,$Title,[System.Windows.Forms.MessageBoxButtons]::OK,$icon)
}
function Get-AssetUrl($Release,[string]$Name) {
    $items=@($Release.assets | Where-Object { $_.name -ceq $Name })
    if($items.Count -ne 1){throw "Missing release asset: $Name"}
    $url=[string]$items[0].browser_download_url
    if(-not $url.StartsWith('https://github.com/serugyafahad/Dataviz/releases/download/')){throw "Unexpected asset URL: $Name"}
    return $url
}
function Assert-SafePath([string]$Path) {
    if([string]::IsNullOrWhiteSpace($Path) -or [IO.Path]::IsPathRooted($Path) -or $Path.Contains(':')){throw 'Invalid update path.'}
    $parts=$Path -split '[\\/]'
    if(($parts -contains '..') -or ($parts -contains '.')){throw 'Unsafe update path.'}
}
$mutex=New-Object System.Threading.Mutex($false,'Local\DatavizUpdate')
$owned=$false
$stage=$null
try {
    try{$owned=$mutex.WaitOne(0)}catch [Threading.AbandonedMutexException]{$owned=$true}
    if(-not $owned){return}
    [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
    $install=[IO.Path]::GetFullPath($InstallDir)
    $current=0
    $versionFile=Join-Path $install 'build-info.txt'
    if(Test-Path -LiteralPath $versionFile){$v=(Get-Content -LiteralPath $versionFile -Raw).Trim();if($v -match '^\d+$'){$current=[int]$v}}
    $release=Invoke-RestMethod -Uri 'https://api.github.com/repos/serugyafahad/Dataviz/releases/latest' -Headers @{'User-Agent'='Dataviz-Updater';'Accept'='application/vnd.github+json'} -TimeoutSec 25
    if([string]$release.tag_name -notmatch '^build-(\d+)$'){throw 'Unrecognized Dataviz release version.'}
    $version=[int]$Matches[1]
    if($version -le $current){if(-not $SilentIfCurrent){Show-Notice 'Dataviz is already up to date.'};return}
    $choice=[System.Windows.Forms.MessageBox]::Show("Dataviz build $version is available. Install this update now? Your datasets and projects will not be modified.",'Dataviz Update Available',[System.Windows.Forms.MessageBoxButtons]::YesNo,[System.Windows.Forms.MessageBoxIcon]::Question)
    if($choice -ne [System.Windows.Forms.DialogResult]::Yes){return}

    $stage=Join-Path ([IO.Path]::GetTempPath()) ('Dataviz-update-'+[Guid]::NewGuid().ToString('N'))
    $downloads=Join-Path $stage 'downloads'
    $payload=Join-Path $stage 'payload'
    New-Item -ItemType Directory -Path $downloads,$payload -Force | Out-Null
    $manifestFile=Join-Path $downloads 'Dataviz-manifest.json'
    $hashFile=Join-Path $downloads 'Dataviz-manifest.sha256'
    Invoke-WebRequest -UseBasicParsing -Uri (Get-AssetUrl $release 'Dataviz-manifest.json') -OutFile $manifestFile -TimeoutSec 120
    Invoke-WebRequest -UseBasicParsing -Uri (Get-AssetUrl $release 'Dataviz-manifest.sha256') -OutFile $hashFile -TimeoutSec 30
    $expected=(Get-Content -LiteralPath $hashFile -Raw).Trim()
    $actual=(Get-FileHash -LiteralPath $manifestFile -Algorithm SHA256).Hash.ToLowerInvariant()
    if($expected -notmatch '^[0-9a-f]{64}$' -or $actual -cne $expected.ToLowerInvariant()){throw 'Manifest SHA-256 verification failed.'}
    $manifest=Get-Content -LiteralPath $manifestFile -Raw | ConvertFrom-Json
    if([int]$manifest.schema -ne 1 -or [int]$manifest.version -ne $version -or @($manifest.files).Count -lt 1){throw 'Invalid update manifest.'}

    $count=0
    foreach($record in @($manifest.files)){
        $relative=[string]$record.path
        $asset=[string]$record.asset
        Assert-SafePath $relative
        if([string]::IsNullOrWhiteSpace($asset) -or $asset -match '[/\\:]'){throw 'Invalid asset name in manifest.'}
        if([string]$record.sha256 -notmatch '^[0-9a-fA-F]{64}$' -or [long]$record.size -lt 0){throw "Invalid integrity data for $relative"}
        $download=Join-Path $downloads $asset
        Invoke-WebRequest -UseBasicParsing -Uri (Get-AssetUrl $release $asset) -OutFile $download -TimeoutSec 180
        $fileHash=(Get-FileHash -LiteralPath $download -Algorithm SHA256).Hash
        $fileSize=(Get-Item -LiteralPath $download).Length
        if($fileHash -ine [string]$record.sha256 -or $fileSize -ne [long]$record.size){throw "Integrity verification failed for $relative. Existing installation was not changed."}
        $destination=Join-Path $payload ($relative -replace '/', [IO.Path]::DirectorySeparatorChar)
        $parent=Split-Path -Parent $destination
        if(-not(Test-Path -LiteralPath $parent)){New-Item -ItemType Directory -Path $parent -Force | Out-Null}
        Copy-Item -LiteralPath $download -Destination $destination
        $count++
    }
    $newVersionFile=Join-Path $payload 'build-info.txt'
    $newExe=Join-Path $payload 'Dataviz.exe'
    if(-not(Test-Path -LiteralPath $newExe) -or -not(Test-Path -LiteralPath $newVersionFile)){throw 'Update is missing its executable or build number.'}
    if([int](Get-Content -LiteralPath $newVersionFile -Raw).Trim() -ne $version){throw 'Payload version does not match release.'}

    $managed=Join-Path $env:LOCALAPPDATA 'Dataviz\versions'
    $target=Join-Path $managed "build-$version"
    if(Test-Path -LiteralPath $target){throw "Build $version already exists. No existing files were overwritten."}
    New-Item -ItemType Directory -Path $managed -Force | Out-Null
    if($AppPid -gt 0){
        $choice=[System.Windows.Forms.MessageBox]::Show("All $count files passed integrity checks. Click Yes, then close this Dataviz window to finish installation. Your previous version will be retained.",'Ready to Install',[System.Windows.Forms.MessageBoxButtons]::YesNo,[System.Windows.Forms.MessageBoxIcon]::Information)
        if($choice -ne [System.Windows.Forms.DialogResult]::Yes){return}
        Wait-Process -Id $AppPid -ErrorAction SilentlyContinue
    }
    Move-Item -LiteralPath $payload -Destination $target
    $newExe=Join-Path $target 'Dataviz.exe'
    if(-not(Test-Path -LiteralPath $newExe)){throw 'New executable missing after installation.'}
    $desktop=[Environment]::GetFolderPath('Desktop')
    $shell=New-Object -ComObject WScript.Shell
    $shortcut=$shell.CreateShortcut((Join-Path $desktop 'Dataviz Studio.lnk'))
    $shortcut.TargetPath=$newExe;$shortcut.WorkingDirectory=$target;$shortcut.Save()
    if((Test-Path -LiteralPath (Join-Path $install 'Dataviz.exe')) -and $install -ne [IO.Path]::GetFullPath($target)){
        $previous=$shell.CreateShortcut((Join-Path $desktop 'Dataviz Studio (Previous Version).lnk'))
        $previous.TargetPath=Join-Path $install 'Dataviz.exe';$previous.WorkingDirectory=$install;$previous.Save()
    }
    Start-Process -FilePath $newExe -WorkingDirectory $target
    Show-Notice "Dataviz build $version installed successfully. The previous installation was retained." 'Update Complete'
}
catch {
    $message='Update failed. The existing Dataviz installation was left unchanged.'+[Environment]::NewLine+[Environment]::NewLine+$_.Exception.Message
    Show-Notice $message 'Dataviz Update Failed' 'Error'
}
finally {
    if($stage -and (Test-Path -LiteralPath $stage)){Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue}
    if($owned){$mutex.ReleaseMutex()}
    $mutex.Dispose()
}
