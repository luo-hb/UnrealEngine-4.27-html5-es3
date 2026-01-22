// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "IHTML5TargetPlatformModule.h"
#include "HTML5TargetPlatform.h"



#define LOCTEXT_NAMESPACE "FHTML5TargetPlatformModule"


// Holds the target platform singleton.
static ITargetPlatform* Singleton = NULL;

/**
 * Module for the HTML5 target platform.
 */
class FHTML5TargetPlatformModule
	: public IHTML5TargetPlatformModule
{
public:

	/**
	 * Destructor.
	 */
	~FHTML5TargetPlatformModule( )
	{
		Singleton = NULL;

		for (ITargetPlatform* TP : TargetPlatforms)
		{
			delete TP;
		}
		TargetPlatforms.Empty();
	}
	

public:

	// Begin ITargetPlatformModule interface

	virtual ITargetPlatform* GetTargetPlatform( ) override
	{
		if (Singleton == NULL)
		{
			// finally, make the interface object
			Singleton = new FHTML5TargetPlatform(false);
			FString OutPath;
			if (!Singleton->IsSdkInstalled(false, OutPath))
			{
				delete Singleton;
				Singleton = NULL;
			}
		}

		return Singleton;
	}

	virtual TArray<ITargetPlatform*> GetTargetPlatforms() override
	{
		if (TargetPlatforms.Num() == 0 && FHTML5TargetPlatform::IsUsable())
		{
			SinglePlatforms.Add(static_cast<FHTML5TargetPlatform*>(GetTargetPlatform())); // NOTE: this is: new FHTML5TargetPlatform(false));
			SinglePlatforms.Add(new FHTML5TargetPlatform(true));
			SinglePlatforms.Add(new FHTML5_DXTTargetPlatform(false));
			SinglePlatforms.Add(new FHTML5_DXTTargetPlatform(true));
			SinglePlatforms.Add(new FHTML5_ASTCTargetPlatform(false));
			SinglePlatforms.Add(new FHTML5_ASTCTargetPlatform(true));
			//SinglePlatforms.Add(new FHTML5_ETC2TargetPlatform(false));
			//SinglePlatforms.Add(new FHTML5_ETC2TargetPlatform(true));

			//MultiPlatforms.Add(new FHTML5_MultiTargetPlatform(false));
            //MultiPlatforms.Add(new FHTML5_MultiTargetPlatform(true));
		}

		// join the single and the multi into one
		TargetPlatforms.Append(SinglePlatforms);
		//TargetPlatforms.Append(MultiPlatforms);

		return TargetPlatforms;
	}
	
	// End ITargetPlatformModule interface

	virtual void RefreshAvailableDevices() override
	{
		if (Singleton)
		{
			((FHTML5TargetPlatform*)Singleton)->RefreshHTML5Setup();
		}
	}

public:

	// Begin IModuleInterface interface

	virtual void StartupModule() override
	{

	}

	virtual void ShutdownModule() override
	{

	}

	// End IModuleInterface interface


private:
	TArray<ITargetPlatform*> TargetPlatforms;
	TArray<FHTML5TargetPlatform*> SinglePlatforms;
	//TArray<FHTML5_MultiTargetPlatform*> MultiPlatforms;
};


#undef LOCTEXT_NAMESPACE


IMPLEMENT_MODULE( FHTML5TargetPlatformModule, HTML5TargetPlatform);
