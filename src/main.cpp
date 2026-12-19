#include <GarrysMod/Lua/Interface.h>
#include <GarrysMod/ModuleLoader.hpp>
#include <GarrysMod/Symbol.hpp>
#include <Platform.hpp>
#include <detouring/hook.hpp>
#include <scanning/symbolfinder.hpp>

#include <cstdint>
#include <cstring>

#if defined SYSTEM_WINDOWS && defined ARCHITECTURE_X86_64 // main and x86-64
static const Symbol IsSacredEntity_Symbol = Symbol::FromSignature("\x48\x89\x5C\x24\x08\x57\x48\x83\xEC\x20\x48\x8B\x05\x2A\x2A\x2A\x2A\x48\x8D\x1D\x2A\x2A\x2A\x2A\x48\x8B\xF9\x48\x85\xC0\x74\x1C\x48\x8B\xD0\x48\x8B\xCF\xE8\x2A\x2A\x2A\x2A\x85\xC0\x74\x1A\x48\x8B\x43\x08\x48\x83\xC3\x08\x48\x85\xC0\x75\xE4\x32\xC0");
#elif defined SYSTEM_LINUX && defined ARCHITECTURE_X86_64 // x86-64
static const Symbol IsSacredEntity_Symbol = Symbol::FromSignature("\x48\x8B\x35\x2A\x2A\x2A\x2A\x55\x48\x89\xE5\x41\x54\x49\x89\xFC\x53\x48\x8D\x1D\x2A\x2A\x2A\x2A\x48\x85\xF6\x75\x0F\xEB\x29\x90\x48\x83\xC3\x08\x48\x8B\x33\x48\x85\xF6\x74\x1C\x4C\x89\xE7\xE8\x2A\x2A\x2A\x2A\x85\xC0\x75\xE8");
#elif defined SYSTEM_LINUX // main
static const Symbol IsSacredEntity_Symbol = Symbol::FromSignature("\x55\x89\xE5\x56\x53\xBB\x2A\x2A\x2A\x2A\x83\xEC\x10\xA1\x2A\x2A\x2A\x2A\x8B\x75\x08\x85\xC0\x75\x10\xEB\x2D\x90\x8D\x74\x26\x00\x83\xC3\x04\x8B\x03\x85\xC0\x74\x1F\x89\x44\x24\x04\x89\x34\x24\xE8\x2A\x2A\x2A\x2A\x85\xC0\x75\xE7");
#else
#error Unsupported platform
#endif

#if defined SYSTEM_WINDOWS // Shit got inlined
static const Symbol IsSacredEntity_Entity_Symbol = Symbol::FromSignature("\x40\x53\x48\x83\xEC\x20\x48\x8B\x01\x48\x8B\xD9\xFF\x90\x2A\x2A\x2A\x2A\x84\xC0\x75\x70\xE8\x2A\x2A\x2A\x2A\x48\x3B\xD8\x74\x66\x48\x8B\x83\x2A\x2A\x2A\x2A\x48\x8D\x1D\x2A\x2A\x2A\x2A\x48\x85\xC0\x48\x89\x7C\x24\x30\x48\x8D\x3D\x2A\x2A\x2A\x2A\x48\x0F\x45\xF8");
#endif

typedef bool (*IsSacredEntity_t)(const char*);
static bool IsSacredEntity(const char* Class)
{
	return !strcmp(Class, "worldspawn") || !strcmp(Class, "player");
}

static Detouring::Hook IsSacredEntity_Hook;

#if defined SYSTEM_WINDOWS
static Detouring::Hook IsSacredEntity_Entity_Hook;

static int32_t ClassnameOffset = 0;

typedef bool (*IsSacredEntity_Entity_t)(void*);
static bool IsSacredEntity(void* Entity /* CBaseEntity*/)
{
	const char* Class = *reinterpret_cast<const char* const*>(static_cast<const int8_t*>(Entity) + ClassnameOffset); // is this gas?

	return Class && IsSacredEntity(Class);
}
#endif

static bool CreateHook(Detouring::Hook& Hook, void* Module, const Symbol& Target, void* Detour)
{
	SymbolFinder Finder;

	return Hook.Create(Finder.Resolve(Module, Target.name.c_str(), Target.length), Detour);
}

static void Unhook()
{
	IsSacredEntity_Hook.Destroy();
#if defined SYSTEM_WINDOWS
	IsSacredEntity_Entity_Hook.Destroy();
#endif
}

static bool Hook()
{
	SourceSDK::ModuleLoader Loader_Server("server");

	if (!Loader_Server.IsValid())
		return false;

	if (!CreateHook(IsSacredEntity_Hook, Loader_Server.GetModule(), IsSacredEntity_Symbol, (void*)(IsSacredEntity_t)IsSacredEntity))
		return false;

#if defined SYSTEM_WINDOWS
	if (!CreateHook(IsSacredEntity_Entity_Hook, Loader_Server.GetModule(), IsSacredEntity_Entity_Symbol, (void*)(IsSacredEntity_Entity_t)IsSacredEntity))
		return false;

	// aids
	std::memcpy(&ClassnameOffset, IsSacredEntity_Entity_Hook.GetTarget<const int8_t*>() + 35, sizeof(ClassnameOffset));

	if (!IsSacredEntity_Entity_Hook.Enable())
		return false;
#endif

	return IsSacredEntity_Hook.Enable();
}

GMOD_MODULE_OPEN()
{
	if (!Hook())
	{
		Unhook();
		LUA->ThrowError("Failed to hook IsSacredEntity");
	}

	return 0;
}

GMOD_MODULE_CLOSE()
{
	Unhook();

	return 0;
}