// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

/*=============================================================================
	HTML5TargetPlatform.h: Declares the FHTML5TargetPlatform class.
=============================================================================*/

#pragma once

#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"
#include "../../../Runtime/Core/Public/HTML5PlatformProperties.h"
#include "Interfaces/ITargetPlatform.h"
#include "Common/TargetPlatformBase.h"
#include "HTML5TargetDevice.h"

#if WITH_ENGINE
#include "StaticMeshResources.h"
#include "Internationalization/Text.h"
#endif // WITH_ENGINE

#define LOCTEXT_NAMESPACE "FHTML5TargetPlatform" 

class UTextureLODSettings;

/**
 * Defines supported texture format names.
 */
namespace HTML5TexFormat
{
	// Compressed Texture Formats
	static FName NameDXT1(TEXT("DXT1"));
	static FName NameDXT3(TEXT("DXT3"));
	static FName NameDXT5(TEXT("DXT5"));
	static FName NameDXT5n(TEXT("DXT5n"));
	static FName NameAutoDXT(TEXT("AutoDXT"));

	static FName NameASTC_RGB(TEXT("ASTC_RGB"));
	static FName NameASTC_RGBA(TEXT("ASTC_RGBA"));
	static FName NameASTC_RGBAuto(TEXT("ASTC_RGBAuto"));
	static FName NameASTC_NormalAG(TEXT("ASTC_NormalAG"));
	static FName NameASTC_NormalRG(TEXT("ASTC_NormalRG"));

	static FName NameETC2_RGB(TEXT("ETC2_RGB"));
	static FName NameETC2_RGBA(TEXT("ETC2_RGBA"));
	static FName NameAutoETC2(TEXT("AutoETC2"));

	// Uncompressed Texture Formats
	static FName NameBGRA8(TEXT("BGRA8"));
	static FName NameG8(TEXT("G8"));
	static FName NameRGBA16F(TEXT("RGBA16F"));
	static FName NameRGBA8(TEXT("RGBA8"));

	// Error "formats" (uncompressed)
	static FName NamePOTERROR(TEXT("POTERROR"));
}

/** Listed in order of priority...if device supports multiple formats, first format in list will be chosen */
enum class EHTML5TextureFormatCategory
{
	DXT,
	ETC2,
	ASTC,

	Count,
};

/**
 * Implements the HTML5 target platform.
 */
class FHTML5TargetPlatform
	: public TTargetPlatformBase<FHTML5PlatformProperties>
{
public:

	/**
	 * Default constructor.
	 */
	FHTML5TargetPlatform(bool bInIsClient);

	/**
	 * Gets the name of the HTML5 platform variant, i.e. ASTC, ETC2, DXT, etc.
	 *
	 * @param Variant name.
	 */
	virtual FString GetHTML5VariantName() const
	{
		return FString();	
	}

	virtual FString IniPlatformName() const override
	{
		return "HTML5";
	}

	virtual FString PlatformName() const override
	{
		FString PlatformName = TEXT("HTML5");
		FString Variant = GetHTML5VariantName();
		if (Variant.Len() > 0)
		{
			PlatformName += FString(TEXT("_")) + Variant;
		}
		if (bIsClient)
		{
			PlatformName += TEXT("Client");
		}

		return PlatformName;
	}

	void RefreshHTML5Setup();

	//~ Begin ITargetPlatform Interface

	virtual void EnableDeviceCheck(bool OnOff) override {}

	virtual void GetAllDevices( TArray<ITargetDevicePtr>& OutDevices ) const override;

	virtual bool GenerateStreamingInstallManifest(const TMultiMap<FString, int32>& PakchunkMap, const TSet<int32>& PakchunkIndicesInUse) const override
	{
		return true;
	}

	virtual ITargetDevicePtr GetDefaultDevice( ) const override;

	virtual ITargetDevicePtr GetDevice( const FTargetDeviceId& DeviceId ) override;

	virtual bool IsRunningPlatform( ) const override;

	virtual bool IsServerOnly() const override
	{
		return false;
	}

	virtual bool IsClientOnly() const override
	{
		return bIsClient;
	}
	
	virtual bool SupportsFeature( ETargetPlatformFeatures Feature ) const override
	{
		switch (Feature)
		{
		case ETargetPlatformFeatures::Packaging:
			return true;
		case ETargetPlatformFeatures::MobileRendering:
			return true;
		case ETargetPlatformFeatures::DeferredRendering:
			return false;
		case ETargetPlatformFeatures::HalfFloatVertexFormat:
			return false;
		}

		return TTargetPlatformBase<FHTML5PlatformProperties>::SupportsFeature(Feature);
	}

	virtual bool IsSdkInstalled(bool bProjectHasCode, FString& OutDocumentationPath) const override;

#if WITH_ENGINE
	virtual void GetAllPossibleShaderFormats( TArray<FName>& OutFormats ) const override;

	virtual void GetAllTargetedShaderFormats( TArray<FName>& OutFormats ) const override;
	virtual const class FStaticMeshLODSettings& GetStaticMeshLODSettings() const override;

	virtual void GetTextureFormats( const UTexture* InTexture, TArray< TArray<FName> >& OutFormats) const override;

	virtual void GetAllTextureFormats(TArray<FName>& OutFormats) const override;

	virtual void GetReflectionCaptureFormats( TArray<FName>& OutFormats ) const override
	{
		OutFormats.Add(FName(TEXT("EncodedHDR")));
	}

	virtual const UTextureLODSettings& GetTextureLODSettings() const override;

	virtual void RegisterTextureLODSettings(const UTextureLODSettings* InTextureLODSettings) override
	{
		HTML5LODSettings = InTextureLODSettings;
	}

	virtual FName GetWaveFormat( const class USoundWave* Wave ) const override;
	virtual void GetAllWaveFormats(TArray<FName>& OutFormats) const override;

	// virtual FPlatformAudioCookOverrides* GetAudioCompressionSettings() const override;
#endif // WITH_ENGINE

	virtual bool SupportsVariants() const override;

	virtual FText GetVariantTitle() const override;

	DECLARE_DERIVED_EVENT(FHTML5TargetPlatform, ITargetPlatform::FOnTargetDeviceDiscovered, FOnTargetDeviceDiscovered);
	virtual FOnTargetDeviceDiscovered& OnDeviceDiscovered( ) override
	{
		return DeviceDiscoveredEvent;
	}

	DECLARE_DERIVED_EVENT(FHTML5TargetPlatform, ITargetPlatform::FOnTargetDeviceLost, FOnTargetDeviceLost);
	virtual FOnTargetDeviceLost& OnDeviceLost( ) override
	{
		return DeviceLostEvent;
	}

	//~ End ITargetPlatform Interface

protected:

	// true if this is a client TP
	bool bIsClient;

private:

	// Holds the HTML5 engine settings.
	FConfigFile HTML5EngineSettings;

	// Holds the local device.
	TMap<FString, FHTML5TargetDevicePtr> Devices;

#if WITH_ENGINE
	// Holds the cached target LOD settings.
	const UTextureLODSettings* HTML5LODSettings;

	// Holds the static mesh LOD settings.
	FStaticMeshLODSettings StaticMeshLODSettings;
#endif

	// Holds an event delegate that is executed when a new target device has been discovered.
	FOnTargetDeviceDiscovered DeviceDiscoveredEvent;

	// Holds an event delegate that is executed when a target device has been lost, i.e. disconnected or timed out.
	FOnTargetDeviceLost DeviceLostEvent;

	// The name of the default device
	FString DefaultDeviceName;

	// Holds a critical section for locking access to the collection of devices.
	static FCriticalSection DevicesCriticalSection;

	void PopulateDevices(TArray<FString>& DeviceMaps, FString prefix);

};

class FHTML5_DXTTargetPlatform : public FHTML5TargetPlatform
{
public:

	FHTML5_DXTTargetPlatform(bool bIsClient) : FHTML5TargetPlatform(bIsClient)
	{
		this->PlatformInfo = PlatformInfo::FindPlatformInfo("HTML5_DXT");
	}

	virtual FString GetHTML5VariantName() const override
	{
		return TEXT("DXT");
	}

	virtual FText DisplayName() const override
	{
		//return LOCTEXT("HTML5_DXT", "HTML5 (DXT)");
		return LOCTEXT("HTML5_DXT", "HTML5");
	}

	virtual FText GetVariantDisplayName() const override
	{
		return LOCTEXT("HTML5_DXT_ShortName", "DXT");
	}

	virtual float GetVariantPriority() const override
	{
		// TODO
		return 0.8f;
	}
};

class FHTML5_ASTCTargetPlatform : public FHTML5TargetPlatform
{
public:

	FHTML5_ASTCTargetPlatform(bool bIsClient) : FHTML5TargetPlatform(bIsClient) 
	{
		this->PlatformInfo = PlatformInfo::FindPlatformInfo("HTML5_ASTC");
	}

	virtual FString GetHTML5VariantName() const override
	{
		return TEXT("ASTC");
	}

	virtual FText DisplayName() const override
	{
		return LOCTEXT("HTML5_ASTC", "HTML5 (ASTC)");
	}

	virtual FText GetVariantDisplayName() const override
	{
		return LOCTEXT("HTML5_ASTC_ShortName", "ASTC");
	}

	virtual float GetVariantPriority() const override
    {
		// TODO
    	return 0.7f;
    }
};

//class FHTML5_ETC2TargetPlatform : public FHTML5TargetPlatform
//{
//public:
//
//	FHTML5_ETC2TargetPlatform(bool bIsClient) : FHTML5TargetPlatform(bIsClient)
//	{
//		this->PlatformInfo = PlatformInfo::FindPlatformInfo("HTML5_ETC2");
//	}
//
//	virtual FText DisplayName() const override
//	{
//		return LOCTEXT("HTML5_ETC2", "HTML5 (ETC2)");
//	}
//
//	virtual FString GetHTML5VariantName() const override
//	{
//		return TEXT("ETC2");
//	}
//
//	virtual FText GetVariantDisplayName() const override
//	{
//		return LOCTEXT("HTML5_ETC2_ShortName", "ETC2");
//	}
//
//	virtual float GetVariantPriority() const override
//	{
//		// TODO
//		return 0.6f;
//	}
//};