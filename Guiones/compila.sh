#!/bin/bash
# Compila el módulo C++ sin ventanas. Uso: compila.sh [AnatomyAstraEditor Development | AnatomyAstra Shipping]
export MSYS2_ARG_CONV_EXCL="*"
EN="~/Epic Games/UE_5.9/Engine"; DN=$(ls -d "$EN"/Binaries/ThirdParty/DotNet/*/win-x64/dotnet.exe | tail -1)
"$DN" "@UE_5_9_ROOT@/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" ${1:-AnatomyAstraEditor} Win64 ${2:-Development} "-Project=@BODY_DESIGN_ASTRA_ROOT@/AnatomyAstra.uproject" -MaxParallelActions=${ASTRA_CORES:-2} -WaitMutex -NoHotReload -Compiler=VisualStudio2022 > compila.log 2>&1
echo "salida $?"; grep -E "error|Error|warning C|Result|Total exec|toolchain" compila.log | head -40
