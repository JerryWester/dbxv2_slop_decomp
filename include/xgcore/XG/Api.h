#pragma once
// Import/export macros for the three modules.
//   XGCORE_API      : xgcore.dll API (exported when building xgcore, imported elsewhere)
//   RENDERPASS_API  : render_pass_x64.dll API
#ifdef XGCORE_EXPORTS
#define XGCORE_API __declspec(dllexport)
#else
#define XGCORE_API __declspec(dllimport)
#endif

#ifdef RENDERPASS_EXPORTS
#define RENDERPASS_API __declspec(dllexport)
#else
#define RENDERPASS_API __declspec(dllimport)
#endif
