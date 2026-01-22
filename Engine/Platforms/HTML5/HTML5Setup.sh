#!/usr/bin/env bash
# Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

set -e  # exit immediately on error
#set -x  # print commands


# --------------------------------------------------------------------------------
# last successful tested versions
EMVER="4.0.22"
MINGVER="mingw-7.1.0-64bit"


# --------------------------------------------------------------------------------
# prechecks (replicated from Build_All_HTML5_libs.sh...)

SYSTEM=$(uname)

# ........................................
# cmake version checks
version_gt() { test "$(printf '%s\n' "$@" | sort -V | head -n 1)" != "$1"; }

# ICU
cmake_ver=$(cmake --version | egrep -o '[0-9]+(\.[0-9]+)+')
if version_gt 3.12 $cmake_ver; then
     echo "*** ERROR: CMake must be greater than 3.12 - check: cmake --version"
     exit -1
fi

# ........................................
# python

python_ver=$(python --version | egrep -o '[0-9]+(\.[0-9]+)+')
if version_gt 3 $python_ver; then
     echo "*** ERROR: python 3+ is not found - check: python --version"
     exit -1
fi

# ........................................
# perl

perl_ver=$(perl --version | egrep -o '[0-9]+(\.[0-9]+)+')
if version_gt 5 $perl_ver; then
     echo "*** ERROR: perl 5+ is not found - check: perl --version"
     exit -1
fi


# --------------------------------------------------------------------------------
# temporarily point HOME path to an intermediate path

SCRIPTDIR="${0%/*}"
H5PLATFORM=$(cd "$SCRIPTDIR"; pwd)
H5PATCHES="$H5PLATFORM/Build/PatchFiles/emsdk-$EMVER"
ENGINE=$(cd "$H5PLATFORM/../.."; pwd)

# using Intermediate path that is also used during UE4 HTML5 packaging
export HOME="$H5PLATFORM/Intermediate"
export USE_INTERMEDIATE_PATH=1

if [ ! -d "$HOME" ]; then
	mkdir -p "$HOME"
fi
LOG_FILE="$HOME/zzz_warnings.txt"
echo "" > "$LOG_FILE"


# --------------------------------------------------------------------------------
# PATCH Unreal Engine Files

patch_CSPROJ_HTML5()
{
	# for any .NET projects still using .NET framework v4.5 we bump them to v4.6.2

	csproj_files=`find $ENGINE/Source -name '*.csproj' -exec grep -Hl '<TargetFrameworkVersion>v4.5</TargetFrameworkVersion>' {} \;`
	
	for csproj_file in $csproj_files
	do
		#echo "$csproj_file"
		if [ ! -e "$csproj_file.save" ]; then
			cp "$csproj_file" "$csproj_file.save"
		fi
		cat "$csproj_file.save" | perl -p -e s'!<TargetFrameworkVersion>v4.5</TargetFrameworkVersion>!<TargetFrameworkVersion>v4.6.2</TargetFrameworkVersion>!' > "$csproj_file"
	done
}
patch_CSPROJ_HTML5

patch_UBT_HTML5()
{
	# inject HTML5 platform back into UnrealBuildTool.csproj
	# https://github.com/UnrealEngineHTML5/Documentation/blob/master/Platforms/HTML5/HowTo/README.1.emscripten.UE4.HTML5.md#unrealbuildtool-html5-injection

	# backup original jic...
	csproj="$ENGINE/Source/Programs/UnrealBuildTool/UnrealBuildTool.csproj"
	if [ ! -e "$csproj.save" ]; then
		mv "$csproj" "$csproj.save"
	fi
HTML5PLATFORM=$(cat <<__UBT_HTMLFIVE
	<When Condition="Exists('Platform\\\\HTML5\\\\UEBuildHTML5.cs')">
      <ItemGroup>
        <Compile Include="Platform\\\\HTML5\\\\HTML5ProjectGenerator.cs" />
        <Compile Include="Platform\\\\HTML5\\\\HTML5ToolChain.cs" />
        <Compile Include="Platform\\\\HTML5\\\\UEBuildHTML5.cs" />
        <Compile Include="Platform\\\\HTML5\\\\HTML5SDKInfo.cs" />
      </ItemGroup>
    </When>
  </Choose>
  <Choose>
__UBT_HTMLFIVE
)
	cat "$csproj.save" | perl -p -e s"!(.*Exists.*UEBuildLinux.*)!$HTML5PLATFORM\n\1!" > "$csproj"
}
patch_UBT_HTML5

patch_AutoTool_HTML5()
{
	# inject HTML5LaunchHelper in to visual studio programs list

	# backup original jic...
	csproj="$ENGINE/Source/Programs/AutomationTool/Scripts/BuildCommonTools.Automation.cs"
	if [ ! -e "$csproj.save" ]; then
		mv "$csproj" "$csproj.save"
	fi
HTML5PLATFORM=$(cat <<__AT_HTMLFIVE
		// HTML5 binaries
// NOTE: even removing this check -- HTML5LaunchHelper is still not getting
//       automatically getting included in the UE4.sln after running:
//       GenerateProjectFiles.bat
// HELP WANTED: would be greatly appreciated ^_^
// P.S. -- HTML5LaunchHelper isn't really needed (unless you reeeeeally want to Launch from Editor)
//      -- you can use the "simple python http server" instead of HTML5LaunchHelper:
//         https://github.com/UnrealEngineHTML5/Documentation/blob/master/Platforms/HTML5/HowTo/README.1.emscripten.UE4.HTML5.md#on-windows-mac-or-linux-via-command-line
//		if (Platforms.Contains(UnrealBuildTool.UnrealTargetPlatform.HTML5))
		{
			Agenda.DotNetProjects.Add(@"Engine/Platforms/HTML5/Source/Programs/HTML5/HTML5LaunchHelper/HTML5LaunchHelper.csproj");
			ExtraBuildProducts.Add(CommandUtils.CombinePaths(CommandUtils.CmdEnv.LocalRoot, @"Engine/Binaries/DotNET/HTML5LaunchHelper.exe"));
		}

__AT_HTMLFIVE
)
	cat "$csproj.save" | perl -p -e s"!(.*return Agenda.*)!$HTML5PLATFORM\n\1!" > "$csproj"
}
patch_AutoTool_HTML5

patch_UE4_code()
{
	# ----------------------------------------
	# sigh...
	if [[ $SYSTEM == 'Darwin' ]]; then
		chmod +x "$ENGINE/Binaries/ThirdParty/Python/Mac/bin/python*"
	fi

	cd "$ENGINE"/../

	# DEVELOPER NOTE: generate a new list of files if needed using:
	# git diff --name-only -- . ':^Engine/Build/Commit.gitdeps.xml' ':^Engine/Platforms' ':^Engine/Binaries' ':^Engine/Source/ThirdParty' ':^Engine/Extras/Containers/Dockerfiles' ':^Engine/Source/Programs/UnrealBuildTool/UnrealBuildTool.csproj' ':^Engine/Source/Programs/AutomationTool/Scripts/BuildCommonTools.Automation.cs' ':^Engine/Source/Programs/MemoryProfiler2/Properties/Resources.Designer.cs' ':^Engine/Source/Programs/MemoryProfiler2/Properties/Settings.Designer.cs' ':^Engine/Source/Programs/nDisplayLauncher/Properties/Resources.Designer.cs' ':^Engine/Source/Programs/nDisplayLauncher/Properties/Settings.Designer.cs' ':^Engine/**/App.config' ':^Engine/**/app.config' ':^/Engine/**/*.csproj' ':^Engine/**/docker-compose.yml' ':^Engine/**/Dockerfile' ':^Engine/**/.dockerignore' ':^Engine/Extras/RoboMerge' ':^Engine/**/*.tsx' ':^Engine/**/.eslintrc.yml' ':^Engine/**/.travis.yml' ':^Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocketNetworkingSettings.cpp' ':^Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Public/WebSocketNetworkingSettings.h' | xargs -I '{}' echo '"{}" \'
	
	#git restore -- \
	
	for engine_file in \
		"Engine/Build/InstalledEngineBuild.xml" \
		"Engine/Build/InstalledEngineFilters.xml" \
		"Engine/Config/BaseDeviceProfiles.ini" \
		"Engine/Config/BaseEditorPerProjectUserSettings.ini" \
		"Engine/Config/BaseEngine.ini" \
		"Engine/Config/BaseGame.ini" \
		"Engine/Config/BaseScalability.ini" \
		"Engine/Plugins/Animation/RigLogic/Source/RigLogicLib/Public/terse/types/DynArray.h" \
		"Engine/Plugins/Compression/OodleData/OodleData.uplugin" \
		"Engine/Plugins/Compression/OodleData/Source/OodleDataCompressionFormat.Build.cs" \
		"Engine/Plugins/Compression/OodleNetwork/OodleNetwork.uplugin" \
		"Engine/Plugins/Compression/OodleNetwork/Source/OodleNetworkHandlerComponent.Build.cs" \
		"Engine/Plugins/Developer/TextureFormatOodle/Source/TextureFormatOodle.Build.cs" \
		"Engine/Plugins/Developer/TextureFormatOodle/TextureFormatOodle.uplugin" \
		"Engine/Plugins/Experimental/GeometryCache/Source/GeometryCache/Private/GeometryCacheStreamingManager.cpp" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Config/BaseWebSocketNetDriver.ini" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocket.cpp" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocketNetDriver.cpp" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocketServer.cpp" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebsocketConnection.cpp" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/WebSocketNetworking.Build.cs" \
		"Engine/Plugins/FX/Niagara/Source/Niagara/Public/NiagaraCommon.h" \
		"Engine/Plugins/Media/ImgMedia/Source/ExrReaderGpu/Public/ExrSwizzlingShader.h" \
		"Engine/Plugins/Media/ImgMedia/Source/ImgMedia/Private/Assets/ImgMediaMipMapInfo.cpp" \
		"Engine/Plugins/Online/OnlineSubsystemNull/Source/Private/OnlineStoreV2InterfaceNull.cpp" \
		"Engine/Shaders/Private/EyeAdaptationCommon.ush" \
		"Engine/Shaders/Private/LandscapeVertexFactory.ush" \
		"Engine/Shaders/Private/MobileBasePassPixelShader.usf" \
		"Engine/Shaders/Private/ParticleSpriteVertexFactory.ush" \
		"Engine/Shaders/Private/PostProcessTonemap.usf" \
		"Engine/Shaders/Private/SceneTexturesCommon.ush" \
		"Engine/Shaders/Private/TranslucentLightingShaders.usf" \
		"Engine/Source/Developer/ShaderFormatOpenGL/Private/GlslBackend.cpp" \
		"Engine/Source/Developer/ShaderFormatOpenGL/Private/OpenGLShaderCompiler.cpp" \
		"Engine/Source/Developer/ShaderFormatOpenGL/Private/ShaderFormatOpenGL.cpp" \
		"Engine/Source/Developer/ShaderFormatOpenGL/Public/ShaderFormatOpenGL.h" \
		"Engine/Source/Developer/SharedSettingsWidgets/Private/ShaderFormatsPropertyDetails.cpp" \
		"Engine/Source/Editor/MaterialEditor/Private/MaterialStats.cpp" \
		"Engine/Source/Editor/MaterialEditor/Private/MaterialStatsCommon.cpp" \
		"Engine/Source/Editor/MaterialEditor/Public/MaterialStatsCommon.h" \
		"Engine/Source/Editor/StatsViewer/Private/StatsPages/ShaderCookerStatsPage.cpp" \
		"Engine/Source/Programs/AutomationTool/AutomationUtils/DeploymentContext.cs" \
		"Engine/Source/Programs/UnrealBuildTool/Configuration/UEBuildModuleCPP.cs" \
		"Engine/Source/Runtime/AssetRegistry/Private/AssetRegistry.cpp" \
		"Engine/Source/Runtime/CUDA/Source/Private/CudaModule.cpp" \
		"Engine/Source/Runtime/Core/Public/GenericPlatform/GenericPlatformMemory.h" \
		"Engine/Source/Runtime/Core/Public/GenericPlatform/GenericPlatformProcess.h" \
		"Engine/Source/Runtime/Core/Public/GenericPlatform/StandardPlatformString.h" \
		"Engine/Source/Runtime/Core/Public/HAL/IConsoleManager.h" \
		"Engine/Source/Runtime/Core/Public/Internationalization/Text.h" \
		"Engine/Source/Runtime/Core/Public/Misc/ByteSwap.h" \
		"Engine/Source/Runtime/Core/Public/Misc/CoreDelegates.h" \
		"Engine/Source/Runtime/Core/Public/Serialization/MemoryImage.h" \
		"Engine/Source/Runtime/Core/Public/UObject/NameBatchSerialization.h" \
		"Engine/Source/Runtime/Core/Public/Windows/WindowsPlatformCompilerSetup.h" \
		"Engine/Source/Runtime/CoreUObject/Private/UObject/Class.cpp" \
		"Engine/Source/Runtime/Engine/Private/AudioThread.cpp" \
		"Engine/Source/Runtime/Engine/Private/GPUSkinVertexFactory.cpp" \
		"Engine/Source/Runtime/Engine/Private/Particles/ParticleSortingGPU.cpp" \
		"Engine/Source/Runtime/Engine/Private/Texture.cpp" \
		"Engine/Source/Runtime/Engine/Public/FXSystem.h" \
		"Engine/Source/Runtime/Engine/Public/MaterialShared.h" \
		"Engine/Source/Runtime/Engine/Public/ParticleHelper.h" \
		"Engine/Source/Runtime/ImageWrapper/Private/Formats/PngImageWrapper.cpp" \
		"Engine/Source/Runtime/Landscape/Private/LandscapeEdit.cpp" \
		"Engine/Source/Runtime/Landscape/Private/LandscapeRenderMobile.cpp" \
		"Engine/Source/Runtime/Navmesh/Private/Detour/DetourNavMesh.cpp" \
		"Engine/Source/Runtime/Online/Stomp/Private/StompClient.cpp" \
		"Engine/Source/Runtime/Online/Stomp/Private/StompClient.h" \
		"Engine/Source/Runtime/Online/WebSockets/Private/Lws/LwsWebSocket.cpp" \
		"Engine/Source/Runtime/Online/WebSockets/Private/Lws/LwsWebSocket.h" \
		"Engine/Source/Runtime/Online/WebSockets/Public/IWebSocket.h" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLCommands.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLDevice.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLDrvPrivate.h" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLES.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLQuery.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLShaders.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLTexture.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLUAV.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLVertexBuffer.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Private/OpenGLViewport.cpp" \
		"Engine/Source/Runtime/OpenGLDrv/Public/OpenGL.h" \
		"Engine/Source/Runtime/OpenGLDrv/Public/OpenGLDrv.h" \
		"Engine/Source/Runtime/OpenGLDrv/Public/OpenGLES.h" \
		"Engine/Source/Runtime/OpenGLDrv/Public/OpenGLResources.h" \
		"Engine/Source/Runtime/OpenGLDrv/Public/OpenGLShaders.h" \
		"Engine/Source/Runtime/OpenGLDrv/Public/OpenGLState.h" \
		"Engine/Source/Runtime/PakFile/Private/IPlatformFilePak.cpp" \
		"Engine/Source/Runtime/RHI/Private/RHI.cpp" \
		"Engine/Source/Runtime/RHI/Public/RHIDefinitions.h" \
		"Engine/Source/Runtime/RHI/Public/RHIShaderFormatDefinitions.inl" \
		"Engine/Source/Runtime/RHI/Public/RHIShaderPlatformDefinitions.inl" \
		"Engine/Source/Runtime/RHI/Public/RHIUtilities.h" \
		"Engine/Source/Runtime/RenderCore/Public/ClearReplacementShaders.h" \
		"Engine/Source/Runtime/RenderCore/Public/RenderResource.h" \
		"Engine/Source/Runtime/Renderer/Private/MobileShadingRenderer.cpp" \
		"Engine/Source/Runtime/Renderer/Private/MobileTranslucentRendering.cpp" \
		"Engine/Source/Runtime/Renderer/Private/PostProcess/PostProcessMobile.cpp" \
		"Engine/Source/Runtime/Renderer/Private/PostProcess/PostProcessTonemap.cpp" \
		"Engine/Source/Runtime/Renderer/Private/PostProcess/SceneRenderTargets.cpp" \
		"Engine/Source/Runtime/Renderer/Private/PostProcess/SceneRenderTargets.h" \
		"Engine/Source/Runtime/Renderer/Private/RayTracing/RayTracingAmbientOcclusion.cpp" \
		"Engine/Source/Runtime/Renderer/Private/SceneRendering.cpp" \
		"Engine/Source/Runtime/Renderer/Private/SceneRendering.h" \
		"Engine/Source/Runtime/Renderer/Private/SceneTextureReductions.cpp" \
		"Engine/Source/Runtime/Renderer/Private/SystemTextures.cpp" \
		"Engine/Source/Runtime/Renderer/Private/VT/RuntimeVirtualTextureRender.cpp" \
		"Engine/Source/Runtime/Renderer/Private/VT/VirtualTextureSpace.cpp" \
		"Engine/Source/Runtime/Renderer/Public/SceneRenderTargetParameters.h" \
		"Engine/Source/Runtime/Slate/Public/Framework/Application/SWindowTitleBar.h" \
		"Engine/Source/Runtime/Slate/Public/Framework/Application/SlateApplication.h" \
		"Engine/Source/Runtime/TraceLog/Public/Trace/Detail/Atomic.h" \
		"Engine/Source/Runtime/UMG/Private/Blueprint/AsyncTaskDownloadImage.cpp"
	do
		# echo "$engine_file"
		if [ ! -e "$engine_file.save" ]; then
			cp "$engine_file" "$engine_file.save"
		fi
		cp "$engine_file.save" "$engine_file"
	done

	rm -f \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocketNetworkingSettings.cpp" \
		"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Public/WebSocketNetworkingSettings.h"

	#git add --intent-to-add\
	#	"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocketNetworkingSettings.cpp" \
	#	"Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Public/WebSocketNetworkingSettings.h"

	# DEVELOPER NOTE: you can generate a new diff using:
	# git diff -- . ':^Engine/Build/Commit.gitdeps.xml' ':^Engine/Platforms' ':^Engine/Binaries' ':^Engine/Source/ThirdParty' ':^Engine/Extras/Containers/Dockerfiles' ':^Engine/Source/Programs/UnrealBuildTool/UnrealBuildTool.csproj' ':^Engine/Source/Programs/AutomationTool/Scripts/BuildCommonTools.Automation.cs' ':^Engine/Source/Programs/MemoryProfiler2/Properties/Resources.Designer.cs' ':^Engine/Source/Programs/MemoryProfiler2/Properties/Settings.Designer.cs' ':^Engine/Source/Programs/nDisplayLauncher/Properties/Resources.Designer.cs' ':^Engine/Source/Programs/nDisplayLauncher/Properties/Settings.Designer.cs' ':^Engine/**/App.config' ':^Engine/**/app.config' ':^/Engine/**/*.csproj' ':^Engine/**/docker-compose.yml' ':^Engine/**/Dockerfile' ':^Engine/**/.dockerignore' ':^Engine/Extras/RoboMerge' ':^Engine/**/*.tsx' ':^Engine/**/.eslintrc.yml' ':^Engine/**/.travis.yml' ':^Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Private/WebSocketNetworkingSettings.cpp' ':^Engine/Plugins/Experimental/WebSocketNetworking/Source/WebSocketNetworking/Public/WebSocketNetworkingSettings.h' > Engine/Platforms/HTML5/Build/PatchFiles/4.27.2.engine.patch
	
	git apply Engine/Platforms/HTML5/Build/PatchFiles/4.27.2.engine.patch
	
	cd -
}
patch_UE4_code

patch_emscripten()
{
	empath="upstream/emscripten"
	if [ ! -d $empath ]; then
		echo "ERROR: emsdk-$EMVER is missing"
		exit -1
	fi

	# try to apply EPIC EDIT patches:
	# - https://github.com/UnrealEngineHTML5/Documentation/blob/master/Platforms/HTML5/HowTo/README.1.emscripten.UE4.HTML5.md#patching-emscripten
	if [ ! -d "$H5PATCHES" ]; then
		cat << EPIC_EDIT_PATCHES >> "$LOG_FILE"


WARNING: no 'EPIC EDIT' patches folder found.
         this means that VANILLA emscripten toolchain ($EMVER) was used.

NOTE: this script can just be re-run if patchfile folder was created.

for more information, please see:
	https://github.com/UnrealEngineHTML5/Documentation/blob/master/Platforms/HTML5/HowTo/README.1.emscripten.UE4.HTML5.md#patching-emscripten


EPIC_EDIT_PATCHES
	else
		if [ -d "$H5PATCHES/emscripten" ]; then
			cp -r "$H5PATCHES"/emscripten/* $empath/.
		fi
	fi

	# note: the above fully restores emcmake as it was removed as of 4.0.13
	# https://github.com/emscripten-core/emscripten/commit/dfd6162eeabe67a79a9a3567cc4b0355f20b2002
	# https://github.com/emscripten-core/emscripten/pull/23761
	# TODO: better/proper way?


	# ----------------------------------------
	# SIMD is WIP...
#	upstream/emscripten/system/include/wasm_simd128.h:// EPIC EDIT -- xmmintrin.h -- START
#	upstream/emscripten/system/include/wasm_simd128.h:// EPIC EDIT -- xmmintrin.h -- END
#	upstream/emscripten/system/include/wasm_simd128.h:// EPIC EDIT -- emmintrin.h -- START
#	upstream/emscripten/system/include/wasm_simd128.h:// EPIC EDIT -- emmintrin.h -- END

}


# --------------------------------------------------------------------------------
if [ ! -d "Build/emsdk" ]; then
	mkdir -p Build/emsdk
fi

fetch_emscripten()
{
	cd "$H5PLATFORM/Build/emsdk"

	DO_INSTALL=1
	if [[ -d "emsdk-$EMVER" && -e "emsdk-$EMVER/emsdk" ]]; then
		# downloaded already
		DO_INSTALL=0
	fi
	if [ "$DO_INSTALL" == "1" ]; then
		git clone https://github.com/emscripten-core/emsdk emsdk-$EMVER
	fi
	cd emsdk-$EMVER

	# ----------------------------------------
	if [ "$DO_INSTALL" == "1" ]; then
		./emsdk install $EMVER
	fi
	./emsdk activate $EMVER
	# ----------------------------------------
	if [[ $SYSTEM == *'_NT-'* ]]; then
		if [ "$DO_INSTALL" == "1" ]; then
			./emsdk install $MINGVER
		fi
		./emsdk activate $MINGVER
	fi

	# need a tmp directory
	mkdir -p tmp

	patch_emscripten
}

build_thirdparty_libs()
{
	cd "$H5PLATFORM/Build/BatchFiles"
	. ../emsdk/emsdk-$EMVER/emsdk_env.sh
	./Build_All_HTML5_libs.sh 2>&1 | tee zzz_thirdparty_libs.log
}

fetch_emscripten
build_thirdparty_libs



# LEGACY NOTES...
# note: while trying 1.39.18 -- fastcomp has been deprecated...
# \\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\
# XXX  on ue4 with emscripten 1.39.0
#      - can only link against "$EMVER-fastcomp" libs on UE4 projects successfully
#
# XXX  ue4 currently crashes at runtime in the browser:
#      - when building everything with upstream [-s WASM_OBJECT_FILES=1]
#      - when building everything with upstream [-s WASM_OBJECT_FILES=0]
#      - when building everything with upstream/fastcomp [-s WASM_OBJECT_FILES=0]
# BUT! building 3rd party libs with "fastcomp toolchain" [(i.e.) -s WASM_OBJECT_FILES=0]
#      - then, can use upstream/fastcomp to finish building UE4 without crashing in the browser
#
# fetch upstream but do not build 3rd party libs with upstream toolchain (unless you're an emscripten developer =)
# we will however use it for building ue4 projects with it
# ////////////////////////////////////////


# ================================================================================
# show any warnings from this script

cat "$LOG_FILE"
