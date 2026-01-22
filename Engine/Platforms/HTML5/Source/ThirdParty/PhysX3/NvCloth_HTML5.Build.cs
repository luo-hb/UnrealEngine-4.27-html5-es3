// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class NvCloth_HTML5 : NvCloth
{
	protected string PhysXVersion { get { return "PhysX_3.4"; } } // WARNING: local
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string NvClothLibDir { get { return Path.Combine(LibRootDirectory, "PhysX3", PhysXVersion, Target.HTML5Platform.h5LibPath); } }
    protected override string LibrarySuffix { get { return Target.HTML5OptimizationSuffix; } }
	protected override string LibraryFormatString_Default { get { return Target.HTML5Platform.enableSIMD ? "{0}" + Target.HTML5Platform.libExt : null; } } // this will control if this gets compiled in...

	public NvCloth_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		if ( ! Target.HTML5Platform.enableSIMD ) // CLOTH REQUIRES SIMD instructions
		{
			PublicDefinitions.Remove("WITH_NVCLOTH=1");
		}
	}
}
