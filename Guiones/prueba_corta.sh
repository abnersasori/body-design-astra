#!/bin/bash
# prueba.sh: abre el visor oculto (sin ventana ni sonido), hace el recorrido de recorrido.jsonl y guarda las fotos
D='@BODY_DESIGN_ASTRA_ROOT@'; rm -f "$D"/Saved/Screenshots/WindowsEditor/*.png
MSYS2_ARG_CONV_EXCL="*" timeout ${T:-110} "~/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$D/AnatomyAstra.uproject" /Game/Visor/Nivel -game -PruebaBodyR -RenderOffscreen -ResX=1600 -ResY=900 -ForceRes -unattended -nosplash -nosound -nopause -DisablePlugins=UdpMessaging,TcpMessaging,TraceUtilities,EditorTraceUtilities -traceautostart=0 -ddc=BodyGraph "-LocalDataCachePath=$D/DerivedDataCache" "-abslog=$D/Saved/Logs/prueba.log" "$@" >/dev/null 2>&1
grep -aE "BODY|Fatal|LogScript: (Warning|Error)|LogMaterial.*(Error|Fail)|Runaway" "$D/Saved/Logs/prueba.log" | cut -c1-330 | sort -u -k2 | head -${L:-40}; find "$D/Saved/Screenshots" -name "*.png"
