// *********************************************************************** //
//
// MODULE  : linux_ltlibraryloader.cpp
//
// PURPOSE : Linux implementation of LTLibraryLoader.
//
// CREATED : 05/21/04
//
// (c) 2004 Monolith Productions, Inc.  All Rights Reserved
//
// *********************************************************************** //

#include <iostream>
#include <dlfcn.h>
#include <stddef.h>
#include "syslibraryloader.h"

HLTMODULE LTLibraryLoader::OpenLibrary(const char* pSoName)
{
#ifdef __APPLE__
	// macOS opens a library RTLD_GLOBAL by default, and dyld then merges a static inside an inline function across modules.
	// Unloading the object module would destroy the client's copy, so each module keeps its own, as on Windows and Linux.
	HLTMODULE handle = ::dlopen(pSoName, RTLD_NOW | RTLD_LOCAL);
#else
	HLTMODULE handle = ::dlopen(pSoName, RTLD_NOW);
#endif
	
	if (handle == nullptr)
	{
		 std::cout << "Failed loading module '" << pSoName << "': " << ::dlerror() << '\n';
	}
	
	return handle;
}

void LTLibraryLoader::CloseLibrary(const HLTMODULE hModule)
{
	::dlclose((void*)hModule);
}

bool LTLibraryLoader::IsLibraryLoaded(const char* pFileName)
{
	void* hModule = ::dlopen(pFileName, RTLD_NOLOAD);

	return !!hModule;
}

HLTMODULE LTLibraryLoader::GetLibraryHandle(const char* pFileName)
{
	return ::dlopen(pFileName, RTLD_NOLOAD);
}

HLTMODULE LTLibraryLoader::GetMainHandle()
{
	return ::dlopen(NULL, 0);
}

HLTPROC LTLibraryLoader::GetProcAddress(HLTMODULE hModule, const char* pProcName)
{
	return ::dlsym(hModule, pProcName);
}

HLTMODULE LTLibraryLoader::OpenLibraryAsResource(const char* pszFileName)
{
	return OpenLibrary(pszFileName);
}
