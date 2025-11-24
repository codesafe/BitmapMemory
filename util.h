
#ifndef _UTIL_
#define _UTIL_

#include <Windows.h>
#include <WinBase.h>
#include <string>


namespace util
{
	inline void LogOut(const char *format, ...)
	{
		char buf[1024];
		va_list ap;
		va_start(ap, format);
		vsprintf (buf,format, ap);
		va_end(ap);
		OutputDebugString(buf);
	}
};


#endif
