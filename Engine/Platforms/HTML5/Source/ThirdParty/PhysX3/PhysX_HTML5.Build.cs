// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System;
using System.IO;


public class PhysX_HTML5 : PhysX
{
	protected override string LibRootDirectory { get { return Target.HTML5Platform.PlatformThirdPartySourceDirectory; } }
	protected override string PhysXLibDir { get { return Path.Combine(LibRootDirectory, "PhysX3", PhysXVersion, Target.HTML5Platform.h5LibPath); } }

	public PhysX_HTML5(ReadOnlyTargetRules Target) : base(Target)
	{
		string[] PhysXLibs = new string[]
		{
			"LowLevel",
			"LowLevelAABB",
			"LowLevelCloth",
			"LowLevelDynamics",
			"LowLevelParticles",
			"PhysX3",
			"PhysX3CharacterKinematic",
			"PhysX3Common",
			//"PhysX3Cooking", // separate PhysXCookingLib.Build.cs file...
			"PhysX3Extensions",
			//"PhysX3Vehicle", // plugin: see Plugins/Runtime/PhysXVehicles/Source/ThirdParty/PhysX/PhysXVehicleLib_HTML5.Build.cs
			"SceneQuery",
			"SimulationController",
			"PxFoundation",
			"PxPvdSDK",
			"PxTask",
			"PsFastXml"
		};

		foreach (var lib in PhysXLibs)
		{
			PublicAdditionalLibraries.Add(Path.Combine(PhysXLibDir, lib + Target.HTML5OptimizationSuffix + Target.HTML5Platform.libExt));
		}
	}
}
