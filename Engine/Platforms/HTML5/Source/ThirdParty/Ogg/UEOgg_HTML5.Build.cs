// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class UEOgg_HTML5 : UEOgg
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string OggLibPath { get { return Path.Combine(Path.GetDirectoryName(base.OggLibPath), Target.HTML5Platform.h5LibPath); } } // strip off /lib and add h5LibPath

	public UEOgg_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicAdditionalLibraries.Add(Path.Combine(OggLibPath, "libogg" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
	}
}
