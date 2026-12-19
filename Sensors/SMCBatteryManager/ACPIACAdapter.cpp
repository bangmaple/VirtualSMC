//
//  ACPIACAdapter.cpp
//  SMCBatteryManager
//
//  Copyright © 2018 usrsse2. All rights reserved.
//

#include "ACPIACAdapter.hpp"

#include <Headers/kern_util.hpp>

bool ACPIACAdapter::updateStatus() {
	UInt32 acpi = 0;
	bool connected = false;
	if (device->evaluateInteger(AcpiPowerSource, &acpi) == kIOReturnSuccess) {
		DBGLOG("acpic", "return power source %x for %d", acpi, id);
		connected = acpi ? true : false;
	}

	// HP fork: optional adapter rating (watts) from the ACPI supplement method ACWT
	UInt32 watts = 0;
	if (connected && device->evaluateInteger(AcpiAdapterWatts, &watts) == kIOReturnSuccess) {
		if (watts < 5 || watts > 250)
			watts = 0;
	} else {
		watts = 0;
	}

	IOSimpleLockLock(adapterInfoLock);
	adapterInfo->connected = connected;
	adapterInfo->watts = watts;
	IOSimpleLockUnlock(adapterInfoLock);

	return connected;
}
