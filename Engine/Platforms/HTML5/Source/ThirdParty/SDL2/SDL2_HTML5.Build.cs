// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using Tools.DotNETCommon;

public class SDL2_HTML5 : SDL2
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string SDL2LibPath { get { return Path.Combine(Path.GetDirectoryName(base.SDL2LibPath), Target.HTML5Platform.h5LibPath); } } // strip off /lib and add h5LibPath

	public SDL2_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicAdditionalLibraries.Add(Path.Combine(SDL2LibPath, "libSDL2" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
	}
}
