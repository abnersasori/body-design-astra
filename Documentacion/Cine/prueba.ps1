param([string]$Nombre="abra",[int]$X=1440,[int]$Y=810,[string]$Dispositivo="d3d12",[string]$Build="editor",[int]$Escala=82)
$ErrorActionPreference="Stop"
$astra=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$motor=if($env:ASTRA_UE){$env:ASTRA_UE}else{Join-Path $HOME 'Epic Games/UE_5.9'}
$ue=Join-Path $motor 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$lst=Join-Path $PSScriptRoot "$Nombre.json"
$log=Join-Path $PSScriptRoot "$Nombre.log"
$t=@()
if ($Build -eq "editor") {
  $t+=@("""$astra/AnatomyAstra.uproject""","-game","-ddc=BodyGraph","""-LocalDataCachePath=$astra/DerivedDataCache""")
} else {
  $ue=Join-Path "$astra/$Build" "Windows/AnatomyAstra/Binaries/Win64/AnatomyAstra-Win64-Shipping.exe"
}
$t+=@("-RenderOffscreen","-unattended","-nosplash","-nosound","-nopause","-NoLiveCoding","-DisablePlugins=UdpMessaging,TcpMessaging,TraceUtilities,EditorTraceUtilities","-traceautostart=0","-NoScreenMessages","-ForceRes","-windowed","-ResX=$X","-ResY=$Y","-$Dispositivo","-Astra=p_aire","""-AstraLista=$lst""","""-abslog=$log""","""-ExecCmds=r.ScreenPercentage $Escala,r.AntiAliasingMethod 2,r.DynamicGlobalIlluminationMethod 0,r.ReflectionMethod 0,r.Shadow.Virtual.Enable 0,r.MotionBlurQuality 0,r.VolumetricFog 0,r.SSR.Quality 0,r.Streaming.PoolSize 420,r.VSync 0,t.MaxFPS 36""")
$p=Start-Process -FilePath $ue -ArgumentList $t -WorkingDirectory $astra -WindowStyle Hidden -PassThru
Write-Output "pid $($p.Id)"
$p.WaitForExit()
Write-Output "exit $($p.ExitCode)"
Get-Content -LiteralPath $log -Tail 5
if($p.ExitCode -ne 0){throw "Unreal terminó con código $($p.ExitCode)"}


