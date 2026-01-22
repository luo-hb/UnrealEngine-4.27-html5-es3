// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using Tools.DotNETCommon;

public class Vorbis_HTML5 : Vorbis
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string VorbisLibPath { get { return Path.Combine(Path.GetDirectoryName(base.VorbisLibPath), Target.HTML5Platform.h5LibPath); } } // strip off /lib and add h5LibPath

	public Vorbis_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		PublicAdditionalLibraries.Add(Path.Combine(VorbisLibPath, "libvorbis" + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
	}
}
