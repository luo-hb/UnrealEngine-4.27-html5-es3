// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#include "OpenGLDrvPrivate.h"
THIRD_PARTY_INCLUDES_START
#ifdef HTML5_USE_SDL2
#include <SDL.h>
#endif
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
THIRD_PARTY_INCLUDES_END
#include "HTML5JavaScriptFx.h"

#include "OpenGLShaders.h"

DEFINE_LOG_CATEGORY_STATIC(LogHTML5OpenGL, Log, All);

void FHTML5OpenGL::ProcessExtensions( const FString& ExtensionsString )
{
	FOpenGLES::ProcessExtensions(ExtensionsString);
	
	bSupportsDXT = ExtensionsString.Contains(TEXT("GL_NV_texture_compression_s3tc"))  ||
		ExtensionsString.Contains(TEXT("GL_EXT_texture_compression_s3tc")) ||
		ExtensionsString.Contains(TEXT("WEBGL_compressed_texture_s3tc"))   ||
		(ExtensionsString.Contains(TEXT("GL_EXT_texture_compression_dxt1")) &&    // ANGLE (for HTML5_Win32) exposes these 3 as discrete extensions
		ExtensionsString.Contains(TEXT("GL_ANGLE_texture_compression_dxt3")) &&
		ExtensionsString.Contains(TEXT("GL_ANGLE_texture_compression_dxt5")) );

	bSupportsETC2 = true; // TODO

	bSupportsASTC = true; // TODO
}

void FHTML5OpenGL::PE_GetCurrentOpenGLShaderDeviceCapabilities(FOpenGLShaderDeviceCapabilities& Capabilities)
{
	Capabilities.TargetPlatform = EOpenGLShaderTargetPlatform::OGLSTP_Unknown;
}

void FHTML5OpenGL::PE_SetupTextureFormat(void(*SetupTextureFormat)(EPixelFormat, const FOpenGLTextureFormat&))
{
	SetupTextureFormat(PF_R8G8B8A8_UINT, FOpenGLTextureFormat(GL_RGBA8UI, GL_RGBA8UI, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, false, false));
}

struct FPlatformOpenGLContext
{
	GLuint			ViewportFramebuffer;
#ifdef HTML5_USE_SDL2
	SDL_GLContext Context; /* Our opengl context handle */
#else
	EMSCRIPTEN_WEBGL_CONTEXT_HANDLE Context;
#endif

	FPlatformOpenGLContext()
		:Context(NULL),
		ViewportFramebuffer(0)
	{
	}
};

extern "C" int GSystemResolution_ResX();
extern "C" int GSystemResolution_ResY();

struct FPlatformOpenGLDevice
{
	FPlatformOpenGLDevice()
	{
		SharedContext = new FPlatformOpenGLContext;

		int width, height;
		emscripten_get_canvas_element_size("#canvas", &width, &height);

#ifdef HTML5_USE_SDL2
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_EGL, 1);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);

		SDL_GL_SetAttribute( SDL_GL_RED_SIZE, 8 );
		SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE, 8 );
		SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE, 8 );
		SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 32 );
		SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

		WindowHandle = SDL_CreateWindow("HTML5", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
#else
		// Specifies the CSS ID of the <canvas> element on the page on which to create a context. ("#canvas" is special and means Module['canvas'])
		WindowHandle = "#canvas";
#ifdef __EMSCRIPTEN_PTHREADS__
		thread = 0;
#endif
#endif
		UE_GSystemResolution( GSystemResolution_ResX, GSystemResolution_ResY );
//		emscripten_set_canvas_element_size( GSystemResolution_ResX(), GSystemResolution_ResY() ); // XXX: this might need to go into HTML5JavaScript.js::UE_GSystemResolution()
		PlatformCreateOpenGLContext(this,(void*)WindowHandle);
	}

	FPlatformOpenGLContext* SharedContext;

#ifdef HTML5_USE_SDL2
	SDL_Window* WindowHandle; /* Our window handle */
#else
	const char *WindowHandle;
#ifdef __EMSCRIPTEN_PTHREADS__
	pthread_t thread;
#endif
#endif
};

FPlatformOpenGLDevice* PlatformCreateOpenGLDevice()
{
	return new FPlatformOpenGLDevice;
}

bool PlatformCanEnableGPUCapture()
{
	return false;
}

void PlatformReleaseOpenGLContext(FPlatformOpenGLDevice* Device, FPlatformOpenGLContext* Context)
{
	check (Device);
EM_ASM({ console.log("!!! PlatformReleaseOpenGLContext 00"); });

	glDeleteFramebuffers(1, &Device->SharedContext->ViewportFramebuffer);
	Device->SharedContext->ViewportFramebuffer = 0;

#ifdef HTML5_USE_SDL2
	SDL_GL_DeleteContext(Device->SharedContext->Context);
	SDL_DestroyWindow(Device->WindowHandle);
#else
	emscripten_webgl_make_context_current(0);
	emscripten_webgl_destroy_context(Device->SharedContext->Context);
#ifdef __EMSCRIPTEN_PTHREADS__
	if ( Device->thread )
	{
		pthread_exit(0);
		Device->thread = 0;
	}
#endif
#endif
	Device->SharedContext->Context = 0;
}

void PlatformDestroyOpenGLDevice(FPlatformOpenGLDevice* Device)
{
	PlatformReleaseOpenGLContext( Device, NULL);
}

FPlatformOpenGLContext* PlatformGetOpenGLRenderingContext(FPlatformOpenGLDevice* Device)
{
	return Device->SharedContext;
}

void _HTML5CreateContext(FPlatformOpenGLDevice* Device, void* InWindowHandle)
{
#ifdef __EMSCRIPTEN_PTHREADS__
	EM_ASM({
			console.log("kai pthread["+_pthread_self()+"] _HTML5CreateContext Device[" + $0 + "] InWindowHandle[" + $1 + "] GUseThreadedRendering[" + $2 + "] FHTML5Misc::UseRenderThread()[" + $3 + "]");
		}, Device, InWindowHandle, GUseThreadedRendering, FHTML5Misc::UseRenderThread());
#endif
	EmscriptenWebGLContextAttributes attr;
	emscripten_webgl_init_context_attributes(&attr);
	// alpha enabled on context as per recommendation:
	// https://developer.mozilla.org/en-US/docs/Web/API/WebGL_API/WebGL_best_practices#avoid_alphafalse_which_can_be_expensive
	attr.alpha = EM_TRUE;
	attr.depth = EM_TRUE;
	attr.stencil = EM_FALSE;
	attr.antialias = EM_FALSE;
	attr.majorVersion = 2; // TODO: Set to 2 if targeting WebGL 2
	attr.enableExtensionsByDefault = EM_TRUE;
	attr.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
	//attr.preserveDrawingBuffer = EM_TRUE;
#ifdef __EMSCRIPTEN_PTHREADS__
	if ( GUseThreadedRendering )
	{
		// New explicit swapping support (application controls when to swap) is only available in multithreaded mode.
		// see PlatformBlitToViewport() below
		attr.explicitSwapControl = EM_TRUE;
		UE_LOG(LogRHI, Log, TEXT("Multithreading enabled, targeting explicitSwapControl=1"));

		// Rendering thread requires access to a WebGL context from multiple threads, in which case
		// WebGL proxying will need to be used (no OffscreenCanvas)
		attr.proxyContextToMainThread = EMSCRIPTEN_WEBGL_CONTEXT_PROXY_ALWAYS;
		attr.renderViaOffscreenBackBuffer = EM_TRUE;
	}
	else
#endif
	{
		// In singlethreaded builds, this does not exist, and we rely on WebGL's "implicit" swap behavior where exiting the animation tick handler() always swaps.
		attr.explicitSwapControl = 0;
		UE_LOG(LogRHI, Log, TEXT("Multithreading not enabled, setting explicitSwapControl=0"));
	}

#ifdef HTML5_USE_SDL2
	Device->SharedContext->Context = SDL_GL_CreateContext((SDL_Window*)InWindowHandle);
#else
	Device->SharedContext->Context = emscripten_webgl_create_context("#canvas", &attr);
#endif

// 	if (!Device->SharedContext->Context && attr.majorVersion == 2)
// 	{
// #ifndef __EMSCRIPTEN_PTHREADS__
// 		// If WebGL 2 context creation failed, try WebGL 1 as a fallback.
// 		attr.majorVersion = 1;
// #ifdef HTML5_USE_SDL2
// 		Device->SharedContext->Context = SDL_GL_CreateContext((SDL_Window*)InWindowHandle);
// #else
// 		Device->SharedContext->Context = emscripten_webgl_create_context("#canvas", &attr);
// #endif
// #endif
// 	}

	if (!Device->SharedContext->Context)
	{
		UE_LOG(LogRHI, Fatal, TEXT("Failed to create WebGL context!"));
	}

#ifndef HTML5_USE_SDL2
	EMSCRIPTEN_RESULT r = emscripten_webgl_make_context_current(Device->SharedContext->Context);
	if (r != EMSCRIPTEN_RESULT_SUCCESS)
	{
		UE_LOG(LogRHI, Fatal, TEXT("Failed to activate WebGL context!"));
	}
	else
	{
		UE_LOG(LogRHI, Log, TEXT("WebGL context successfully activated!"));
	}
#endif
}

FPlatformOpenGLContext* PlatformCreateOpenGLContext(FPlatformOpenGLDevice* Device, void* InWindowHandle)
{
#ifdef HTML5_USE_SDL2
	Device->SharedContext->Context = SDL_GL_CreateContext((SDL_Window*)InWindowHandle);
#else

// NOTE: when using PROXY_TO_PTHREAD -- the following is already done
//#ifdef __EMSCRIPTEN_PTHREADS__
//	if ( GUseThreadedRendering )
//	{
//		pthread_attr_t pt_attr;
//		pthread_attr_init(&pt_attr);
//		emscripten_pthread_attr_settransferredcanvases(&pt_attr, Device->WindowHandle); // #canvas
//		pthread_attr_destroy(&pt_attr);
//	}
//#endif

	//EM_ASM({ console.log("CANVAS OBJECT:" + Module['canvas']); });
	_HTML5CreateContext(Device, InWindowHandle);

#endif
	return Device->SharedContext;
}

void PlatformDestroyOpenGLContext(FPlatformOpenGLDevice* Device, FPlatformOpenGLContext* Context)
{
	PlatformReleaseOpenGLContext( Device, Context);
}

void* PlatformGetWindow(FPlatformOpenGLContext* Context, void** AddParam)
{
	check(Context);

	return (void*)Context->Context;
}

bool PlatformBlitToViewport( FPlatformOpenGLDevice* Device, const FOpenGLViewport& Viewport, uint32 BackbufferSizeX, uint32 BackbufferSizeY, bool bPresent,bool bLockToVsync )
{
#ifdef HTML5_USE_SDL2
	SDL_GL_SwapWindow(Device->WindowHandle);
#else

#ifdef __EMSCRIPTEN_PTHREADS__
	if ( GUseThreadedRendering )
	{
		emscripten_webgl_commit_frame();
	}
#endif

#endif
	return true;
}

void PlatformRenderingContextSetup(FPlatformOpenGLDevice* Device)
{
#ifndef HTML5_USE_SDL2
	// Function name says "Rendering Context", but WebGL doesn't support resource
	// sharing, so this actually just does Shared Context setup.
#ifdef __EMSCRIPTEN_PTHREADS__
	EM_ASM({console.log("kai pthread["+ _pthread_self() +"] PlatformRenderingContextSetup " + $0)}, Device->SharedContext->Context);
#endif

	check( Device && Device->WindowHandle && Device->SharedContext && Device->SharedContext->Context );

	EM_ASM({console.log("kai PlatformRenderingContextSetup: UseRenderThread ->", $0)}, GUseThreadedRendering);
	if (GUseThreadedRendering)
	{
		EMSCRIPTEN_RESULT r = emscripten_webgl_make_context_current(Device->SharedContext->Context);
		EM_ASM({console.log("kai PlatformRenderingContextSetup: emscripten_webgl_make_context_current ->", $0)}, r);

#ifdef __EMSCRIPTEN_PTHREADS__
		// Hack: We may be on another thread than the one that initially created the context. Create a new context to this thread.
		if (r != EMSCRIPTEN_RESULT_SUCCESS)
		{
			UE_LOG(LogRHI, Warning, TEXT("Failed to activate WebGL context!"));

			PlatformCreateOpenGLContext(Device, (void*)"HTML5OpenGL.cpp");

			if (!Device->SharedContext->Context)
			{
				UE_LOG(LogRHI, Fatal, TEXT("Failed to create WebGL context on thread!"));
			}

			r = emscripten_webgl_make_context_current(Device->SharedContext->Context);
		}
#endif

		if (r != EMSCRIPTEN_RESULT_SUCCESS)
		{
			UE_LOG(LogRHI, Fatal, TEXT("Failed to activate WebGL context after creation!"));
		}
	}
	else
	{
		EM_ASM({console.log("kai PlatformRenderingContextSetup: emscripten_webgl_get_current_context ->", $0, "DSC -> ", $1)},
				emscripten_webgl_get_current_context(), Device->SharedContext->Context );
	}
#else
	// TODO: get Kai's SDL2 solution
#endif
}

void PlatformFlushIfNeeded()
{
EM_ASM({ console.log("XXX XXX PlatformFlushIfNeeded -- PlatformFlushIfNeeded -- PlatformFlushIfNeeded "); });
}

void PlatformRebindResources(FPlatformOpenGLDevice* Device)
{
}

void PlatformSharedContextSetup(FPlatformOpenGLDevice* Device)
{
	EM_ASM({console.log("kai PlatformSharedContextSetup " + $0)}, Device->SharedContext->Context);
	PlatformRenderingContextSetup(Device);
}

void PlatformNULLContextSetup()
{
#ifndef HTML5_USE_SDL2
	emscripten_webgl_make_context_current(0);
#else
	// PlatformReleaseOpenGLContext?
#endif
}

EOpenGLCurrentContext PlatformOpenGLCurrentContext(FPlatformOpenGLDevice* Device)
{
	check(PlatformContextIsCurrent((uint64) Device->SharedContext->Context));
	return CONTEXT_Shared;
}

void* PlatformOpenGLCurrentContextHandle(FPlatformOpenGLDevice* Device)
{
	return(void*) Device->SharedContext->Context;
}

void PlatformResizeGLContext( FPlatformOpenGLDevice* Device, FPlatformOpenGLContext* Context, uint32 SizeX, uint32 SizeY, bool bFullscreen, bool bWasFullscreen, GLenum BackBufferTarget, GLuint BackBufferResource)
{
	check(Context);
	VERIFY_GL_SCOPE();

	UE_LOG(LogHTML5OpenGL, Verbose, TEXT("PlatformResizeGLContext(%d,%d)"), SizeX, SizeY);

#ifdef HTML5_USE_SDL2
	SDL_SetWindowSize(Device->WindowHandle,SizeX,SizeY);
#else
	emscripten_set_canvas_element_size(Device->WindowHandle, SizeX, SizeY);
#endif

	glViewport(0, 0, SizeX, SizeY);
}

void PlatformGetSupportedResolution(uint32 &Width, uint32 &Height)
{
	emscripten_get_canvas_element_size("#canvas", (int*)&Width, (int*)&Height);
}

bool PlatformGetAvailableResolutions(FScreenResolutionArray& Resolutions, bool bIgnoreRefreshRate)
{
	return true;
}

bool PlatformInitOpenGL()
{
	UE_LOG(LogTemp, Warning, TEXT("PlatformInitOpenGL"));
	return true;
}

bool PlatformOpenGLContextValid()
{
	return emscripten_webgl_get_current_context() != 0;
}

int32 PlatformGlGetError()
{
	return glGetError();
}

void PlatformGetBackbufferDimensions( uint32& OutWidth, uint32& OutHeight )
{
#ifdef HTML5_USE_SDL2
	SDL_Window* WindowHandle= SDL_GL_GetCurrentWindow();
	check(WindowHandle);
	SDL_Surface *Surface= SDL_GetWindowSurface(WindowHandle);
	check(Surface);
	OutWidth  = Surface->w;
	OutHeight = Surface->h;
#else
	emscripten_get_canvas_element_size("#canvas", (int*)&OutWidth, (int*)&OutHeight);
#endif
	UE_LOG(LogHTML5OpenGL, Verbose, TEXT("PlatformGetBackbufferDimensions(%d, %d)"), OutWidth, OutHeight);
}

// =============================================================

bool PlatformContextIsCurrent( uint64 QueryContext )
{
#ifdef HTML5_USE_SDL2
	return true;
#else
#if defined(__EMSCRIPTEN_PTHREADS__) && ! HTML5_ENABLE_RENDERER_THREAD
	if ( emscripten_webgl_get_current_context() != (EMSCRIPTEN_WEBGL_CONTEXT_HANDLE)QueryContext ) {
		EM_ASM({
			console.log("XXX pthread["+_pthread_self()+"] PlatformContextIsCurrent curctx["+$0+"] qctx["+$1+"]");
		}, emscripten_webgl_get_current_context(), (uint32)QueryContext );
		return true;
	}
#endif
	return emscripten_webgl_get_current_context() == (EMSCRIPTEN_WEBGL_CONTEXT_HANDLE)QueryContext;
#endif
}

FRHITexture* PlatformCreateBuiltinBackBuffer(FOpenGLDynamicRHI* OpenGLRHI, uint32 SizeX, uint32 SizeY)
{
	UE_LOG(LogHTML5OpenGL, Verbose, TEXT("PlatformCreateBuiltinBackBuffer(%d, %d)"), SizeX, SizeY);
	ETextureCreateFlags Flags = TexCreate_RenderTargetable;
	FOpenGLTexture2D* Texture2D = new FOpenGLTexture2D(OpenGLRHI, 0, GL_RENDERBUFFER, GL_COLOR_ATTACHMENT0,
			SizeX, SizeY, 0, 1, 1, 1, 1,
			PF_B8G8R8A8, // format indicates this is WITH transparent values
			false, false, Flags,
			FClearValueBinding::Black	// UE-49622: Chrome renderes transparent on OSX - even though canvas has been set with alpha:false
										// in other words, if backbuffer is needed with alpha values -- this will need to be rewritten...
										// for now, UE4 HTML5 seems to be using only a single backbuffer texture
		);
	OpenGLTextureAllocated(Texture2D, Flags);

	return Texture2D;
}

// TODO: get queries working
void PlatformGetNewRenderQuery( GLuint* OutQuery, uint64* OutQueryContext )
{
	GLuint NewQuery = 0;
	FHTML5OpenGL::GenQueries(1, &NewQuery);
	*OutQuery = NewQuery;
	*OutQueryContext = 0;
}

// TODO: get queries working
void PlatformReleaseRenderQuery( GLuint Query, uint64 QueryContext )
{
	FHTML5OpenGL::DeleteQueries(1, &Query);
}

void PlatformRestoreDesktopDisplayMode()
{
	MAIN_THREAD_EM_ASM( Module['canvas'].UE_canvas.bIsFullScreen = 0; );
}

#include "UnrealEngine.h" // GSystemResolution
extern "C"
{
	int GSystemResolution_ResX()
	{
		return GSystemResolution.ResX;
	}

	int GSystemResolution_ResY()
	{
		return GSystemResolution.ResY;
	}
}
