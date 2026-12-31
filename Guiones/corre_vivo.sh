#!/bin/bash
# corre_vivo.sh guion.py [opciones]: ejecuta un guion dentro de Unreal, sin ventana ni sonido
D='@BODY_DESIGN_ASTRA_ROOT@'; g=$1; shift
BODY_GUION="$g" exec "~/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$D/AnatomyAstra.uproject" -RenderOffscreen -unattended -nosplash -nosound -nopause -NoLiveCoding -DisablePlugins=UdpMessaging,TcpMessaging,TraceUtilities,EditorTraceUtilities -traceautostart=0 -ddc=BodyGraph "-LocalDataCachePath=$D/DerivedDataCache" "-abslog=$D/Saved/Logs/${g%.py}.log" -stdout -FullStdOutLogOutput "$@"
