param(
 [ValidatePattern('^[A-Za-z][a-zA-Z_0-9-]{0,44}$')][string]$Build='editor',
 [ValidateRange(0,18)][int]$Desde=0,
 [ValidateRange(0,18)][int]$Hasta=18,
 [ValidateRange(0,16000)][int]$Inicio=0,
 [switch]$SoloControl
)
$ErrorActionPreference='Stop'
$env:PYTHONUTF8=1
$env:PYTHONDONTWRITEBYTECODE=1
$laboratorio=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$revision=if($env:ASTRA_TOMA){$env:ASTRA_TOMA}else{'primera'}
if($revision -notmatch '^[a-zA-Z0-9_-]{1,56}$'){throw 'Revisá el nombre de rodaje.'}
$w=Join-Path $laboratorio ('Saved/Corazon/'+$revision)
$herramienta=Join-Path $PSScriptRoot 'proyectar.py'
if($Desde -gt $Hasta){throw 'El primer lote debe preceder al último.'}
if(!$Inicio){$Inicio=if($Build -eq 'editor'){3310}else{1920}}
function Consultar-ProyeccionAstra([string]$Accion,[int]$Num=-1){
  $valores=@('-X','utf8','-B',$herramienta,$Accion)
  if($Num -ge 0){$valores+="$Num"}
  & python @valores
  if($LASTEXITCODE){throw "No pasó $Accion en el lote $Num."}
}
function Esperar-RecursosAstra([string]$Prueba) {
  $confirmaciones=0
  $limite=(Get-Date).AddHours(3)
  do {
    $otras=Get-Process -Name UnrealEditor-Cmd,UnrealBuildTool,AnatomyAstra,AnatomyAstra-Win64-Development -ErrorAction SilentlyContinue
    $libre=[int]((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory/1024)
    if(!$otras -and $libre -gt $Inicio -and !(Test-Path -LiteralPath (Join-Path $w "reservar-$Prueba.txt"))){$confirmaciones++}else{$confirmaciones=0}
    if($confirmaciones -ge 2){return $libre}
    if((Get-Date) -gt $limite){throw "No quedó memoria para $Prueba. Se conservan los capítulos comprobados."}
    Start-Sleep -Seconds 6
  }while($true)
}
Consultar-ProyeccionAstra validar
Consultar-ProyeccionAstra resumen
if($SoloControl){return}
$ejecutable=if($Build -eq 'editor'){Join-Path $laboratorio 'Binaries/Win64/UnrealEditor-BodyDesign.dll'}else{Join-Path $laboratorio "$Build/Windows/AnatomyAstra/Binaries/Win64/AnatomyAstra.exe"}
if(!(Test-Path -LiteralPath $ejecutable -PathType Leaf)){throw "No existe $ejecutable"}
$identidad=(Get-FileHash -LiteralPath $ejecutable -Algorithm SHA256).Hash
Write-Output "Origen de imagen $Build $identidad"
$ocupado=[System.IO.File]::Open((Join-Path $w 'PeliculaCorazon/en-captura.lock'),[System.IO.FileMode]::OpenOrCreate,[System.IO.FileAccess]::ReadWrite,[System.IO.FileShare]::None)
try{
 for($i=$Desde;$i -le $Hasta;$i++){
   $nombre=([string](Consultar-ProyeccionAstra plan $i)).Trim()
   if($nombre -eq 'LISTO'){Write-Output "Verificado lote $i";continue}
   if($nombre -ne ('peliculaAstra{0:D2}' -f $i)){throw "Lista inesperada $nombre"}
   $libre=Esperar-RecursosAstra $nombre
   if((Get-FileHash -LiteralPath $ejecutable -Algorithm SHA256).Hash -ne $identidad){throw 'La edición del motor cambió.'}
   $fecha=[datetime]::UtcNow.ToString('yyyyMMdd-HHmmss')
   Write-Output "$fecha • $nombre • $libre MiB"
   $pruebas=Join-Path $w $nombre
   $origen=Join-Path $pruebas "tomas-$fecha.json"
   Copy-Item -LiteralPath (Join-Path $w "$nombre.json") -Destination $origen
   $inventario=[ordered]@{fecha=$fecha;motor=$Build;sha256=$identidad;lista=(Get-FileHash -LiteralPath $origen).Hash}
   $inventario|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $pruebas "motor-$fecha.json") -Encoding utf8
   & (Join-Path $PSScriptRoot 'grabar.ps1') -Nombre $nombre -X 1920 -Y 1080 -Escala 100 -Build $Build
   Copy-Item -LiteralPath (Join-Path $w "$nombre.log") -Destination (Join-Path $pruebas "motor-$fecha.log")
   Consultar-ProyeccionAstra probar $i
   Consultar-ProyeccionAstra resumen
 }
}finally{$ocupado.Dispose()}
Write-Output 'Rodaje comprobado.'
