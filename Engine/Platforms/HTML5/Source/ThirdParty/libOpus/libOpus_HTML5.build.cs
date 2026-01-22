// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using Tools.DotNETCommon;

public class libOpus_HTML5 : libOpus
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string OpusLibPath { get { return Path.Combine(base.OpusLibPath, Target.HTML5Platform.h5LibPath); } }

	public libOpus_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicAdditionalLibraries.Add(Path.Combine(OpusLibPath, "libopus" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
		PublicAdditionalLibraries.Add(Path.Combine(OpusLibPath, "libspeex_resampler" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.objExt));
	}
}
