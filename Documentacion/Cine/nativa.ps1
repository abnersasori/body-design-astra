param([string]$Build="editor",[int]$X=1536,[int]$Y=864,[switch]$Panel,[switch]$Lanzador,[switch]$Ubicar,[switch]$Todas,[switch]$TresPlanos,[switch]$Vaso)
$ErrorActionPreference="Stop"
$app=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$motor=if($env:ASTRA_UE){$env:ASTRA_UE}else{Join-Path $HOME 'Epic Games/UE_5.9'}
$ue=Join-Path $motor 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$log=Join-Path $PSScriptRoot ("nativa-"+$Build+".log")
$t=@()
if($Build -eq "editor"){
 $t+=@("""$app/AnatomyAstra.uproject""","-game","-ddc=BodyGraph","""-LocalDataCachePath=$app/DerivedDataCache""")
 }elseif($Lanzador){
 $ue=Join-Path "$app/$Build" 'Windows/AnatomyAstra.exe'
}else{
 $ue=Join-Path "$app/$Build" 'Windows/AnatomyAstra/Binaries/Win64/AnatomyAstra-Win64-Shipping.exe'
}
$t+=@("-RenderOffscreen","-windowed","-ForceRes","-unattended","-nosplash","-nopause","-DeterministicAudio","-AudioMixer","-AstraPruebaLocal","-NoLiveCoding","-DisablePlugins=UdpMessaging,TcpMessaging,TraceUtilities,EditorTraceUtilities","-traceautostart=0","-NoScreenMessages","-ResX=$X","-ResY=$Y","-d3d12","""-abslog=$log""","""-ExecCmds=r.ScreenPercentage 80,r.AntiAliasingMethod 2,r.DynamicGlobalIlluminationMethod 0,r.ReflectionMethod 0,r.Shadow.Virtual.Enable 0,r.MotionBlurQuality 0,r.VolumetricFog 0,r.SSR.Quality 0,r.Streaming.PoolSize 420,r.VSync 0,t.MaxFPS 36""")
if($Vaso){
    if($Panel -or $Todas -or $Ubicar -or $TresPlanos){throw 'Elegí una sola prueba al verificar la coronaria.'}
    $t+="-AstraPruebaVaso"
}
if($Panel){ $t+="-AstraPanelLocal" }
if($TresPlanos){ $t+="-AstraTresPlanos" }elseif($Ubicar -or $Todas){ $t+="-AstraOrientarLocal" }
if($Todas){ $t+="-AstraVerTodas" }
$inicio=[DateTime]::UtcNow
$p=Start-Process -FilePath $ue -ArgumentList $t -WorkingDirectory (Split-Path -Parent $ue) -WindowStyle Hidden -PassThru
Write-Output "pid $($p.Id)"
$p.WaitForExit()
Write-Output "exit $($p.ExitCode)"
if($Lanzador){
    $hasta=(Get-Date).AddMinutes(5)
    do{
        Start-Sleep -Milliseconds 500
        $hijo=Get-Process -Name AnatomyAstra-Win64-Shipping -ErrorAction SilentlyContinue|Where-Object {$_.StartTime -ge $p.StartTime -and $_.Path.StartsWith((Split-Path $ue -Parent),[StringComparison]::OrdinalIgnoreCase)}
    }while ($hijo -and (Get-Date) -lt $hasta)
}
if($p.ExitCode -ne 0){throw "La prueba de Unreal terminó con código $($p.ExitCode)"}
foreach ($d in @("$app/Saved","$app/$Build/Windows/AnatomyAstra/Saved","$env:LOCALAPPDATA/AnatomyAstra/Saved")){
    $salida=if ($Vaso){'ComprobacionVaso'}elseif ($TresPlanos){'ComprobacionTresPlanos'}elseif ($Ubicar -or $Todas){'ComprobacionUbicar'}elseif ($Panel){'ComprobacionPanelAstra'}else{'ComprobacionAstra'}
    $txt=Join-Path $d "$salida/PruebaNativa.txt"
    if((Test-Path -LiteralPath $txt) -and ((Get-Item -LiteralPath $txt).LastWriteTimeUtc -ge $inicio)){
        Write-Output $txt
        $resultado=Get-Content -LiteralPath $txt -Encoding utf8
        $resultado | Select-Object -Last 9
        if(($resultado[-1] -notmatch 'FIN\s+fallos=0\s*$') -or ($resultado -match '^FALLO')){throw 'El programa devolvió incidencias.'}
        return
    }
}
throw 'La prueba no dejó constancia nueva de su finalización.'
