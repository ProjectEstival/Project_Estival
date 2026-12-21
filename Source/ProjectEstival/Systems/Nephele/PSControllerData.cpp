#include "Systems/Nephele/PSControllerData.h"

UPSControllerData::UPSControllerData()
{
	InputType = ECommonInputType::Gamepad;
	GamepadName = FName("PlayStation");
	GamepadDisplayName = FText::FromString("PlayStation");
}
