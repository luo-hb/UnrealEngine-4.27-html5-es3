// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using Tools.DotNETCommon;

public class VorbisFile_HTML5 : VorbisFile
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string VorbisFileLibPath { get { return Path.Combine(Path.GetDirectoryName(base.VorbisFileLibPath), Target.HTML5Platform.h5LibPath); } } // strip off /lib and add h5LibPath

	public VorbisFile_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicAdditionalLibraries.Add(Path.Combine(VorbisFileLibPath, "libvorbisfile" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
	}
}

