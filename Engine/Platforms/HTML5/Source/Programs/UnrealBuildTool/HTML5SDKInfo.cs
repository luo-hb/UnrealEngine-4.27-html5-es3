// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using System;
using System.IO;
using System.Text;
using UnrealBuildTool;
using System.Diagnostics;
using System.Collections.Generic;
using System.Linq;
using System.Text.RegularExpressions;
using Tools.DotNETCommon;

namespace UnrealBuildTool
{
	/// <summary>
	///
	/// </summary>
	public class HTML5SDKInfo
	{
		// note: as of 1.39.0, emsdk constains both upstream (new) clang (10.0.0) and fastcomp (older) clang (6.0.1)
		// note: as of 1.39.18, emscripten fastcomp has been deprecated

		static string SDKVersion = "4.0.22";
		//static string NODE_VER = "20.18.0_64bit";
		static string EMSDKTYPE = "upstream";

		//static string PYTHON_VER = "3.9.2-nuget_64bit"; // Only used on Windows; other platforms use built-in Python.
		// warning: last checked at 2020/05/27 - emsdk pulls down "3.7.4-pywin32_64bit" -- whereas some time before it was just "3.7.4_64bit"


		// --------------------------------------------------
		// --------------------------------------------------
		static string SDKBase
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically.
				if (Environment.GetEnvironmentVariable("EMSDK") != null)
				{
					return Environment.GetEnvironmentVariable("EMSDK");
				}

				// platform extension path
				FileReference emsdkpath = FileReference.Combine(UnrealBuildTool.EngineDirectory, "Platforms", "HTML5", "Build", "emsdk", "emsdk-" + SDKVersion);
				if (Directory.Exists(emsdkpath.FullName))
				{
					return emsdkpath.FullName;
				}
				Log.TraceErrorOnce("EMSCRIPTEN TOOLCHAIN NOT FOUND: " + emsdkpath.FullName);
				return "error_emscripten_toolchain_not_found";
			}
		}
		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		static public string EMSCRIPTEN_ROOT
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically. (OLD)
				if (Environment.GetEnvironmentVariable("EMSCRIPTEN") != null)
				{
					return Environment.GetEnvironmentVariable("EMSCRIPTEN");
				}

				// If user has configured a custom Emscripten toolchain, use that automatically. (CURRENT)
				if (Environment.GetEnvironmentVariable("EMSCRIPTEN_ROOT") != null)
				{
					return Environment.GetEnvironmentVariable("EMSCRIPTEN_ROOT");
				}

				// platform extension path
				string emscriptenpath = Path.Combine(SDKBase, EMSDKTYPE, "emscripten");
				if (Directory.Exists(emscriptenpath))
				{
					return emscriptenpath;
				}

				Log.TraceErrorOnce("EMSCRIPTEN NOT FOUND: " + emscriptenpath);
				return "error_emscripten_not_found";
			}
		}
		// --------------------------------------------------
		// --------------------------------------------------
		static string CURRENT_PLATFORM
		{
			get
			{
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Win64
					|| BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Mac
					|| BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Linux)
				{
					return BuildHostPlatform.Current.Platform.ToString();
				}
				return "error_unknown_platform";
			}
		}
		static string PLATFORM_EXE
		{
			get
			{
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Win64)
				{
					return ".exe";
				}
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Mac || BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Linux)
				{
					return "";
				}
				return "error_unknown_platform";
			}
		}

		static string LLVM_ROOT
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically.
				if (Environment.GetEnvironmentVariable("LLVM_ROOT") != null)
				{
					return Environment.GetEnvironmentVariable("LLVM_ROOT");
				}

				// platform extension path
				string llvmpath = Path.Combine(SDKBase, EMSDKTYPE, "bin");
				if (Directory.Exists(llvmpath))
				{
					return llvmpath;
				}
				Log.TraceErrorOnce("LLVM NOT FOUND: " + llvmpath);
				return "error_llvm_not_found";
			}
		}
		static string NODE_JS
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically.
				if (Environment.GetEnvironmentVariable("NODE_JS") != null)
				{
					return Environment.GetEnvironmentVariable("NODE_JS");
				}

				// platform extension path
				string NodeDir = Directory.GetDirectories(Path.Combine(SDKBase, "node")).FirstOrDefault();
				if (String.IsNullOrEmpty(NodeDir))
				{
					Log.TraceErrorOnce("NODEJS DIR NOT FOUND");
					return "error_nodejs_not_found";
				}

				string nodejspath = Path.Combine(NodeDir, "bin", "node" + PLATFORM_EXE);
				if (!File.Exists(nodejspath))
				{
					Log.TraceErrorOnce("NODEJS NOT FOUND: " + nodejspath);
					return "error_nodejs_not_found";
				}
				return nodejspath;
			}
		}
		static string PYTHON
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically.
				if (Environment.GetEnvironmentVariable("PYTHON") != null)
				{
					return Environment.GetEnvironmentVariable("PYTHON");
				}

				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Win64)
				{
					string PythonDir = Directory.GetDirectories(Path.Combine(SDKBase, "python")).FirstOrDefault();
					if (String.IsNullOrEmpty(PythonDir))
					{
						Log.TraceErrorOnce("PYTHON DIR NOT FOUND");
						return "error_python_not_found";
					}

					string winpythonpath = Path.Combine(PythonDir, "python.exe"); // UE-76260
					//if (!File.Exists(winpythonpath)) // check "3.7.4-pywin32_64bit"
					//{	// strip "-pywin32"
					//	winpythonpath = Path.Combine(SDKBase, "python", PYTHON_VER.Remove(5,8), "python.exe");
					//}

					if (!File.Exists(winpythonpath))
					{
						Log.TraceErrorOnce("PYTHON NOT FOUND: " + winpythonpath);
						return "error_python_not_found";
					}
					return winpythonpath;
				}
//				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Mac || BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Linux)
//				{	// TODO: find python3
//					return "/usr/bin/python";
//				}
				// use UE4's bundled python executable
				string UE4PythonPath = FileReference.Combine(UnrealBuildTool.EngineDirectory, "Binaries", "ThirdParty", "Python").FullName;
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Mac)
				{
					return Path.Combine(UE4PythonPath, "Mac", "bin", "python2.7");
				}
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Linux)
				{
					return Path.Combine(UE4PythonPath, "Linux", "bin", "python2.7");
				}
				return "error_unknown_platform";
			}
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static string HTML5Intermediatory
		{
			get
			{
				string HTML5IntermediatoryPath = FileReference.Combine(UnrealBuildTool.EngineDirectory, "Intermediate", "Build", "HTML5").FullName;
				if (!Directory.Exists(HTML5IntermediatoryPath))
				{
					Directory.CreateDirectory(HTML5IntermediatoryPath);
				}
				return HTML5IntermediatoryPath;
			}
		}
		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		static public string DOT_EMSCRIPTEN
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically.
				if (Environment.GetEnvironmentVariable("EMSDK") != null && Environment.GetEnvironmentVariable("EM_CONFIG") != null && File.Exists(Environment.GetEnvironmentVariable("EM_CONFIG")))
				{
					Log.TraceInformation( "h5conf NOTE [DOT_EMSCRIPTEN]: using EM_CONFIG=" + Environment.GetEnvironmentVariable("EM_CONFIG") );
					return Environment.GetEnvironmentVariable("EM_CONFIG");
				}

				// platform extension path
				string dotem = Path.Combine(SDKBase, ".emscripten");
				if (File.Exists(dotem))
				{
					return dotem;
				}
				Log.TraceErrorOnce("DOT_EMSCRIPTEN NOT FOUND: " + dotem);
				return "error_dot_emscripten_not_found";
			}
		}
		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		static public string EMSCRIPTEN_CACHE
		{
			get
			{
				// If user has configured a custom Emscripten toolchain, use that automatically.
				if (Environment.GetEnvironmentVariable("EMSDK") != null && Environment.GetEnvironmentVariable("EM_CACHE") != null && File.Exists(Environment.GetEnvironmentVariable("EM_CACHE")))
				{
					return Environment.GetEnvironmentVariable("EM_CACHE");
				}

				// platform extension path
				string emcache = Path.Combine(EMSCRIPTEN_ROOT, "cache");
				if (Directory.Exists(emcache))
				{
					return emcache;
				}
				Log.TraceErrorOnce("EM_CACHE NOT FOUND: " + emcache);
				return "error_em_cache_not_found";
			}
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static string SetupEmscriptenTemp()
		{
			// If user has configured a custom Emscripten toolchain, use that automatically.
			if (Environment.GetEnvironmentVariable("EMSDK") != null && Environment.GetEnvironmentVariable("TEMP_DIR") != null && File.Exists(Environment.GetEnvironmentVariable("TEMP_DIR")))
			{
				return Environment.GetEnvironmentVariable("TEMP_DIR");
			}

			// platform extension path
			string emtmp = Path.Combine(SDKBase, "tmp");
			if (Directory.Exists(emtmp))
			{
				return emtmp;
			}
			Log.TraceErrorOnce("emscripten TEMP_DIR NOT FOUND: " + emtmp);
			return "error_temp_dir_not_found";
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static string PLATFORM_USER_HOME
		{
			get
			{
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Win64)
				{
					return "USERPROFILE";
				}
				if (BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Linux || BuildHostPlatform.Current.Platform == UnrealTargetPlatform.Mac)
				{
					return "HOME";
				}
				return "error_unknown_platform";
			}
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static string EmscriptenVersion()
		{
			return SDKVersion;
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static string EmscriptenPackager()
		{
			return Path.Combine(EMSCRIPTEN_ROOT, "tools", "file_packager.py");
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static string EmscriptenCompiler()
		{
			return "\"" + Path.Combine(EMSCRIPTEN_ROOT, "emcc.py") + "\"";
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static FileReference Python()
		{
			return new FileReference(PYTHON);
		}

		/// <summary>
		///
		/// </summary>
		/// <returns></returns>
		public static bool IsSDKInstalled()
		{
			bool sdkInstalled = Directory.Exists(EMSCRIPTEN_ROOT) && File.Exists(NODE_JS) && Directory.Exists(LLVM_ROOT) && File.Exists(PYTHON);

			// For developers: if custom EMSDK is specified but it is detected to not be properly installed,
			// issue diagnostics about the relevant paths.
			if (Environment.GetEnvironmentVariable("EMSDK") != null && !sdkInstalled)
			{
				Log.TraceInformation("h5conf EMSDK enviroment variable is set to point to " + Environment.GetEnvironmentVariable("EMSDK") + " but needed tools were not found:");
				Log.TraceInformation("h5conf EMSCRIPTEN_ROOT: " + EMSCRIPTEN_ROOT + ", exists: " + Directory.Exists(EMSCRIPTEN_ROOT).ToString());
				Log.TraceInformation("h5conf LLVM_ROOT: " + LLVM_ROOT + ", exists: " + Directory.Exists(LLVM_ROOT).ToString());
				Log.TraceInformation("h5conf NODE_JS: " + NODE_JS + ", exists: " + File.Exists(NODE_JS).ToString());
				Log.TraceInformation("h5conf PYTHON: " + PYTHON + ", exists: " + File.Exists(PYTHON).ToString());
			}

			// display any reason if SDK is not found
			if (!Directory.Exists(EMSCRIPTEN_ROOT))
			{
				Log.TraceInformation("*** EMSCRIPTEN_ROOT directory NOT FOUND: " + EMSCRIPTEN_ROOT);
			}
			if (!File.Exists(NODE_JS))
			{
				Log.TraceInformation("*** NODE_JS NOT FOUND: " + NODE_JS);
			}
			if (!Directory.Exists(LLVM_ROOT))
			{
				Log.TraceInformation("*** LLVMROOT directory NOT FOUND: " + LLVM_ROOT);
			}
			if (!File.Exists(PYTHON))
			{
				Log.TraceInformation("*** PYTHON NOT FOUND: " + PYTHON);
			}

			return sdkInstalled;
		}

		// this script is used at:
		// HTML5ToolChain.cs
		// UEBuildHTML5.cs
		// HTML5Platform.[PakFiles.]Automation.cs
	}
}
