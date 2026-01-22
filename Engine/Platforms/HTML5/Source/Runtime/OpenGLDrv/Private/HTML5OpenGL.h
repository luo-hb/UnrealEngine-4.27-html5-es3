// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

/*=============================================================================
	HTML5OpenGL.h: Public OpenGL ES 2.0 definitions for HTML5-specific functionality
=============================================================================*/

#pragma once

#define GL_GLEXT_PROTOTYPES
#ifdef HTML5_USE_SDL2
#include <SDL_opengles2.h>
#else
//#include <GLES/gl.h>
//#include <GLES2/gl2.h>
//#include <GLES2/gl2ext.h>
#endif

typedef char UGLsync;
typedef long long  GLint64;
typedef unsigned long long  GLuint64;

// empty functions.
#include <GLES3/gl31.h>
#include <GLES2/gl2ext.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>

//typedef __GLsync *UGLsync;

#include "OpenGLES.h"

//extern bool GUseThreadedRendering;

// dont do any UE4 OpenGLDebug stuff
#ifdef GL_ARB_debug_output
#undef GL_ARB_debug_output
#endif
#ifdef GL_KHR_debug
#undef GL_KHR_debug
#endif

struct FHTML5OpenGL : public FOpenGLES
{
	//static FORCEINLINE void DeleteSync(UGLsync Sync)
	//{
	//	if (GUseThreadedRendering)
	//	{
	//		glDeleteSync( Sync );
	//	}
	//}

	//static FORCEINLINE UGLsync FenceSync(GLenum Condition, GLbitfield Flags)
	//{
	//	return GUseThreadedRendering ? glFenceSync( Condition, Flags ) : 0;
	//}

	static FORCEINLINE bool IsSync(UGLsync Sync)
	{
		//if (GUseThreadedRendering)
		//{
		//	return (glIsSync( Sync ) == GL_TRUE) ? true : false;
		//}
		return true;
	}

	static FORCEINLINE EFenceResult ClientWaitSync(UGLsync Sync, GLbitfield Flags, GLuint64 Timeout)
	{
		//if (GUseThreadedRendering)
		//{
		//	GLenum Result = glClientWaitSync( Sync, Flags, Timeout );
		//	switch (Result)
		//	{
		//		case GL_ALREADY_SIGNALED:		return FR_AlreadySignaled;
		//		case GL_TIMEOUT_EXPIRED:		return FR_TimeoutExpired;
		//		case GL_CONDITION_SATISFIED:	return FR_ConditionSatisfied;
		//	}
		//	return FR_WaitFailed;
		//}
		return FR_ConditionSatisfied;
	}

	// static FORCEINLINE void CheckFrameBuffer()
	// {
	// 	GLenum CompleteResult = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	// 	if (CompleteResult != GL_FRAMEBUFFER_COMPLETE)
	// 	{
	// 		UE_LOG(LogRHI, Warning,TEXT("Framebuffer not complete. Status = 0x%x"), CompleteResult);
	// 	}
	// }

	static FORCEINLINE bool SupportsFastBufferData()
	{
		// In WebGL, rendering without VBOs is not supported at all, so avoid rendering from client side memory altogether.
		// (The fastest way to upload dynamic vertex data in WebGL is to precreate a VBO with glBufferData() at load time,
		// and use glBufferSubData() to upload to it each frame)
		return true;
	}

	static FORCEINLINE bool DiscardFrameBufferToResize()
	{
		// In browsers calling glBufferData() to discard-reupload is slower than calling glBufferSubData(),
		// because changing glBufferData() with a different size from before incurs security related validation.
		// Therefore never use the glBufferData() discard trick on HTML5 builds.
		return false;
	}

	static FORCEINLINE ERHIFeatureLevel::Type GetFeatureLevel()
	{
		return ERHIFeatureLevel::ES3_1;
	}

	static FORCEINLINE GLuint GetMajorVersion()							{ return 3;	}
	static FORCEINLINE GLuint GetMinorVersion()							{ return 0; }
	static FORCEINLINE bool IsES31Usable()								{ return false; }
	static FORCEINLINE bool IsES32Usable()								{ return false; }
	
	static FORCEINLINE bool SupportsUniformBuffers()					{ return true; }
	static FORCEINLINE bool SupportsStructuredBuffers()					{ return true; }
	static FORCEINLINE bool SupportsExactOcclusionQueries() 			{ return false; }
	static FORCEINLINE bool SupportsTimestampQueries()					{ return false; }
	static FORCEINLINE bool SupportsDisjointTimeQueries()				{ return false; }
	static FORCEINLINE bool SupportsComputeShaders()					{ return false; }
	static FORCEINLINE bool SupportsDrawIndirect()						{ return false; }
	static FORCEINLINE bool SupportsVertexAttribBinding()				{ return false; }
	static FORCEINLINE bool SupportsBufferStorage()						{ return false; }
	static FORCEINLINE bool SupportsGenerateMipmap()					{ return false; }
	static FORCEINLINE bool SupportsProgramBinary()						{ return false; }
	static FORCEINLINE bool SupportsDiscardFrameBuffer()				{ return true; }
	// static FORCEINLINE bool SupportsDrawIndexOffset()				{ return true; }
	static FORCEINLINE GLenum GetDepthFormat()							{ return GL_DEPTH_COMPONENT; }
	static FORCEINLINE GLenum GetShadowDepthFormat()					{ return GL_DEPTH_COMPONENT16; }
	static FORCEINLINE bool SupportsResourceView()						{ return false; }

	// static FORCEINLINE void BeginQuery(GLenum QueryType, GLuint QueryId) UGL_OPTIONAL_VOID
	// static FORCEINLINE void EndQuery(GLenum QueryType) UGL_OPTIONAL_VOID
	static FORCEINLINE void LabelObject(GLenum Type, GLuint Object, const ANSICHAR* Name) UGL_OPTIONAL_VOID
	static FORCEINLINE void PushGroupMarker(const ANSICHAR* Name) UGL_OPTIONAL_VOID
	static FORCEINLINE void PopGroupMarker() UGL_OPTIONAL_VOID
	static FORCEINLINE void* MapBufferRange(GLenum Type, uint32 InOffset, uint32 InSize, EResourceLockMode LockMode) UGL_REQUIRED(NULL)
 	static FORCEINLINE void UnmapBuffer(GLenum Type) UGL_REQUIRED_VOID
 	static FORCEINLINE void UnmapBufferRange(GLenum Type, uint32 InOffset, uint32 InSize) UGL_REQUIRED_VOID
	// static FORCEINLINE void GenQueries(GLsizei NumQueries, GLuint* QueryIDs) UGL_OPTIONAL_VOID
	// static FORCEINLINE void DeleteQueries(GLsizei NumQueries, const GLuint* QueryIDs ) UGL_OPTIONAL_VOID
	static FORCEINLINE void QueryTimestampCounter(GLuint QueryID) UGL_OPTIONAL_VOID
	// static FORCEINLINE void FramebufferTexture2D(GLenum Target, GLenum Attachment, GLenum TexTarget, GLuint Texture, GLint Level)
	// {
	// 	// XXX HACK: Currently rendering to mip levels produces incorrect results. Don't know if it is the UE4 engine fault
	// 	//           or web browser WebGL 2 implementation fault. To workaround for now, ignore rendering to mip levels.
	// 	if (Level != 0) return;
	// 
	// 	check(Attachment == GL_COLOR_ATTACHMENT0 || Attachment == GL_DEPTH_ATTACHMENT || Attachment == GL_DEPTH_STENCIL_ATTACHMENT);
	// 	glFramebufferTexture2D(Target, Attachment, TexTarget, Texture, Level);
	// 	VERIFY_GL(FramebufferTexture_2D)
	// }

	// TODO: get queries working
	static FORCEINLINE void GetQueryObject(GLuint QueryId, EQueryMode QueryMode, GLuint *OutResult)
	{
		GLenum QueryName = (QueryMode == QM_Result) ? GL_QUERY_RESULT_EXT : GL_QUERY_RESULT_AVAILABLE_EXT;
		glGetQueryObjectuiv(QueryId, QueryName, OutResult);
	}

	// TODO: get queries working
	static FORCEINLINE void GetQueryObject(GLuint QueryId, EQueryMode QueryMode, GLuint64* OutResult)
	{
		GLuint Result = 0;
		GetQueryObject(QueryId, QueryMode, &Result);
		*OutResult = Result;
	}

	// static FORCEINLINE void DrawRangeElements(GLenum Mode, GLuint Start, GLuint End, GLsizei Count, GLenum Type, const GLvoid* Indices)
	// {
	// 	glDrawRangeElements(Mode, Start, End, Count, Type, Indices);
	// }

	static void ProcessExtensions(const FString& ExtensionsString);

	static FORCEINLINE EShaderPlatform GetShaderPlatform()
	{
		// TODO: When WebGL 2.1 ships, make this return SP_OPENGL_ES31_EXT or SP_OPENGL_ES3_1_ANDROID (figure out which one maps better)
		return SP_OPENGL_ES3_0_HTML5;
	}

	// platform extensions overrides
	static void PE_GetCurrentOpenGLShaderDeviceCapabilities(FOpenGLShaderDeviceCapabilities& Capabilities);
	static void PE_SetupTextureFormat(void(*SetupTextureFormat)(EPixelFormat, const FOpenGLTextureFormat&));

	static FORCEINLINE FString GetAdapterName() { return TEXT(""); }

	static FORCEINLINE EPixelFormat PreferredPixelFormatHint(EPixelFormat PreferredPixelFormat)
	{
		if (PreferredPixelFormat == PF_A2B10G10R10)
		{	// UE-71220: this seems to be FDummyViewport - force to valid pixel format type for HTML5
			return PF_FloatRGBA;
		}
		// Use a default pixel format if none was specified
		if (PreferredPixelFormat == EPixelFormat::PF_Unknown)
		{
			return PF_B8G8R8A8;
		}
		return PreferredPixelFormat;
	}

	static FORCEINLINE void Flush()
	{
		// https://answers.unrealengine.com/questions/409649/html5-opengl-backend-doesnt-need-to-flush-gl-comma.html
		// i.e. DO NOTHING // glFlush();
	}
};


typedef FHTML5OpenGL FOpenGL;

