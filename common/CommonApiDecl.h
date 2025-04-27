#ifndef _COMMON_API_DECL_
#define _COMMON_API_DECL_

#ifdef COMMON_EXPORTS
#define COMMON_API __declspec(dllexport)
#else
#define COMMON_API __declspec(dllimport)
#endif

#endif // _COMMON_API_DECL_
