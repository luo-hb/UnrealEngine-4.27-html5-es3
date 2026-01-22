// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

namespace UnrealBuildTool.Rules
{
	public class WebSocketNetworking_HTML5  : WebSocketNetworking
	{
		public WebSocketNetworking_HTML5(ReadOnlyTargetRules Target) : base(Target)
		{
			PublicDefinitions.Remove("USE_LIBWEBSOCKET=1");
			PublicDefinitions.Add("USE_LIBWEBSOCKET=0");
		}
	}
}
