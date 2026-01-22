// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class UElibPNG_HTML5 : UElibPNG
{
	protected override string LibPNGVersion { get { return "libPNG-1.5.27"; } }
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string LibPNGPath { get { return Path.Combine(Path.GetDirectoryName(base.LibPNGPath), Target.HTML5Platform.h5LibPath); } } // strip off /lib and add h5LibPath

	public UElibPNG_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicAdditionalLibraries.Add(Path.Combine(LibPNGPath, "libpng" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
	}
}
