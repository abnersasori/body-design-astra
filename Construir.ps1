param(
 [ValidateSet('Entorno','Editor','Juego','Paquete','Prueba','Panel','PruebaWindows','PanelWindows','Ubicar','UbicarWindows','UbicarTodo','UbicarTodoWindows','Planos','PlanosWindows','PlanosTodo','PlanosTodoWindows')]
 [string]$Accion='Entorno',
 [string]$Motor=$env:ASTRA_UE,
 [ValidateRange(1,32)][int]$Nucleos=2,
 [ValidateRange(960,7680)][int]$X=1536,
 [ValidateRange(640,4320)][int]$Y=864,
 [ValidatePattern('^[a-zA-Z][a-zA-Z0-9_-]{0,32}$')][string]$Carpeta='SalidaDocente',
 [switch]$Cine
)
$ErrorActionPreference='Stop'
# El lector necesita sus modelos, la base de datos y el motor en archivos físicos.
# Se copian sólo las rutas enumeradas del lector local, conservando sus huellas.
function Copiar-CoordinacionAstra([string]$Proyecto,[string]$Compilado){
  $origen=[System.IO.Path]::GetFullPath((Join-Path $Proyecto 'Coordinacion'))
  $raiz=[System.IO.Path]::GetFullPath((Join-Path $Compilado 'Coordinacion'))
  $catalogo=Join-Path $origen 'distribucion_cardio.json'
  if(!(Test-Path -LiteralPath $catalogo -PathType Leaf)){throw 'Falta el índice del lector.'}
  $informe=Get-Content -LiteralPath $catalogo -Raw -Encoding utf8 | ConvertFrom-Json
  if ($informe.archivos_detalle.Count -ne $informe.archivos -or $informe.version -ne 1){throw 'El inventario del lector está incompleto.'}
  $vistos=@{}
  foreach($f in $informe.archivos_detalle){
    $ruta=[string]$f.ruta
    if ($ruta -notmatch '^[a-zA-Z0-9_]' -or $ruta -match '[:*?]' -or $vistos.ContainsKey($ruta)){throw "Ruta no válida $ruta"}
    $vistos[$ruta]=$true
    $a=[System.IO.Path]::GetFullPath((Join-Path $origen $ruta))
    $b=[System.IO.Path]::GetFullPath((Join-Path $raiz $ruta))
    if (!$a.StartsWith($origen+'\',[System.StringComparison]::OrdinalIgnoreCase) -or !$b.StartsWith($raiz+'\',[System.StringComparison]::OrdinalIgnoreCase)){throw "Ruta no válida $ruta"}
    if ((Get-FileHash -LiteralPath $a -Algorithm SHA256).Hash -ne $f.sha256){throw "Origen modificado $ruta"}
    if (!(Test-Path -LiteralPath $b -PathType Leaf)){
      [void][System.IO.Directory]::CreateDirectory([System.IO.Path]::GetDirectoryName($b))
      [System.IO.File]::Copy($a,$b,$false)
    }
    if ((Get-FileHash -LiteralPath $b -Algorithm SHA256).Hash -ne $f.sha256){throw "Archivo de lectura distinto en $ruta"}
  }
  foreach($ruta in @($informe.motor,$informe.consulta,'CardioGrafo/cardio.sqlite3','atlas.sqlite3')){
    if(!$vistos.ContainsKey($ruta)){throw "El paquete no contiene $ruta"}
  }
  $copia=Join-Path $raiz 'distribucion_cardio.json'
  if(!(Test-Path -LiteralPath $copia)){[System.IO.File]::Copy($catalogo,$copia,$false)}
  if((Get-FileHash -LiteralPath $copia).Hash -ne (Get-FileHash -LiteralPath $catalogo).Hash){throw 'Inventario distinto en el destino.'}
  Write-Output "Lector de cardiología verificado en $raiz · $($informe.archivos) archivos"
}

$app=$PSScriptRoot
$proyecto=Join-Path $app 'AnatomyAstra.uproject'
if(-not $Motor){$Motor=Join-Path $HOME 'Epic Games/UE_5.9'}
$Motor=(Resolve-Path -LiteralPath $Motor).Path
$env:ASTRA_UE=$Motor
$ue=Join-Path $Motor 'Engine'
$editor=Join-Path $ue 'Binaries/Win64/UnrealEditor-Cmd.exe'
$ubt=Join-Path $ue 'Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll'
$uat=Join-Path $ue 'Binaries/DotNET/AutomationTool/AutomationTool.dll'
$runtime=Get-ChildItem -Path "$ue/Binaries/ThirdParty/DotNet/*/win-x64/dotnet.exe" -File | Sort-Object -Property FullName -Descending | Select-Object -First 1
if(-not $runtime){throw 'Revisá el .NET incluido en Unreal.'}
foreach ($f in @($editor,$ubt,$uat,$proyecto)){if(-not(Test-Path -LiteralPath $f -PathType Leaf)){throw "Falta $f"}}
Write-Output "Unreal $Motor" "Proyecto $proyecto" "Compilador $($runtime.FullName)"
if($Accion -eq 'Entorno'){return}
$salida=Join-Path $app $Carpeta
if($Cine -and $Accion -notin @('Juego','Paquete')){throw 'La captura para montaje solo se aplica al juego o a su paquete de desarrollo.'}
$perfil=if($Cine){'Development'}else{'Shipping'}
if($Carpeta -in @('Binaries','Build','Config','Content','Documentacion','Guiones','Intermediate','Saved','Source','DerivedDataCache')){throw 'Usá una carpeta de salida independiente.'}
$registradas=@('DOTNET_ROOT','DOTNET_MULTILEVEL_LOOKUP','DOTNET_CLI_TELEMETRY_OPTOUT','uebp_LOCAL_ROOT','BODY_GUION')
$previas=@{}
foreach($clave in $registradas){$previas[$clave]=[Environment]::GetEnvironmentVariable($clave,'Process')}
Push-Location -LiteralPath $Motor
try {
 $env:DOTNET_ROOT=$runtime.DirectoryName
 $env:DOTNET_MULTILEVEL_LOOKUP='0'
 $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
 $env:uebp_LOCAL_ROOT=$Motor
 $env:BODY_GUION=$null
 if($Accion -in 'Prueba','Panel','PruebaWindows','PanelWindows','Ubicar','UbicarWindows','UbicarTodo','UbicarTodoWindows','Planos','PlanosWindows','PlanosTodo','PlanosTodoWindows'){
    $build=if($Accion.EndsWith('Windows')){$Carpeta}else{'editor'}
    $panel=$Accion.StartsWith('Panel')
    & "$app/Documentacion/Cine/nativa.ps1" -Build $build -X $X -Y $Y -Panel:$panel -Ubicar:($Accion.StartsWith("Ubicar")) -TresPlanos:($Accion.StartsWith("Planos")) -Todas:($Accion.StartsWith("UbicarTodo") -or $Accion.StartsWith("PlanosTodo"))
    return
 }
 foreach($target in @('AnatomyAstraEditor','AnatomyAstra')){
    if(($Accion -eq 'Editor' -and $target -eq 'AnatomyAstra') -or ($Accion -eq 'Juego' -and $target -eq 'AnatomyAstraEditor')){continue}
    $cfg=if($target.EndsWith('Editor')){'Development'}else{$perfil}
    & $runtime.FullName $ubt $target Win64 $cfg "-Project=$proyecto" "-MaxParallelActions=$Nucleos" -WaitMutex -NoHotReload -Compiler=VisualStudio2022
    if($LASTEXITCODE -ne 0){throw "Error al compilar $target con código $LASTEXITCODE"}
 }
 if($Accion -eq 'Paquete'){
    if(Test-Path -LiteralPath $salida){throw 'Elegí una salida nueva con -Carpeta para conservar la revisión anterior.'}
    & $runtime.FullName $uat BuildCookRun "-project=$proyecto" -noP4 -utf8output -platform=Win64 "-clientconfig=$perfil" -skipbuild -nocompile -nocompileuat -nocompileeditor -cook '-map=/Game/Visor/Nivel' -stage -pak -iostore -nodebuginfo -NoZenAutoLaunch -unattended -archive "-archivedirectory=$salida" '-AdditionalCookerOptions=-ddc=BodyGraph -DisablePlugins=UdpMessaging,TcpMessaging -nosound -traceautostart=0'
    if($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath "$salida/Windows/AnatomyAstra.exe")){throw 'No se pudo crear el paquete.'}
    Copiar-CoordinacionAstra $app "$salida/Windows/AnatomyAstra"
    Write-Output "$salida/Windows/AnatomyAstra.exe"
 }
}finally{
 Pop-Location
 foreach($clave in $registradas){[Environment]::SetEnvironmentVariable($clave,$previas[$clave],'Process')}
}
