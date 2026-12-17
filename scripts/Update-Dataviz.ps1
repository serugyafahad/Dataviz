param([Parameter(Mandatory=$true)][string]$InstallDir,[int]$AppPid=0,[switch]$SilentIfCurrent)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
function Show-Notice($message,$title='Dataviz Updates') {
 [void][System.Windows.Forms.MessageBox]::Show($message,$title)
}
$mutex = New-Object System.Threading.Mutex($false,'Local\DatavizUpdate')
if (-not $mutex.WaitOne(0)) { return }
$stage=$null
try {
 [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
 $current=0
 $versionFile=Join-Path $InstallDir 'build-info.txt'
 if(Test-Path $versionFile){$current=[int](Get-Content $versionFile -Raw).Trim()}
 $release=Invoke-RestMethod -Uri 'https://api.github.com/repos/serugyafahad/Dataviz/releases/latest' -Headers @{'User-Agent'='Dataviz-Updater'} -TimeoutSec 20
 if($release.tag_name -notmatch '^build-([0-9]+)$'){throw 'Unrecognized release version.'}
 $version=[int]$Matches[1]
 if($version -le $current){if(-not $SilentIfCurrent){Show-Notice 'Dataviz is up to date.'};return}
 $choice=[System.Windows.Forms.MessageBox]::Show("Dataviz build $version is available. Download and install it? Save your work before closing the old app.",'Dataviz Updates','YesNo','Information')
 if($choice -ne 'Yes'){return}
 $stage=Join-Path ([IO.Path]::GetTempPath()) ('Dataviz-'+[Guid]::NewGuid())
 New-Item -ItemType Directory $stage | Out-Null
 foreach($name in @('Dataviz-Windows.zip','Dataviz-Windows.sha256')){
  $asset=@($release.assets | Where-Object {$_.name -eq $name})
  if($asset.Count -ne 1){throw "Missing release asset: $name"}
  $url=$asset[0].browser_download_url
  if(-not $url.StartsWith('https://github.com/serugyafahad/Dataviz/releases/download/')){throw 'Unexpected download address.'}
  Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile (Join-Path $stage $name)
 }
 $zip=Join-Path $stage 'Dataviz-Windows.zip'
 $expected=(Get-Content (Join-Path $stage 'Dataviz-Windows.sha256') -Raw).Trim()
 if($expected -notmatch '^[0-9a-fA-F]{64}$' -or (Get-FileHash $zip -Algorithm SHA256).Hash -ne $expected){throw 'Download checksum mismatch.'}
 $target=Join-Path $env:LOCALAPPDATA "Dataviz\versions\build-$version"
 $pending=Join-Path $stage 'payload'
 Expand-Archive -LiteralPath $zip -DestinationPath $pending
 if(!(Test-Path (Join-Path $pending 'Dataviz.exe')) -or [int](Get-Content (Join-Path $pending 'build-info.txt') -Raw).Trim() -ne $version){throw 'Package verification failed.'}
 if(!(Test-Path $target)){New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null; Move-Item $pending $target}
 $exe=Join-Path $target 'Dataviz.exe'
 if(!(Test-Path $exe)){throw 'Installed executable missing.'}
 $desktop=[Environment]::GetFolderPath('Desktop')
 $shortcut=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $desktop 'Dataviz Studio.lnk'))
 $shortcut.TargetPath=$exe;$shortcut.WorkingDirectory=$target;$shortcut.Save()
 Show-Notice 'Update installed. Save your work and close the old Dataviz window. The new build will open automatically.'
 if($AppPid -gt 0){Wait-Process -Id $AppPid -ErrorAction SilentlyContinue}
 Start-Process -FilePath $exe -WorkingDirectory $target
} catch {if(-not $SilentIfCurrent -or $stage){Show-Notice $_.Exception.Message 'Dataviz update failed'}}
finally {if($stage -and (Test-Path $stage)){Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue};$mutex.ReleaseMutex();$mutex.Dispose()}
