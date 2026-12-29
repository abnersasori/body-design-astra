param([string]$Nombre="abra",[int]$X=1440,[int]$Y=810,[string]$Dispositivo="d3d12",[string]$Build="editor",[int]$Escala=82,[switch]$RevisarLibro,[int]$Hoja=0)
$ErrorActionPreference="Stop"
$laboratorio=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$revision=if($env:ASTRA_TOMA){$env:ASTRA_TOMA}else{'primera'}
if($revision -notmatch '^[a-zA-Z0-9_-]{1,56}$'){throw 'Revisá el nombre de rodaje.'}
$w=Join-Path $laboratorio ('Saved/Corazon/'+$revision)
$astra=$laboratorio
$motor=if($env:ASTRA_UE){$env:ASTRA_UE}else{Join-Path $HOME 'Epic Games/UE_5.9'}
$ue=Join-Path $motor 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$lst=Join-Path $w "$Nombre.json"
$log=Join-Path $w "$Nombre.log"
$t=@()
if ($Build -eq "editor") {
  $t+=@("""$astra/AnatomyAstra.uproject""","-game","-ddc=BodyGraph","""-LocalDataCachePath=$astra/DerivedDataCache""")
} else {
  $ue=Join-Path "$astra/$Build" "Windows/AnatomyAstra/Binaries/Win64/AnatomyAstra.exe"
}
$t+=@("-RenderOffscreen","-unattended","-nosplash","-nosound","-nopause","-NoLiveCoding","-DisablePlugins=UdpMessaging,TcpMessaging,TraceUtilities,EditorTraceUtilities","-traceautostart=0","-NoScreenMessages","-ForceRes","-windowed","-ResX=$X","-ResY=$Y","-$Dispositivo","-Astra=p_aire","""-AstraLista=$lst""","""-abslog=$log""","""-ExecCmds=r.ScreenPercentage $Escala,r.AntiAliasingMethod 2,r.DynamicGlobalIlluminationMethod 0,r.ReflectionMethod 0,r.Shadow.Virtual.Enable 0,r.MotionBlurQuality 0,r.VolumetricFog 0,r.SSR.Quality 0,r.Streaming.PoolSize 420,r.VSync 0,t.MaxFPS 36""")
if($RevisarLibro){$t+=@("-AstraRevisarLibro","-AstraRevisarHoja=$Hoja")}
$p=Start-Process -FilePath $ue -ArgumentList $t -WorkingDirectory $astra -WindowStyle Hidden -PassThru
Write-Output "pid $($p.Id)"
$p.WaitForExit()
Write-Output "exit $($p.ExitCode)"
Get-Content $log -Tail 5


