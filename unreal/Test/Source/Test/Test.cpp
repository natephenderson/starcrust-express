// Copyright Epic Games, Inc. All Rights Reserved.

#include "Test.h"
#include "Modules/ModuleManager.h"
#include "Engine/PlatformSettingsManager.h"
#include "Engine/PlatformSettings.h"
#include "UObject/UnrealType.h"

namespace
{
	/**
	 * Gamepad support on Windows. The XInput device only sees Xbox-style pads; PlayStation (DualSense / DualShock) and other
	 * HID pads are invisible to it, so a packaged build ignored them completely. The GameInput plugin handles them, but on
	 * desktop platforms its "process gamepad" platform setting defaults to off, and the packaged build did not pick the ini
	 * value up, so it is switched on here (by reflection: the plugin only exists in game targets).
	 */
	void EnableGameInputGamepads()
	{
#if !WITH_EDITOR
		if (!FModuleManager::Get().LoadModule(TEXT("GameInputBase")))
		{
			return;
		}
		UClass* SettingsClass = FindObject<UClass>(nullptr, TEXT("/Script/GameInputBase.GameInputPlatformSettings"));
		if (!SettingsClass)
		{
			return;
		}
		UPlatformSettings* Settings = UPlatformSettingsManager::Get().GetSettingsForPlatform(SettingsClass);
		if (Settings)
		{
			if (FBoolProperty* Prop = FindFProperty<FBoolProperty>(SettingsClass, TEXT("bProcessGamepad")))
			{
				Prop->SetPropertyValue_InContainer(Settings, true);
			}
		}
#endif
	}

	class FTestGameModule : public FDefaultGameModuleImpl
	{
	public:
		virtual void StartupModule() override
		{
			FDefaultGameModuleImpl::StartupModule();
			EnableGameInputGamepads();
		}
	};
}

IMPLEMENT_PRIMARY_GAME_MODULE( FTestGameModule, Test, "Test" );

DEFINE_LOG_CATEGORY(LogTest)
