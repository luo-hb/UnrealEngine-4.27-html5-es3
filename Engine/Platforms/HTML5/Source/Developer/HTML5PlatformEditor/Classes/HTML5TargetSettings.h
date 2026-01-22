// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

/*=============================================================================
	HTML5TargetSettings.h: Declares the UHTML5TargetSettings class.
=============================================================================*/

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "UObject/Object.h"
#include "Engine/EngineTypes.h"
#include "HTML5TargetSettings.generated.h"


/**
* Enumerates available Canvas Scaling Modes
*/
UENUM()
namespace ECanvasScalingMode
{
	enum Type
	{
		Stretch = 1,
		Aspect,
		Fixed,
	};
}

/**
* Enumerates available Profiler Modes
*/
UENUM()
namespace EEmscriptenProfilerMode
{
	enum Type
	{
		None = 0,
		CPU,
		Memory,
		Thread,
	};
}

/**
 * Implements the settings for the HTML5 target platform.
 */
UCLASS(config=Engine, defaultconfig)
class HTML5PLATFORMEDITOR_API UHTML5TargetSettings
	: public UObject
{
public:

	GENERATED_UCLASS_BODY()

	// ------------------------------------------------------------
	// Use HTML5 .ini files in the editor
	virtual const TCHAR* GetConfigOverridePlatform() const override
	{
		return TEXT("HTML5");
	}

	// ------------------------------------------------------------

	/**
	 * Use IndexedDB storage (TODO: use Cache API)
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "IndexedDB storage"))
	bool EnableIndexedDB;

	/**
	 * Use Fixed TimeStep
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Fixed TimeStep (i.e. use requestAnimationFrame)"))
	bool UseFixedTimeStep; // need to make a note of: answerhub 409629

	/**
	 * Enable Multithreading
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Multithreading support"))
	bool EnableMultithreading;

	/**
	 * Use OffscreenCanvas Support (else use Offscreen Framebuffer)
	 * Note: Multithreading rendering option (Experimental)
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Offscreen Canvas [experimental]"))
	bool OffscreenCanvas;

	/**
	 * Enable ASTC texture compression data variant for mobile platforms.
	 *
	 * When enabled, you can also build the HTML5 (ASTC) target which will generate an '.astc' variant of the packaged data file using ASTC (rather than default DXT) texture compression.
	 * You should package both the normal HTML5 and HTML5 (ASTC) targets into the same folder. The normal data file variant will be used on desktop, and the ASTC data file variant will be used when the web page is loaded on a mobile platform.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Use ASTC Data Variant for Mobile (Experimental)"))
	bool bUseASTCDataVariantForMobile;

	/**
	 * Specify a session storage key which will contain the command line.
	 * This allows a convenient way to invoke the packaged application with different command lines e.g. for different maps / modes etc.
	 * If empty - the default command line will always be used.
	 *
	 * For example, if you set this to:
	 * UnrealEngine_CommandLine
	 * Then in JavaScript, before navigating the user's browser to the application, you could set the command line as such:
	 * window.sessionStorage.setItem('UnrealEngine_CommandLine', 'SomeSpecificMap -stdout');
	 * window.location.href = 'some url'; // navigate the user to the packaged application
	 * 
	 * NOTE: When using this HTML5 Shipping builds will automatically be built with UE_ALLOW_MAP_OVERRIDE_IN_SHIPPING=1 so they can accept a command line.
	 *
	 * For further information on session storage: https://developer.mozilla.org/en-US/docs/Web/API/Window/sessionStorage
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Session storage command line key"))
	FString SessionStorageCommandLineKey;
	
	/**
	 * Specify a session storage key which will contain a websocket URL to be used in all multiplayer connection attempts.
	 * This overrides whatever IP the Unreal Engine is trying to connect to and allows us to connect to WebSockets
	 * hosted at particular URLs (rather than IPs). This is useful if we want to use SSL websockets (which is required
	 * when serving the HTML5 application via HTTPS). 
	 * If empty - the normal IP address connection behavior will occur.
	 *
	 * For example, if you set this to:
	 * UnrealEngine_WebSocketUrl
	 * Then in JavaScript, before navigating the user's browser to the application, you could set the URL as such:
	 * window.sessionStorage.setItem('UnrealEngine_WebSocketUrl', 'wss://someunrealserver:8889');
	 * window.location.href = 'some url'; // navigate the user to the packaged application
	 *
	 * For further information on session storage: https://developer.mozilla.org/en-US/docs/Web/API/Window/sessionStorage
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Session storage WebSocket URL key"))
	FString SessionStorageWebSocketUrlKey;

	/**
	 * Enable Tracing (trace.h)
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Tracing support"))
	bool EnableTracing;

	/**
	 * Profiler Modes
	 * Show embeded profiler onto the generated page.
	 * NONE   : disable all profiler
	 * CPU    : use this to perform cursory interactive performance profiling
	 * Memory : use this to profile the application usage of the Emscripten HEAP
	 * Thread : use this to profile the application usage of pthreads when targeting multithreaded builds
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten)
	TEnumAsByte<EEmscriptenProfilerMode::Type> EmscriptenProfilerMode;

	/**
	 * Request pointerlock before switching to fullscreen (Experimental).
	 * This can also help if the user's browser does not currently allow pointerlock after switching to fullscreen (e.g. an issue in some versions of Safari).
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Emscripten, Meta = (DisplayName = "Request pointerlock before fullscreen (Experimental)"))
	bool bRequestPointerlockBeforeFullscreen;

	/**
	 * CSS style for web page background which is not covered by your rendered content
	 * (i.e. for the gaps where the users web browser size does not perfectly match the size of your rendered content). 
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Background CSS Style"))
	FString BackgroundCssStyle;

	/**
	 * If enabled, the toolbar buttons will be just icons only (no text).
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Icons only toolbar"))
	bool bIconsOnlyToolbar;

	/**
	 * IF enabled, toolbar buttons will be transparent with no border so only the icon and text will be visible.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Transparent toolbar"))
	bool bTransparentToolbar;

	/**
	 * If enabled, the toolbar buttons will appear over the top of your rendered content
	 * rather than on a separate bar below your rendered content.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Overlay toolbar"))
	bool bOverlayToolbar;

	/**
	 * Show Exit Pointerlock button which the user can use to manually ask the application to exit pointerlock (Experimental).
	 * This is done by telling the application that the window has been deactivated (this should indicate that pointerlock must end).
	 * This can also be useful for applications that support touch input and want to be able to toggle pointerlock on and off.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Show Exit Pointerlock button (Experimental)"))
	bool bShowExitPointerlockButton;

	/**
	 * Show About button which the user can use to toggle a popup displaying the About HTML.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Show About button"))
	bool bShowAboutButton;

	/**
	 * Show Pause/Resume button(s) which the user can use to pause and resume your rendered content.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Show Pause/Resume button(s)"))
	bool bShowPauseResumeButton;

	/**
	 * Show Clear IndexedDB button which the user can use to clear the cached/local data in the browser's IndexedDB.
	 * This only applies if IndexedDB storage option is also enabled.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Show Clear IndexedDB button"))
	bool bShowClearIndexedDBButton;

	/**
	 * Show Fullscreen button which the user can use to switch your rendered content to fullscreen mode.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Show Fullscreen button"))
	bool bShowFullscreenButton;

	/**
	 * Text which is used for the Exit Pointerlock button (Experimental).
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Exit Pointerlock button text (Experimental)"))
	FString ExitPointerlockButtonText;

	/**
	 * Text which is used for the About button.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "About button text"))
	FString AboutButtonText;

	/**
	 * Text which is used for the Pause button.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Pause button text"))
	FString PauseButtonText;

	/**
	 * Text which is used for the Resume button.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Resume button text"))
	FString ResumeButtonText;

	/**
	 * Text which is used for the Clear IndexedDB button.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Clear IndexedDB button text"))
	FString ClearIndexedDBButtonText;

	/**
	 * Text which is used for the fullscreen button.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="Web Page Template Customization", Meta = (DisplayName = "Fullscreen button text"))
	FString FullscreenButtonText;

	/**
	 * Information (as HTML) about the packaged application that can be shown to the user in an About popup dialog.
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category="HTML", Meta = (DisplayName = "About HTML", MultiLine = true))
	FString AboutHTML;

	// ------------------------------------------------------------

	/**
	 * Canvas scaling mode
	 * How the canvas size changes when the browser window is resized by dragging from the corner.
	 * STRETCH : dynamic dimensions (both canvas size and app resolution scales)
	 * ASPECT  : use the aspect ratio that the canvas will be constrained to (canvas will scale while app stays locked)
	 * FIXED   : fixed resolution that the app will render to (canvas and app dimensions will be locked)
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Canvas)
	TEnumAsByte<ECanvasScalingMode::Type> CanvasScalingMode;

	// ------------------------------------------------------------

	/**
	 * Compress Files
	 * NOTE 1: it is also recommended to NOT enable PAK file packaging - this is currently redundant
	 * NOTE 2: future emscripten version will allow separate (asset) files in a new FileSystem feature - which will make use of this (as well as PAK file) option again
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Packaging, Meta = (DisplayName = "Compress files during packaging"))
	bool Compressed;

	/**
	 * Package JQuery and Bootstrap.
	 * 
	 * If enabled, JQuery and Bootstrap files will be included in the packaged files so you can host them along with the generated application (the web page will then refer to the JQuery and Bootstrap assets relatively rather than using a CDN).
	 * If disabled, you will not have to host these files and the web page will instead refer to a CDN to obtain the assets (this was the original approach).
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category=Packaging, Meta = (DisplayName = "Package JQuery and Bootstrap"))
	bool bPackageJQueryAndBootstrap;

	// ------------------------------------------------------------

	/**
	 * Port to use when deploying game from the editor
	 */
	UPROPERTY(GlobalConfig, EditAnywhere, Category = Launch, Meta = (DisplayName = "Port to use when deploying game from the editor", ClampMin="49152", ClampMax="65535"))
	int32 DeployServerPort;

	// ------------------------------------------------------------

	UPROPERTY(GlobalConfig, EditAnywhere, Category = Amazon_S3, Meta = (DisplayName = "Upload builds to Amazon S3 when packaging"))
	bool UploadToS3;

	/**
	* Required
	*/
	UPROPERTY(GlobalConfig, EditAnywhere, Category = Amazon_S3, Meta = (DisplayName = "Amazon S3 Region", EditCondition = "UploadToS3"))
	FString S3Region;
	/**
	* Required
	*/
	UPROPERTY(GlobalConfig, EditAnywhere, Category = Amazon_S3, Meta = (DisplayName = "Amazon S3 Key ID", EditCondition = "UploadToS3"))
	FString S3KeyID;
	/**
	* Required
	*/
	UPROPERTY(GlobalConfig, EditAnywhere, Category = Amazon_S3, Meta = (DisplayName = "Amazon S3 Secret Access Key", EditCondition = "UploadToS3"))
	FString S3SecretAccessKey;
	/**
	* Required
	*/
	UPROPERTY(GlobalConfig, EditAnywhere, Category = Amazon_S3, Meta = (DisplayName = "Amazon S3 Bucket Name", EditCondition = "UploadToS3"))
	FString S3BucketName;
	/**
	* Provide another level of nesting beyond the bucket. Can be left empty, defaults to game name. DO NOT LEAVE A TRAILING SLASH!
	*/
	UPROPERTY(GlobalConfig, EditAnywhere, Category = Amazon_S3, Meta = (DisplayName = "Nested Folder Name", EditCondition = "UploadToS3"))
	FString S3FolderName;

	/** Which of the currently enabled spatialization plugins to use on Windows. */
	UPROPERTY(config, EditAnywhere, Category = "Audio")
	FString SpatializationPlugin;

	/** Which of the currently enabled reverb plugins to use on Windows. */
	UPROPERTY(config, EditAnywhere, Category = "Audio")
	FString ReverbPlugin;

	/** Which of the currently enabled occlusion plugins to use on Windows. */
	UPROPERTY(config, EditAnywhere, Category = "Audio")
	FString OcclusionPlugin;
};

