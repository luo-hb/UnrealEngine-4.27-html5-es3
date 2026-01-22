// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;
using System.Collections.Generic;

public class APEX_HTML5 : APEX
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string ApexLibDir_Default { get { return Path.Combine(LibRootDirectory, "PhysX3", ApexVersion, Target.HTML5Platform.h5LibPath); } }

    protected override bool bIsApexStaticallyLinked_Default { get { return true; } }
    protected override string LibrarySuffix { get { return Target.HTML5OptimizationSuffix; } }
	protected override string LibraryFormatString_Default { get { return Target.HTML5Platform.enableSIMD ? "{0}" + Target.HTML5Platform.libExt : null; } } // this will control if this gets compiled in...
    protected override List<string> ApexLibraries_Default
    {
    	get
    	{
			List<string> ApexLibraries = new List<string>();
			if ( Target.HTML5Platform.enableSIMD )
			{
				ApexLibraries.AddRange(
					new string[]
					{
// already included		"ApexCommon{0}",
// already included		"ApexFramework{0}",
// already included		"ApexShared{0}",
// already included		"APEX_Clothing{0}", // APEX CLOTH REQUIRES SIMD instructions
						"APEX_Legacy{0}",
						"NvParameterized{0}",
						"RenderDebug{0}",
					}
				);
			}
    		return ApexLibraries;
    	}
    }

	public APEX_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
//		throw new BuildException("Apex isn't fully supported (yet)");
	}
}
