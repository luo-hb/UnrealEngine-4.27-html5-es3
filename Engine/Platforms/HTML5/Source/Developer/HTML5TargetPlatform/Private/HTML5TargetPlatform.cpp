// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

/*=============================================================================
	HTML5TargetPlatform.cpp: Implements the FHTML5TargetPlatform class.
=============================================================================*/

#include "HTML5TargetPlatform.h"
#include "HAL/PlatformFilemanager.h"
#include "HAL/FileManager.h"
#include "Misc/ScopeLock.h"
#if WITH_ENGINE
#include "AudioCompressionSettings.h"
#include "Sound/SoundWave.h"
#endif

#if PLATFORM_WINDOWS
#include "Windows/WindowsPlatformMisc.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogHTML5TargetPlatform, Log, All);


/* Static initialization
 *****************************************************************************/

FCriticalSection FHTML5TargetPlatform::DevicesCriticalSection;

 /* FHTML5TargetPlatform structors
 *****************************************************************************/

FHTML5TargetPlatform::FHTML5TargetPlatform(bool bInIsClient)
	: bIsClient(bInIsClient)
{
	// must use HTML5EngineSettings (which comes from "LoadLocalIniFile").
	// i.e. cannot use GConfig - for this contains only the active platform's ini files.
	FConfigCacheIni::LoadLocalIniFile(HTML5EngineSettings, TEXT("Engine"), true, *PlatformName());
	RefreshHTML5Setup();
#if WITH_ENGINE
	// load up texture settings from the config file
	HTML5LODSettings = nullptr;
	StaticMeshLODSettings.Initialize(HTML5EngineSettings);
#endif
}


 /* ITargetPlatform interface
 *****************************************************************************/

void FHTML5TargetPlatform::GetAllDevices( TArray<ITargetDevicePtr>& OutDevices ) const
{
	FScopeLock Lock( &DevicesCriticalSection );

	OutDevices.Reset();

	for( auto Iter = Devices.CreateConstIterator(); Iter; ++Iter )
	{
		OutDevices.Add( Iter.Value() );
	}
}



ITargetDevicePtr FHTML5TargetPlatform::GetDefaultDevice( ) const
{
	FScopeLock Lock( &DevicesCriticalSection );

	return Devices.FindRef( DefaultDeviceName );
}


ITargetDevicePtr FHTML5TargetPlatform::GetDevice( const FTargetDeviceId& DeviceId )
{
	if( DeviceId.GetPlatformName() == this->PlatformName() )
	{
		FScopeLock Lock( &DevicesCriticalSection );
		for( auto MapIt = Devices.CreateIterator(); MapIt; ++MapIt )
		{
			FHTML5TargetDevicePtr& Device = MapIt->Value;
			if( Device->GetName() == DeviceId.GetDeviceName() )
			{
				return Device;
			}
		}
	}

	return nullptr;
}

bool FHTML5TargetPlatform::IsSdkInstalled(bool bProjectHasCode, FString& OutDocumentationPath) const
{
	// TODO: redirect this to: https://github.com/UnrealEngineHTML5/Documentation/Platforms/HTML5/HowTo/README.1.emscripten.UE4.HTML5.md
	OutDocumentationPath = FString("Shared/Tutorials/SettingUpHTML5Tutorial");

	// When the EMSDK environment variable is used, locate Emscripten SDK from the directory
	// pointed to by that variable, instead of using a prepackaged SDK.
	FString EmsdkDirectory = FPlatformMisc::GetEnvironmentVariable(TEXT("EMSDK"));
	if (EmsdkDirectory.Len() > 0)
	{
		bool Exists = IFileManager::Get().DirectoryExists(*EmsdkDirectory);
		if (!Exists)
		{
			UE_LOG(LogTemp, Display, TEXT("Environment variable EMSDK is set to \"%s\", but that directory does not exist!"), *EmsdkDirectory);
		}
		return Exists;
	}

	// PLATFORMS EXTENSIONS
	FString SDKPath = FPaths::EnginePlatformExtensionsDir() / TEXT("HTML5/Build/emsdk");
	FString SDKDirectory = FPaths::ConvertRelativePathToFull(SDKPath);
	if (IFileManager::Get().DirectoryExists(*SDKDirectory))
	{
		return true;
	}

	UE_LOG(LogTemp, Display, TEXT("HTML5 SDK path \"%s\", does not exist!"), *SDKDirectory);
	return false;
}


bool FHTML5TargetPlatform::IsRunningPlatform( ) const
{
	return false; // but this will never be called because this platform doesn't run the target platform framework
}


#if WITH_ENGINE

static FName NAME_GLSL_ES3_0_HTML5(TEXT("GLSL_ES3_0_HTML5"));

void FHTML5TargetPlatform::GetAllPossibleShaderFormats( TArray<FName>& OutFormats ) const
{
	OutFormats.AddUnique(NAME_GLSL_ES3_0_HTML5);
}


void FHTML5TargetPlatform::GetAllTargetedShaderFormats( TArray<FName>& OutFormats ) const
{
	GetAllPossibleShaderFormats(OutFormats);
}


const class FStaticMeshLODSettings& FHTML5TargetPlatform::GetStaticMeshLODSettings( ) const
{
	return StaticMeshLODSettings;
}


void FHTML5TargetPlatform::GetTextureFormats( const UTexture* Texture, TArray< TArray<FName> >& OutFormats) const
{
#if WITH_EDITOR

	//UE_LOG(LogTemp, Display, TEXT("HTML5VariantName=%s"), *GetHTML5VariantName());

	bool bNoCompression = Texture->CompressionNone				// Code wants the texture uncompressed.
		|| (HasEditorOnlyData() && Texture->DeferCompression)	// The user wishes to defer compression, this is ok for the Editor only.
		|| (Texture->CompressionSettings == TC_EditorIcon)
		|| (Texture->LODGroup == TEXTUREGROUP_ColorLookupTable)	// Textures in certain LOD groups should remain uncompressed.
		|| (Texture->LODGroup == TEXTUREGROUP_Bokeh)
		|| (Texture->LODGroup == TEXTUREGROUP_IESLightProfile)
		|| (Texture->Source.GetSizeX() < 4) // Don't compress textures smaller than the DXT block size.
		|| (Texture->Source.GetSizeY() < 4)
		|| (Texture->Source.GetSizeX() % 4 != 0)
		|| (Texture->Source.GetSizeY() % 4 != 0);

	const int32 NumLayers = Texture->Source.GetNumLayers();
	TArray<FName>& OutFormatsForLayer = OutFormats.AddDefaulted_GetRef();
	OutFormatsForLayer.Reserve(NumLayers);

	for (int32 LayerIndex = 0; LayerIndex < NumLayers; ++LayerIndex)
	{
		const ETextureSourceFormat SourceFormat = Texture->Source.GetFormat(LayerIndex);
		FName TextureFormatName = NAME_None;

		// Determine the pixel format of the (un/)compressed texture
		if (bNoCompression)
		{
			if (Texture->HasHDRSource())
			{
				TextureFormatName = HTML5TexFormat::NameBGRA8;
			}
			else if (SourceFormat == TSF_G8 || Texture->CompressionSettings == TC_Grayscale)
			{
				TextureFormatName = HTML5TexFormat::NameG8;
			}
			else if (Texture->LODGroup == TEXTUREGROUP_Shadowmap)
			{
				TextureFormatName = HTML5TexFormat::NameG8;
			}
			else
			{
				TextureFormatName = HTML5TexFormat::NameRGBA8;
			}
		}
		else if (Texture->CompressionSettings == TC_HDR
			|| Texture->CompressionSettings == TC_HDR_Compressed)
		{
			TextureFormatName = HTML5TexFormat::NameRGBA16F;
		}
		else if (Texture->CompressionSettings == TC_Normalmap)
		{
			if (GetHTML5VariantName().Equals(TEXT("ETC2")))
			{
				TextureFormatName = HTML5TexFormat::NameETC2_RGB;
			}
			else if (GetHTML5VariantName().Equals(TEXT("ASTC")))
			{
				TextureFormatName = HTML5TexFormat::NameASTC_RGB;
			}
			else
			{
				TextureFormatName = HTML5TexFormat::NameDXT5;
			}
		}
		else if (Texture->CompressionSettings == TC_Displacementmap)
		{
			TextureFormatName = HTML5TexFormat::NameG8;
		}
		else if (Texture->CompressionSettings == TC_VectorDisplacementmap)
		{
			TextureFormatName = HTML5TexFormat::NameRGBA8;
		}
		else if (Texture->CompressionSettings == TC_Grayscale)
		{
			TextureFormatName = HTML5TexFormat::NameG8;
		}
		else if (Texture->CompressionSettings == TC_Alpha)
		{
			if (GetHTML5VariantName().Equals(TEXT("ETC2")))
			{
				TextureFormatName = HTML5TexFormat::NameG8;
			}
			else if (GetHTML5VariantName().Equals(TEXT("ASTC")))
			{
				TextureFormatName = HTML5TexFormat::NameG8;
			}
			else
			{
				TextureFormatName = HTML5TexFormat::NameDXT5;
			}
		}
		else if (Texture->CompressionSettings == TC_DistanceFieldFont)
		{
			TextureFormatName = HTML5TexFormat::NameG8;
		}
		else if (Texture->CompressionNoAlpha)
		{
			if (GetHTML5VariantName().Equals(TEXT("ETC2")))
			{
				TextureFormatName = HTML5TexFormat::NameETC2_RGB;
			}
			else if (GetHTML5VariantName().Equals(TEXT("ASTC")))
			{
				TextureFormatName = HTML5TexFormat::NameASTC_RGB;
			}
			else
			{
				TextureFormatName = HTML5TexFormat::NameDXT1;
			}
		}
		else if (Texture->bDitherMipMapAlpha)
		{
			if (GetHTML5VariantName().Equals(TEXT("ETC2")))
			{
				TextureFormatName = HTML5TexFormat::NameAutoETC2;
			}
			else if (GetHTML5VariantName().Equals(TEXT("ASTC")))
			{
				TextureFormatName = HTML5TexFormat::NameASTC_RGBA;
			}
			else
			{
				TextureFormatName = HTML5TexFormat::NameDXT5;
			}
		}
		else
		{
			if (GetHTML5VariantName().Equals(TEXT("ETC2")))
			{
				TextureFormatName = HTML5TexFormat::NameAutoETC2;
			}
			else if (GetHTML5VariantName().Equals(TEXT("ASTC")))
			{
				TextureFormatName = HTML5TexFormat::NameASTC_RGBAuto;
			}
			else
			{
				TextureFormatName = HTML5TexFormat::NameAutoDXT;
			}
		}

		// Some PC GPUs don't support sRGB read from G8 textures (e.g. AMD DX10 cards on ShaderModel3.0)
		// This solution requires 4x more memory but a lot of PC HW emulate the format anyway
		//if ((TextureFormatName == HTML5TexFormat::NameG8) && Texture->SRGB && !SupportsFeature(ETargetPlatformFeatures::GrayscaleSRGB))
		//{
		//	TextureFormatName = HTML5TexFormat::NameBGRA8;
		//}

		OutFormatsForLayer.Add(TextureFormatName);
	}
#endif // WITH_EDITOR
}

void FHTML5TargetPlatform::GetAllTextureFormats(TArray<FName>& OutFormats) const
{

#if WITH_EDITOR
	// Supported texture format names.
	if (GetHTML5VariantName().Equals(TEXT("ETC2")))
	{
		OutFormats.Add(HTML5TexFormat::NameETC2_RGB);
		OutFormats.Add(HTML5TexFormat::NameETC2_RGBA);
		OutFormats.Add(HTML5TexFormat::NameAutoETC2);
	}
	else if (GetHTML5VariantName().Equals(TEXT("ASTC")))
	{
		OutFormats.Add(HTML5TexFormat::NameASTC_RGB);
		OutFormats.Add(HTML5TexFormat::NameASTC_RGBA);
		OutFormats.Add(HTML5TexFormat::NameASTC_RGBAuto);
		OutFormats.Add(HTML5TexFormat::NameASTC_NormalAG);
		OutFormats.Add(HTML5TexFormat::NameASTC_NormalRG);
	}
	else
	{
		OutFormats.Add(HTML5TexFormat::NameDXT1);
		OutFormats.Add(HTML5TexFormat::NameDXT3);
		OutFormats.Add(HTML5TexFormat::NameDXT5);
		OutFormats.Add(HTML5TexFormat::NameDXT5n);
		OutFormats.Add(HTML5TexFormat::NameAutoDXT);
	}

	OutFormats.Add(HTML5TexFormat::NameBGRA8);
	OutFormats.Add(HTML5TexFormat::NameG8);
	OutFormats.Add(HTML5TexFormat::NameRGBA16F);
	OutFormats.Add(HTML5TexFormat::NameRGBA8);
#endif
}

const UTextureLODSettings& FHTML5TargetPlatform::GetTextureLODSettings() const
{
	return *HTML5LODSettings;
}


FName FHTML5TargetPlatform::GetWaveFormat( const USoundWave* Wave ) const
{
	static const FName NAME_OGG(TEXT("OGG"));
	static const FName NAME_ADPCM(TEXT("ADPCM"));

	if (Wave->IsSeekableStreaming())
	{
		return NAME_ADPCM;
	}

	return NAME_OGG;
}



void FHTML5TargetPlatform::GetAllWaveFormats(TArray<FName>& OutFormats) const
{
	static const FName NAME_ADPCM(TEXT("ADPCM"));
	static const FName NAME_OGG(TEXT("OGG"));

	OutFormats.Add(NAME_ADPCM);
	OutFormats.Add(NAME_OGG);
}

// FPlatformAudioCookOverrides* FHTML5TargetPlatform::GetAudioCompressionSettings() const
// {
// 	return nullptr;
// }

#endif // WITH_ENGINE

bool FHTML5TargetPlatform::SupportsVariants() const
{
	return true;
}

FText FHTML5TargetPlatform::GetVariantTitle() const
{
	return LOCTEXT("HTML5VariantTitle", "Texture Format");
}

void FHTML5TargetPlatform::RefreshHTML5Setup()
{
	FString Temp;
	if (!FHTML5TargetPlatform::IsSdkInstalled(true, Temp))
	{
		// nothing to do.
		return;
	}

	FScopeLock Lock( &DevicesCriticalSection );
	// nuke everything and then repopulate
	for (auto Iter = Devices.CreateIterator(); Iter; ++Iter)
	{
		FHTML5TargetDevicePtr Device = Iter->Value;
		Iter.RemoveCurrent();
		DeviceLostEvent.Broadcast(Device.ToSharedRef());
	}

	// fill optional items first - these may be empty...
	TArray<FString> DeviceMaps;
//	GConfig->GetArray( TEXT("/Script/HTML5PlatformEditor.HTML5SDKSettings"), TEXT("BrowserLauncher"), DeviceMaps, GEngineIni );
	HTML5EngineSettings.GetArray( TEXT("/Script/HTML5PlatformEditor.HTML5SDKSettings"), TEXT("BrowserLauncher"), DeviceMaps);
	PopulateDevices(DeviceMaps, TEXT("user: "));
	DefaultDeviceName.Empty(); // force default to one of the common browsers

	// fill with "common browsers" (if they are installed)...
	DeviceMaps.Empty();
//	GConfig->GetArray( TEXT("/Script/HTML5PlatformEditor.HTML5Browsers"), TEXT("BrowserLauncher"), DeviceMaps, GEngineIni );
	HTML5EngineSettings.GetArray( TEXT("/Script/HTML5PlatformEditor.HTML5Browsers"), TEXT("BrowserLauncher"), DeviceMaps);
	PopulateDevices(DeviceMaps, TEXT(""));
}

void FHTML5TargetPlatform::PopulateDevices(TArray<FString>& DeviceMaps, FString prefix)
{
	if ( ! DeviceMaps.Num() )
	{
		return;
	}

	for (auto It : DeviceMaps)
	{
		FString DeviceName = "";
		FString DevicePath = "";
		if( FParse::Value( *It, TEXT( "BrowserName=" ), DeviceName ) && !DeviceName.IsEmpty() &&
			FParse::Value( *It, TEXT( "BrowserPath=(FilePath=" ), DevicePath ) && !DevicePath.IsEmpty() )
		{
// #if PLATFORM_WINDOWS
// 			if ( DeviceName.StartsWith( TEXT( "Canary" ) ) )
// 			{
// 				FString UserName = FPlatformMisc::GetEnvironmentVariable(TEXT("USRENAME"));
// 				DevicePath.Replace( TEXT("your_username"), *UserName );
// 			}
// #endif
			if (FPlatformFileManager::Get().GetPlatformFile().FileExists(*DevicePath) ||
			    FPlatformFileManager::Get().GetPlatformFile().DirectoryExists(*DevicePath))
			{
				DeviceName = prefix + DeviceName;
				FHTML5TargetDevicePtr& Device = Devices.FindOrAdd( DeviceName );
				if( ! Device.IsValid() ) // do not override developer's entry
				{
					Device = MakeShareable( new FHTML5TargetDevice( *this, DeviceName, DevicePath, TEXT("DXT") ) ); // TODO
					DeviceDiscoveredEvent.Broadcast( Device.ToSharedRef() );
					if ( DefaultDeviceName.IsEmpty() )
					{
						DefaultDeviceName = DeviceName;
					}
				}
			}
		}
	}

#if PLATFORM_WINDOWS
	if ( prefix == "" )
	{
		// edge is launched via explorer.exe or start - which always exists but requires a parameter
		// this may potentially be used with other browsers (the use of additional parameters)
		// until then, special case this here...
		FString out_OSVersionLabel;
		FString out_OSSubVersionLabel;
		FPlatformMisc::GetOSVersions(out_OSVersionLabel, out_OSSubVersionLabel);
		{
			if (out_OSVersionLabel == "Windows 10")
			{
				FString DeviceName = "Edge";
				FString DevicePath = "start microsoft-edge:";
				FHTML5TargetDevicePtr& Device = Devices.FindOrAdd( DeviceName );
				if( ! Device.IsValid() ) // do not override developer's entry
				{
					Device = MakeShareable( new FHTML5TargetDevice( *this, DeviceName, DevicePath, TEXT("DXT") ) ); // TODO
					DeviceDiscoveredEvent.Broadcast( Device.ToSharedRef() );
					if ( DefaultDeviceName.IsEmpty() )
					{
						DefaultDeviceName = DeviceName;
					}
				}
			}
		}
	}
#endif

}
