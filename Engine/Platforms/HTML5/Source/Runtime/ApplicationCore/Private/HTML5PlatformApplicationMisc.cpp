// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#include "HTML5PlatformApplicationMisc.h"
#include "HTML5Application.h"
#include "Modules/ModuleManager.h"

#ifdef HTML5_USE_SDL2
THIRD_PARTY_INCLUDES_START
#include <SDL.h>
THIRD_PARTY_INCLUDES_END
#endif

void FHTML5PlatformApplicationMisc::PostInit()
{
	FModuleManager::Get().LoadModule("MapPakDownloader");
}

GenericApplication* FHTML5PlatformApplicationMisc::CreateApplication()
{
	return FHTML5Application::CreateHTML5Application();
}
