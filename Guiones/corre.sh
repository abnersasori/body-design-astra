#!/bin/bash
# corre.sh guion.py [opciones]: ejecuta un guion dentro de Unreal, sin ventana ni sonido
D='@BODY_DESIGN_ASTRA_ROOT@'; g=$1; shift
exec "~/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$D/AnatomyAstra.uproject" "-ExecutePythonScript=$D/Guiones/$g" -RenderOffscreen -unattended -nosplash -nosound -nopause -NoLiveCoding -DisablePlugins=UdpMessaging,TcpMessaging,TraceUtilities,EditorTraceUtilities -traceautostart=0 -ddc=BodyGraph "-LocalDataCachePath=$D/DerivedDataCache" "-abslog=$D/Saved/Logs/${g%.py}.log" -stdout -FullStdOutLogOutput "$@"
